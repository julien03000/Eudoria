#include "EudoriaBlueprintRules.h"

#include "Algo/AllOf.h"
#include "Animation/AnimBlueprint.h"
#include "AnimationStateMachineGraph.h"
#include "AnimationTransitionGraph.h"
#include "AnimationGraph.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraphNode_Comment.h"
#include "Engine/Blueprint.h"
#include "HAL/FileManager.h"
#include "Interfaces/IPluginManager.h"
#include "K2Node_CallFunction.h"
#include "K2Node_FunctionEntry.h"
#include "K2Node_FunctionResult.h"
#include "K2Node_Knot.h"
#include "K2Node_Tunnel.h"
#include "K2Node_VariableGet.h"
#include "Kismet/KismetMathLibrary.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"

namespace
{
	/** Nodes that Unreal adds by itself and that execute nothing. */
	bool IsHarmlessNode(const UEdGraphNode& Node)
	{
		return Node.IsAutomaticallyPlacedGhostNode()
			|| Node.IsA<UEdGraphNode_Comment>()
			|| Node.IsA<UK2Node_FunctionEntry>()
			|| Node.IsA<UK2Node_FunctionResult>()
			|| Node.IsA<UK2Node_Tunnel>(); // macro entry/exit (a macro with real nodes is still caught)
	}

	FString Describe(const UEdGraph& Graph, const UEdGraphNode& Node)
	{
		return FString::Printf(TEXT("%s: %s [%s]"), *Graph.GetName(),
			*Node.GetNodeTitle(ENodeTitleType::ListView).ToString(), *Node.GetClass()->GetName());
	}

	/** True when the exact class of the node (not a subclass) is one of the given ones, e.g. "/Script/AnimGraph.AnimGraphNode_Root". */
	bool IsExactly(const UEdGraphNode& Node, const TSet<FString>& ClassPaths)
	{
		return ClassPaths.Contains(Node.GetClass()->GetPathName());
	}

	/** ADR-0010, point 2: the closed list of nodes that assemble poses (exact classes; anything else is refused). */
	const TSet<FString>& PoseNodeClasses()
	{
		static const TSet<FString> Classes = {
			TEXT("/Script/AnimGraph.AnimGraphNode_Root"),                  // pose output
			TEXT("/Script/AnimGraph.AnimGraphNode_StateResult"),           // pose output of a state
			TEXT("/Script/AnimGraph.AnimGraphNode_CustomTransitionResult"), // pose output of a custom blend
			TEXT("/Script/AnimGraph.AnimGraphNode_SequencePlayer"),
			TEXT("/Script/AnimGraph.AnimGraphNode_BlendSpacePlayer"),
			TEXT("/Script/AnimGraph.AnimGraphNode_BlendListByBool"),
			TEXT("/Script/AnimGraph.AnimGraphNode_BlendListByInt"),
			TEXT("/Script/AnimGraph.AnimGraphNode_TwoWayBlend"),           // blend by weight
			TEXT("/Script/AnimGraph.AnimGraphNode_LayeredBoneBlend"),      // layers per bone
			TEXT("/Script/AnimGraph.AnimGraphNode_ApplyAdditive"),
			TEXT("/Script/AnimGraph.AnimGraphNode_CopyPoseFromMesh"),
			TEXT("/Script/AnimGraph.AnimGraphNode_StateMachine"),
			TEXT("/Script/AnimGraph.AnimGraphNode_SaveCachedPose"),
			TEXT("/Script/AnimGraph.AnimGraphNode_UseCachedPose"),
			TEXT("/Script/AnimGraph.AnimGraphNode_LinkedInputPose"),
			TEXT("/Script/AnimGraph.AnimGraphNode_TwoBoneIK"),             // IK, targets from C++
			TEXT("/Script/AnimGraph.AnimGraphNode_LocalToComponentSpace"), // space conversions around IK nodes
			TEXT("/Script/AnimGraph.AnimGraphNode_ComponentToLocalSpace"),
			TEXT("/Script/ControlRigDeveloper.AnimGraphNode_ControlRig"),  // runs a (whitelisted) Control Rig, targets from C++
		};
		return Classes;
	}

	/** Nodes of a state machine graph: the states, their transitions, the entry. */
	const TSet<FString>& StateMachineNodeClasses()
	{
		static const TSet<FString> Classes = {
			TEXT("/Script/AnimGraph.AnimStateEntryNode"),
			TEXT("/Script/AnimGraph.AnimStateNode"),
			TEXT("/Script/AnimGraph.AnimStateConduitNode"),
			TEXT("/Script/AnimGraph.AnimStateTransitionNode"),
		};
		return Classes;
	}

	const FString TransitionResultClass = TEXT("/Script/AnimGraph.AnimGraphNode_TransitionResult");

	/** A simple comparison of the math library (A > B, A == B...): the only operator a transition may use. */
	bool IsComparison(const UEdGraphNode& Node)
	{
		const UK2Node_CallFunction* Call = Cast<UK2Node_CallFunction>(&Node);
		const UFunction* Function = Call ? Call->GetTargetFunction() : nullptr;
		if (!Function || Function->GetOwnerClass() != UKismetMathLibrary::StaticClass())
		{
			return false;
		}
		const FString Name = Function->GetName();
		for (const TCHAR* Prefix : {TEXT("Greater_"), TEXT("GreaterEqual_"), TEXT("Less_"), TEXT("LessEqual_"), TEXT("EqualEqual_"), TEXT("NotEqual_")})
		{
			if (Name.StartsWith(Prefix, ESearchCase::CaseSensitive))
			{
				return true;
			}
		}
		return false;
	}

	/** Empty when the node reads a variable declared in C++; otherwise the reason it is refused. */
	FString CheckVariableRead(const UK2Node_VariableGet& Get)
	{
		const FProperty* Property = Get.GetPropertyForVariable();
		if (!Property)
		{
			return TEXT("variable not found");
		}
		const UClass* Owner = Property->GetOwnerClass();
		if (!Owner || !Owner->HasAnyClassFlags(CLASS_Native))
		{
			return TEXT("reads a Blueprint variable: animation variables must be declared and computed in C++");
		}
		return FString();
	}

	/** Our modules' native classes live in /Script/Eudoria, /Script/EudoriaEditor, /Script/EudoriaCore... */
	bool IsOurNativeClass(const UClass* Class)
	{
		return Class && Class->HasAnyClassFlags(CLASS_Native)
			&& Class->GetOutermost()->GetName().StartsWith(TEXT("/Script/Eudoria"), ESearchCase::CaseSensitive);
	}

	/** Old-style (UControlRigBlueprint, a Blueprint) or new-style (UControlRigEditorAsset, 5.8) Control Rig. */
	bool IsRigVMAssetClass(const UClass* Class)
	{
		for (const UClass* Each = Class; Each; Each = Each->GetSuperClass())
		{
			const FString Path = Each->GetPathName();
			if (Path == TEXT("/Script/RigVMDeveloper.RigVMBlueprint") || Path == TEXT("/Script/RigVMDeveloper.RigVMEditorAsset"))
			{
				return true;
			}
		}
		return false;
	}

	/** Rule R1, points 1 and 2, for one of our animation Blueprints. */
	TArray<FString> FindAnimBlueprintViolations(const UAnimBlueprint& AnimBlueprint)
	{
		TArray<FString> Violations;
		if (!IsOurNativeClass(AnimBlueprint.ParentClass))
		{
			Violations.Add(FString::Printf(TEXT("parent class %s is not a C++ class of our modules (ADR-0010, point 2)"),
				AnimBlueprint.ParentClass ? *AnimBlueprint.ParentClass->GetPathName() : TEXT("(none)")));
		}

		TArray<UEdGraph*> Graphs;
		AnimBlueprint.GetAllGraphs(Graphs);
		for (const UEdGraph* Graph : Graphs)
		{
			if (!Graph)
			{
				continue;
			}
			if (Graph->IsA<UAnimationTransitionGraph>())
			{
				// A transition reads one C++ variable and compares it at most once (a bool can be wired directly).
				int32 Reads = 0;
				int32 Comparisons = 0;
				for (const UEdGraphNode* Node : Graph->Nodes)
				{
					if (!Node || Node->IsA<UEdGraphNode_Comment>() || Node->IsA<UK2Node_Knot>()
						|| Node->GetClass()->GetPathName() == TransitionResultClass)
					{
						continue;
					}
					if (const UK2Node_VariableGet* Get = Cast<UK2Node_VariableGet>(Node))
					{
						const FString Reason = CheckVariableRead(*Get);
						if (!Reason.IsEmpty())
						{
							Violations.Add(FString::Printf(TEXT("%s: %s"), *Describe(*Graph, *Node), *Reason));
						}
						if (++Reads == 2)
						{
							Violations.Add(FString::Printf(TEXT("%s: a transition reads one variable only"), *Describe(*Graph, *Node)));
						}
					}
					else if (IsComparison(*Node))
					{
						if (++Comparisons == 2)
						{
							Violations.Add(FString::Printf(TEXT("%s: a transition makes one comparison at most"), *Describe(*Graph, *Node)));
						}
					}
					else
					{
						Violations.Add(FString::Printf(TEXT("%s: not allowed in a transition (one variable read, one comparison at most)"), *Describe(*Graph, *Node)));
					}
				}
			}
			else if (Graph->IsA<UAnimationStateMachineGraph>())
			{
				for (const UEdGraphNode* Node : Graph->Nodes)
				{
					if (Node && !Node->IsA<UEdGraphNode_Comment>() && !IsExactly(*Node, StateMachineNodeClasses()))
					{
						Violations.Add(FString::Printf(TEXT("%s: not allowed in a state machine"), *Describe(*Graph, *Node)));
					}
				}
			}
			else if (Graph->IsA<UAnimationGraph>())
			{
				// The animation graph, its layers, the states, the custom blends: only assemble poses.
				for (const UEdGraphNode* Node : Graph->Nodes)
				{
					if (!Node || Node->IsA<UEdGraphNode_Comment>() || Node->IsA<UK2Node_Knot>() || IsExactly(*Node, PoseNodeClasses()))
					{
						continue;
					}
					if (const UK2Node_VariableGet* Get = Cast<UK2Node_VariableGet>(Node))
					{
						const FString Reason = CheckVariableRead(*Get);
						if (!Reason.IsEmpty())
						{
							Violations.Add(FString::Printf(TEXT("%s: %s"), *Describe(*Graph, *Node), *Reason));
						}
						continue;
					}
					Violations.Add(FString::Printf(TEXT("%s: not in the closed list of pose nodes (ADR-0010, point 2)"), *Describe(*Graph, *Node)));
				}
			}
			else
			{
				// Event graph, functions, macros: no logic at all, as for every Blueprint.
				for (const UEdGraphNode* Node : Graph->Nodes)
				{
					if (Node && !IsHarmlessNode(*Node))
					{
						Violations.Add(FString::Printf(TEXT("%s: logic in an event graph or function (ADR-0010, point 1)"), *Describe(*Graph, *Node)));
					}
				}
			}
		}
		return Violations;
	}

	const EudoriaBlueprintRules::FWhitelistEntry* FindEntry(const TArray<EudoriaBlueprintRules::FWhitelistEntry>& Whitelist, const FString& PackageName)
	{
		return Whitelist.FindByPredicate([&PackageName](const EudoriaBlueprintRules::FWhitelistEntry& Entry) { return Entry.PackageName == PackageName; });
	}

	/** On the whitelist AND unchanged (same SHA-1 as recorded). */
	bool IsWhitelistedUntouched(const UObject& Asset, const TArray<EudoriaBlueprintRules::FWhitelistEntry>& Whitelist)
	{
		const FString PackageName = Asset.GetOutermost()->GetName();
		const EudoriaBlueprintRules::FWhitelistEntry* Entry = FindEntry(Whitelist, PackageName);
		return Entry && EudoriaBlueprintRules::ComputePackageSha1(PackageName) == Entry->Sha1;
	}

	const TCHAR* RefusedControlRig = TEXT("Control Rig not on the whitelist: Control Rigs written by us are forbidden, Epic's are accepted untouched only (ADR-0010, points 3 and 4)");
}

namespace EudoriaBlueprintRules
{
	TArray<FString> FindLogic(const UBlueprint& Blueprint)
	{
		TArray<UEdGraph*> Graphs;
		Blueprint.GetAllGraphs(Graphs);

		TArray<FString> Logic;
		for (const UEdGraph* Graph : Graphs)
		{
			if (!Graph)
			{
				continue;
			}
			for (const UEdGraphNode* Node : Graph->Nodes)
			{
				if (Node && !IsHarmlessNode(*Node))
				{
					Logic.Add(Describe(*Graph, *Node));
				}
			}
		}
		return Logic;
	}

	TArray<FString> FindViolations(const UBlueprint& Blueprint, const TArray<FWhitelistEntry>& Whitelist)
	{
		if (IsWhitelistedUntouched(Blueprint, Whitelist))
		{
			return {};
		}
		if (IsRigVMAssetClass(Blueprint.GetClass()))
		{
			return {FString(RefusedControlRig)};
		}
		if (const UAnimBlueprint* AnimBlueprint = Cast<UAnimBlueprint>(&Blueprint))
		{
			return FindAnimBlueprintViolations(*AnimBlueprint);
		}
		TArray<FString> Violations;
		for (const FString& Line : FindLogic(Blueprint))
		{
			Violations.Add(FString::Printf(TEXT("%s: logic in a Blueprint (ADR-0003, move it to C++)"), *Line));
		}
		return Violations;
	}

	FString GetWhitelistPath()
	{
		return FPaths::Combine(FPaths::ProjectConfigDir(), TEXT("EudoriaBlueprintWhitelist.txt"));
	}

	TArray<FWhitelistEntry> LoadWhitelist(const FString& FilePath, TArray<FString>& OutErrors)
	{
		TArray<FString> Lines;
		if (!FFileHelper::LoadFileToStringArray(Lines, *FilePath))
		{
			OutErrors.Add(FString::Printf(TEXT("whitelist not found: %s"), *FilePath));
			return {};
		}
		TArray<FWhitelistEntry> Entries;
		for (int32 Index = 0; Index < Lines.Num(); ++Index)
		{
			FString Line = Lines[Index];
			int32 Hash = INDEX_NONE;
			if (Line.FindChar(TEXT('#'), Hash))
			{
				Line.LeftInline(Hash);
			}
			Line.TrimStartAndEndInline();
			if (Line.IsEmpty())
			{
				continue;
			}
			TArray<FString> Parts;
			Line.ParseIntoArrayWS(Parts);
			const bool bSha1 = Parts.Num() == 2 && Parts[0].Len() == 40
				&& Algo::AllOf(Parts[0], [](TCHAR C) { return FChar::IsDigit(C) || (C >= TEXT('a') && C <= TEXT('f')); });
			if (!bSha1 || !FPackageName::IsValidLongPackageName(Parts[1]))
			{
				OutErrors.Add(FString::Printf(TEXT("%s, line %d: expected \"<sha1 in lowercase hex> <package path>\""), *FilePath, Index + 1));
				continue;
			}
			Entries.Add({Parts[1], Parts[0]});
		}
		return Entries;
	}

	FString ComputePackageSha1(const FString& PackageName)
	{
		FString FileName;
		if (!FPackageName::TryConvertLongPackageNameToFilename(PackageName, FileName, FPackageName::GetAssetPackageExtension()))
		{
			return FString();
		}
		TArray<uint8> Bytes;
		if (!FFileHelper::LoadFileToArray(Bytes, *FileName, FILEREAD_Silent))
		{
			return FString();
		}
		FSHAHash Hash;
		FSHA1::HashBuffer(Bytes.GetData(), Bytes.Num(), Hash.Hash);
		return Hash.ToString().ToLower();
	}

	TArray<FString> CheckWhitelist(const TArray<FWhitelistEntry>& Whitelist)
	{
		TArray<FString> Problems;
		for (const FWhitelistEntry& Entry : Whitelist)
		{
			const FString Actual = ComputePackageSha1(Entry.PackageName);
			if (Actual.IsEmpty())
			{
				Problems.Add(FString::Printf(TEXT("%s: whitelisted Epic asset missing (run tools/dev/setup-avatars.ps1)"), *Entry.PackageName));
			}
			else if (Actual != Entry.Sha1)
			{
				Problems.Add(FString::Printf(TEXT("%s: whitelisted Epic asset changed (SHA-1 %s, expected %s): it is no longer accepted as it is; "
					"restore it with tools/dev/setup-avatars.ps1, or treat it as our own asset (ADR-0010, point 3)"), *Entry.PackageName, *Actual, *Entry.Sha1));
			}
		}
		return Problems;
	}

	TArray<FName> GetProjectContentRoots()
	{
		TArray<FName> Roots = {TEXT("/Game")};
		for (const TSharedRef<IPlugin>& Plugin : IPluginManager::Get().GetEnabledPluginsWithContent())
		{
			if (Plugin->GetLoadedFrom() == EPluginLoadedFrom::Project)
			{
				FString MountPoint = Plugin->GetMountedAssetPath();
				MountPoint.RemoveFromEnd(TEXT("/"));
				Roots.AddUnique(FName(*MountPoint));
			}
		}
		return Roots;
	}

	const TArray<FString>& GetWorkshopContentPaths()
	{
		static const TArray<FString> Paths = {TEXT("/Game/AvatarFaces")};
		return Paths;
	}

	bool IsWorkshopContent(const FString& PackageName)
	{
		for (const FString& Path : GetWorkshopContentPaths())
		{
			if (PackageName.StartsWith(Path + TEXT("/"), ESearchCase::IgnoreCase))
			{
				return true;
			}
		}
		return false;
	}

	TArray<FString> ScanProjectBlueprints(int32& OutBlueprintCount)
	{
		TArray<FString> Problems;
		TArray<FString> WhitelistErrors;
		const TArray<FWhitelistEntry> Whitelist = LoadWhitelist(GetWhitelistPath(), WhitelistErrors);
		Problems.Append(WhitelistErrors);
		Problems.Append(CheckWhitelist(Whitelist));

		IAssetRegistry& Registry = FAssetRegistryModule::GetRegistry();
		Registry.SearchAllAssets(/*bSynchronousSearch*/ true);

		FARFilter Filter;
		Filter.ClassPaths.Add(UBlueprint::StaticClass()->GetClassPathName()); // widget, animation, Control Rig Blueprints...
		Filter.ClassPaths.Add(FTopLevelAssetPath(TEXT("/Script/RigVMDeveloper"), TEXT("RigVMEditorAsset"))); // 5.8 Control Rigs (not Blueprints)
		Filter.bRecursiveClasses = true;
		Filter.PackagePaths = GetProjectContentRoots();
		Filter.bRecursivePaths = true;

		TArray<FAssetData> Assets;
		Registry.GetAssets(Filter, Assets);

		OutBlueprintCount = 0;
		for (const FAssetData& Asset : Assets)
		{
			if (IsWorkshopContent(Asset.PackageName.ToString()))
			{
				continue;
			}
			const UObject* Object = Asset.GetAsset();
			if (!Object)
			{
				continue;
			}
			++OutBlueprintCount;
			TArray<FString> Violations;
			if (const UBlueprint* Blueprint = Cast<UBlueprint>(Object))
			{
				Violations = FindViolations(*Blueprint, Whitelist);
			}
			else if (IsRigVMAssetClass(Object->GetClass()) && !IsWhitelistedUntouched(*Object, Whitelist))
			{
				Violations.Add(RefusedControlRig);
			}
			for (const FString& Line : Violations)
			{
				Problems.Add(FString::Printf(TEXT("%s -> %s"), *Asset.GetObjectPathString(), *Line));
			}
		}
		return Problems;
	}
}
