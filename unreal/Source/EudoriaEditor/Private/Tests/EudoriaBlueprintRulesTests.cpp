// "No logic in Blueprints" check (ADR-0003) and its animation rule R1 (ADR-0010), run with the other tests by
// tools/dev/test-unreal.ps1. Category: Eudoria.Editor.

#include "Animation/AnimBlueprint.h"
#include "Animation/AnimBlueprintGeneratedClass.h"
#include "Animation/AnimInstance.h"
#include "AnimationStateMachineGraph.h"
#include "AnimationTransitionGraph.h"
#include "AnimGraphNode_SequencePlayer.h"
#include "AnimGraphNode_StateMachine.h"
#include "AnimStateNode.h"
#include "AnimStateTransitionNode.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "EdGraph/EdGraph.h"
#include "EudoriaBlueprintRules.h"
#include "EudoriaTestAnimInstance.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "K2Node_CallFunction.h"
#include "K2Node_VariableGet.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace EudoriaBlueprintRulesTests
{
	constexpr EAutomationTestFlags EditorTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/** A throwaway folder, in memory only: what the tests create there is never saved, and is removed at the end. */
	FString NewTempFolder()
	{
		return FString::Printf(TEXT("/Game/__EudoriaTmp_%s"), *FGuid::NewGuid().ToString(EGuidFormats::Digits));
	}

	UAnimBlueprint* CreateTempAnimBlueprint(const FString& PackageName, UClass* ParentClass)
	{
		UPackage* Package = CreatePackage(*PackageName);
		UAnimBlueprint* Blueprint = Cast<UAnimBlueprint>(FKismetEditorUtilities::CreateBlueprint(ParentClass, Package,
			FName(*FPackageName::GetShortName(PackageName)), BPTYPE_Normal, UAnimBlueprint::StaticClass(), UAnimBlueprintGeneratedClass::StaticClass()));
		if (Blueprint)
		{
			Blueprint->bIsTemplate = true; // no skeleton needed
			FAssetRegistryModule::AssetCreated(Blueprint);
		}
		return Blueprint;
	}

	/** Registry entry and objects removed; nothing was ever written to disk. */
	void Discard(UBlueprint* Blueprint)
	{
		if (!Blueprint)
		{
			return;
		}
		UPackage* Package = Blueprint->GetOutermost();
		FAssetRegistryModule::AssetDeleted(Blueprint);
		Blueprint->ClearFlags(RF_Public | RF_Standalone);
		Blueprint->MarkAsGarbage();
		Package->ClearFlags(RF_Public | RF_Standalone);
		Package->MarkAsGarbage();
	}

	UK2Node_CallFunction* AddCall(UEdGraph& Graph, UClass* Library, FName Function)
	{
		FGraphNodeCreator<UK2Node_CallFunction> Creator(Graph);
		UK2Node_CallFunction* Node = Creator.CreateNode();
		Node->SetFromFunction(Library->FindFunctionByName(Function));
		Creator.Finalize();
		return Node;
	}

	UK2Node_VariableGet* AddRead(UEdGraph& Graph, FName Variable)
	{
		FGraphNodeCreator<UK2Node_VariableGet> Creator(Graph);
		UK2Node_VariableGet* Node = Creator.CreateNode();
		Node->VariableReference.SetSelfMember(Variable);
		Creator.Finalize();
		return Node;
	}

	template <typename TNode>
	TNode* AddNode(UEdGraph& Graph)
	{
		FGraphNodeCreator<TNode> Creator(Graph);
		TNode* Node = Creator.CreateNode();
		Creator.Finalize();
		return Node;
	}

	bool AnyContains(const TArray<FString>& Lines, const FString& Text)
	{
		return Lines.ContainsByPredicate([&Text](const FString& Line) { return Line.Contains(Text); });
	}

	TArray<EudoriaBlueprintRules::FWhitelistEntry> OneEntry(const FString& PackageName, const FString& Sha1)
	{
		TArray<EudoriaBlueprintRules::FWhitelistEntry> Entries;
		Entries.Add({PackageName, Sha1});
		return Entries;
	}

	const FString CrPackage = TEXT("/Game/MetaHumans/Common/Face/CR_MetaHuman_HeadMovement_IK_Proc");
	const FString FaceAbpPackage = TEXT("/Game/MetaHumans/Common/Face/ABP_Face_PostProcess");

	UBlueprint* LoadBlueprint(const FString& PackageName)
	{
		return LoadObject<UBlueprint>(nullptr, *(PackageName + TEXT(".") + FPackageName::GetShortName(PackageName)));
	}
}

using namespace EudoriaBlueprintRulesTests;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEudoriaNoBlueprintLogicTest, "Eudoria.Editor.NoBlueprintLogic", EudoriaBlueprintRulesTests::EditorTestFlags)
bool FEudoriaNoBlueprintLogicTest::RunTest(const FString&)
{
	int32 Checked = 0;
	const TArray<FString> Problems = EudoriaBlueprintRules::ScanProjectBlueprints(Checked);
	AddInfo(FString::Printf(TEXT("%d Blueprint(s) and Control Rig(s) checked under %d content root(s)."), Checked, EudoriaBlueprintRules::GetProjectContentRoots().Num()));
	for (const FString& Line : Problems)
	{
		AddError(FString::Printf(TEXT("Forbidden by ADR-0003 / ADR-0010: %s"), *Line));
	}
	return Problems.IsEmpty();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEudoriaNoBlueprintLogicDetectsFaultTest, "Eudoria.Editor.NoBlueprintLogicDetectsFaultyBlueprint", EudoriaBlueprintRulesTests::EditorTestFlags)
bool FEudoriaNoBlueprintLogicDetectsFaultTest::RunTest(const FString&)
{
	const FString PackageName = NewTempFolder() + TEXT("/BP_Faulty");
	UPackage* Package = CreatePackage(*PackageName);
	UBlueprint* Blueprint = FKismetEditorUtilities::CreateBlueprint(AActor::StaticClass(), Package, TEXT("BP_Faulty"), BPTYPE_Normal);
	if (!TestNotNull(TEXT("temporary Blueprint created"), Blueprint))
	{
		return false;
	}
	FAssetRegistryModule::AssetCreated(Blueprint);

	// 1. A brand-new actor Blueprint (ghost BeginPlay/Tick, empty construction script) is compliant.
	TestEqual(TEXT("new Blueprint: Unreal's own ghost nodes are not logic"), EudoriaBlueprintRules::FindLogic(*Blueprint).Num(), 0);

	// 2. Add one real node (Print String) to the event graph: it must be detected, by the rule and by the project scan.
	UEdGraph* EventGraph = FBlueprintEditorUtils::FindEventGraph(Blueprint);
	if (TestNotNull(TEXT("event graph"), EventGraph))
	{
		AddCall(*EventGraph, UKismetSystemLibrary::StaticClass(), GET_FUNCTION_NAME_CHECKED(UKismetSystemLibrary, PrintString));

		const TArray<FString> Logic = EudoriaBlueprintRules::FindLogic(*Blueprint);
		TestEqual(TEXT("one logic node detected"), Logic.Num(), 1);
		if (Logic.Num() == 1)
		{
			AddInfo(FString::Printf(TEXT("Detected: %s"), *Logic[0]));
			TestTrue(TEXT("the report names the node class"), Logic[0].Contains(TEXT("K2Node_CallFunction")));
		}

		int32 Checked = 0;
		const TArray<FString> Scan = EudoriaBlueprintRules::ScanProjectBlueprints(Checked);
		TestTrue(TEXT("the project scan reports the faulty Blueprint"),
			Scan.ContainsByPredicate([&PackageName](const FString& Line) { return Line.StartsWith(PackageName); }));
	}

	// 3. Remove everything.
	Discard(Blueprint);
	TestFalse(TEXT("no file on disk"), FPackageName::DoesPackageExist(PackageName));

	int32 Checked = 0;
	const TArray<FString> After = EudoriaBlueprintRules::ScanProjectBlueprints(Checked);
	TestFalse(TEXT("the throwaway Blueprint is gone from the scan"),
		After.ContainsByPredicate([&PackageName](const FString& Line) { return Line.StartsWith(PackageName); }));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEudoriaAnimBlueprintRuleTest, "Eudoria.Editor.AnimBlueprintRuleR1", EudoriaBlueprintRulesTests::EditorTestFlags)
bool FEudoriaAnimBlueprintRuleTest::RunTest(const FString&)
{
	const TArray<EudoriaBlueprintRules::FWhitelistEntry> NoWhitelist;
	const FString Folder = NewTempFolder();

	// 1. A compliant animation Blueprint: child of our C++ class; the animation graph plays a sequence, reads a C++
	//    variable and runs a state machine whose transition compares one C++ variable once.
	UAnimBlueprint* Blueprint = CreateTempAnimBlueprint(Folder + TEXT("/ABP_Compliant"), UEudoriaTestAnimInstance::StaticClass());
	if (!TestNotNull(TEXT("temporary animation Blueprint created"), Blueprint))
	{
		return false;
	}
	UEdGraph* AnimGraph = nullptr;
	for (UEdGraph* Graph : Blueprint->FunctionGraphs)
	{
		if (Graph && Graph->GetFName() == UEdGraphSchema_K2::GN_AnimGraph)
		{
			AnimGraph = Graph;
		}
	}
	UEdGraph* EventGraph = FBlueprintEditorUtils::FindEventGraph(Blueprint);
	if (!TestNotNull(TEXT("animation graph"), AnimGraph) || !TestNotNull(TEXT("event graph"), EventGraph))
	{
		Discard(Blueprint);
		return false;
	}
	AddNode<UAnimGraphNode_SequencePlayer>(*AnimGraph);
	AddRead(*AnimGraph, GET_MEMBER_NAME_CHECKED(UEudoriaTestAnimInstance, bMoving));
	UAnimGraphNode_StateMachine* StateMachine = AddNode<UAnimGraphNode_StateMachine>(*AnimGraph);
	UEdGraph* StateMachineGraph = StateMachine->EditorStateMachineGraph;
	UEdGraph* TransitionGraph = nullptr;
	if (TestNotNull(TEXT("state machine graph"), StateMachineGraph))
	{
		AddNode<UAnimStateNode>(*StateMachineGraph);
		TransitionGraph = AddNode<UAnimStateTransitionNode>(*StateMachineGraph)->BoundGraph;
	}
	if (!TestNotNull(TEXT("transition graph"), TransitionGraph))
	{
		Discard(Blueprint);
		return false;
	}
	AddRead(*TransitionGraph, GET_MEMBER_NAME_CHECKED(UEudoriaTestAnimInstance, Speed));
	AddCall(*TransitionGraph, UKismetMathLibrary::StaticClass(), GET_FUNCTION_NAME_CHECKED(UKismetMathLibrary, Greater_DoubleDouble));

	const TArray<FString> Compliant = EudoriaBlueprintRules::FindViolations(*Blueprint, NoWhitelist);
	for (const FString& Line : Compliant)
	{
		AddInfo(FString::Printf(TEXT("Unexpected: %s"), *Line));
	}
	TestEqual(TEXT("compliant animation Blueprint: no violation"), Compliant.Num(), 0);

	// 2. One fault at a time: it must be reported, and the Blueprint is compliant again once the node is removed.
	auto ExpectFault = [this, Blueprint, &NoWhitelist](const TCHAR* What, UEdGraph& Graph, UEdGraphNode* Node, const TCHAR* Expected)
	{
		const TArray<FString> Violations = EudoriaBlueprintRules::FindViolations(*Blueprint, NoWhitelist);
		if (TestTrue(FString::Printf(TEXT("%s: reported"), What), AnyContains(Violations, Expected)) && Violations.Num() > 0)
		{
			AddInfo(FString::Printf(TEXT("Detected (%s): %s"), What, *Violations[0]));
		}
		Graph.RemoveNode(Node);
		TestEqual(FString::Printf(TEXT("%s: compliant again once removed"), What), EudoriaBlueprintRules::FindViolations(*Blueprint, NoWhitelist).Num(), 0);
	};
	ExpectFault(TEXT("Print String in the event graph"), *EventGraph,
		AddCall(*EventGraph, UKismetSystemLibrary::StaticClass(), GET_FUNCTION_NAME_CHECKED(UKismetSystemLibrary, PrintString)),
		TEXT("logic in an event graph"));
	ExpectFault(TEXT("function call in the animation graph"), *AnimGraph,
		AddCall(*AnimGraph, UKismetMathLibrary::StaticClass(), GET_FUNCTION_NAME_CHECKED(UKismetMathLibrary, Add_DoubleDouble)),
		TEXT("not in the closed list of pose nodes"));
	ExpectFault(TEXT("second variable read in a transition"), *TransitionGraph,
		AddRead(*TransitionGraph, GET_MEMBER_NAME_CHECKED(UEudoriaTestAnimInstance, bMoving)),
		TEXT("reads one variable only"));
	ExpectFault(TEXT("second comparison in a transition"), *TransitionGraph,
		AddCall(*TransitionGraph, UKismetMathLibrary::StaticClass(), GET_FUNCTION_NAME_CHECKED(UKismetMathLibrary, Less_DoubleDouble)),
		TEXT("one comparison at most"));
	ExpectFault(TEXT("arithmetic in a transition"), *TransitionGraph,
		AddCall(*TransitionGraph, UKismetMathLibrary::StaticClass(), GET_FUNCTION_NAME_CHECKED(UKismetMathLibrary, Add_DoubleDouble)),
		TEXT("not allowed in a transition"));
	ExpectFault(TEXT("sequence player in a state machine graph"), *StateMachineGraph,
		AddNode<UAnimGraphNode_SequencePlayer>(*StateMachineGraph), TEXT("not allowed in a state machine"));
	Discard(Blueprint);

	// 3. An animation Blueprint whose parent is the engine's UAnimInstance (not one of our C++ classes) is refused.
	UAnimBlueprint* EngineChild = CreateTempAnimBlueprint(Folder + TEXT("/ABP_EngineParent"), UAnimInstance::StaticClass());
	if (TestNotNull(TEXT("temporary animation Blueprint with the engine parent"), EngineChild))
	{
		TestTrue(TEXT("engine parent: refused"), AnyContains(EudoriaBlueprintRules::FindViolations(*EngineChild, NoWhitelist), TEXT("is not a C++ class of our modules")));
		Discard(EngineChild);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEudoriaBlueprintWhitelistTest, "Eudoria.Editor.BlueprintWhitelist", EudoriaBlueprintRulesTests::EditorTestFlags)
bool FEudoriaBlueprintWhitelistTest::RunTest(const FString&)
{
	using EudoriaBlueprintRules::FWhitelistEntry;

	// 1. The project's whitelist reads without error.
	TArray<FString> Errors;
	const TArray<FWhitelistEntry> Whitelist = EudoriaBlueprintRules::LoadWhitelist(EudoriaBlueprintRules::GetWhitelistPath(), Errors);
	TestEqual(TEXT("project whitelist: no format error"), Errors.Num(), 0);
	TestTrue(TEXT("project whitelist: not empty"), Whitelist.Num() > 0);

	// 2. A malformed line is reported (file in Saved/, deleted at the end).
	const FString BadFile = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("EudoriaWhitelistTest.txt"));
	FFileHelper::SaveStringToFile(TEXT("# comment\n\nnot-a-sha1 /Game/Nowhere\n"), *BadFile);
	TArray<FString> BadErrors;
	TestEqual(TEXT("malformed whitelist: no entry"), EudoriaBlueprintRules::LoadWhitelist(BadFile, BadErrors).Num(), 0);
	TestTrue(TEXT("malformed whitelist: line 3 reported"), AnyContains(BadErrors, TEXT("line 3")));
	IFileManager::Get().Delete(*BadFile);

	// 3. A listed asset missing on disk is reported.
	TestTrue(TEXT("missing asset: reported"), AnyContains(EudoriaBlueprintRules::CheckWhitelist(
		OneEntry(TEXT("/Game/__EudoriaNowhere/ABP_Missing"), FString::ChrN(40, TEXT('0')))), TEXT("missing")));

	// 4. A listed asset whose SHA-1 differs is reported (any asset of the repository does for this case).
	const FString RepoAsset = TEXT("/Game/Fab/MaterialFunctions/QMF_AOAdjustments");
	const FString RepoSha1 = EudoriaBlueprintRules::ComputePackageSha1(RepoAsset);
	if (TestFalse(TEXT("repository asset found for the SHA-1 cases"), RepoSha1.IsEmpty()))
	{
		TestEqual(TEXT("right SHA-1: accepted"), EudoriaBlueprintRules::CheckWhitelist(OneEntry(RepoAsset, RepoSha1)).Num(), 0);
		TestTrue(TEXT("changed SHA-1: reported"), AnyContains(EudoriaBlueprintRules::CheckWhitelist(
			OneEntry(RepoAsset, FString::ChrN(40, TEXT('0')))), TEXT("changed")));
	}

	// 5. With Epic's content (tools/dev/setup-avatars.ps1): its Control Rig and animation Blueprint pass only with the whitelist.
	UBlueprint* ControlRig = EudoriaBlueprintRules::ComputePackageSha1(CrPackage).IsEmpty() ? nullptr : LoadBlueprint(CrPackage);
	UBlueprint* FaceAbp = EudoriaBlueprintRules::ComputePackageSha1(FaceAbpPackage).IsEmpty() ? nullptr : LoadBlueprint(FaceAbpPackage);
	if (!ControlRig || !FaceAbp)
	{
		AddWarning(TEXT("Epic avatar content absent: whitelist cases on real assets skipped (run tools/dev/setup-avatars.ps1)."));
		return true;
	}
	TestTrue(TEXT("Epic Control Rig without whitelist: refused"),
		AnyContains(EudoriaBlueprintRules::FindViolations(*ControlRig, {}), TEXT("Control Rig not on the whitelist")));
	TestEqual(TEXT("Epic Control Rig on the whitelist: accepted"), EudoriaBlueprintRules::FindViolations(*ControlRig, Whitelist).Num(), 0);
	TestTrue(TEXT("Epic animation Blueprint without whitelist: refused"), EudoriaBlueprintRules::FindViolations(*FaceAbp, {}).Num() > 0);
	TestEqual(TEXT("Epic animation Blueprint on the whitelist: accepted"), EudoriaBlueprintRules::FindViolations(*FaceAbp, Whitelist).Num(), 0);
	TestTrue(TEXT("Epic animation Blueprint listed with a wrong SHA-1: no longer accepted"),
		EudoriaBlueprintRules::FindViolations(*FaceAbp, OneEntry(FaceAbpPackage, FString::ChrN(40, TEXT('0')))).Num() > 0);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
