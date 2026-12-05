#include "EudoriaAvatarEditorLibrary.h"

#include "Animation/MorphTarget.h"
#include "Animation/Skeleton.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/Paths.h"
#include "Rendering/SkeletalMeshLODModel.h"
#include "Rendering/SkeletalMeshModel.h"
#include "UObject/UObjectHash.h"
#include "UObject/UnrealType.h"

USkeletalMesh* UEudoriaAvatarEditorLibrary::GetSkeletonPreviewMesh(USkeleton* Skeleton)
{
	return Skeleton ? const_cast<const USkeleton*>(Skeleton)->GetPreviewMesh() : nullptr;
}

bool UEudoriaAvatarEditorLibrary::SetSkeletonPreviewMesh(USkeleton* Skeleton, USkeletalMesh* Mesh)
{
	if (!Skeleton || !Mesh || Mesh->GetSkeleton() != Skeleton)
	{
		return false;
	}
	Skeleton->SetPreviewMesh(Mesh, /*bMarkAsDirty*/ true);
	return true;
}

namespace
{
	/** Sets a bool property to true; returns 1 if it changed, 0 if it was already true. */
	int32 TurnOn(UObject& Object, FBoolProperty& Flag)
	{
		if (Flag.GetPropertyValue_InContainer(&Object))
		{
			return 0;
		}
		Object.Modify();
		Flag.SetPropertyValue_InContainer(&Object, true);
		return 1;
	}
}

int32 UEudoriaAvatarEditorLibrary::EnableRealTimeMorphs(UObject* CustomizableObject, const FString& MeshNameContains, FString& Report)
{
	Report.Reset();
	if (!CustomizableObject || CustomizableObject->GetClass()->GetPathName() != TEXT("/Script/CustomizableObject.CustomizableObject"))
	{
		Report = TEXT("not a customizable object");
		return -1;
	}
	FBoolProperty* ObjectFlag = FindFProperty<FBoolProperty>(CustomizableObject->GetClass(), TEXT("bEnableRealTimeMorphTargets"));
	if (!ObjectFlag)
	{
		Report = TEXT("setting bEnableRealTimeMorphTargets not found (Mutable changed?)");
		return -1;
	}
	int32 Changed = TurnOn(*CustomizableObject, *ObjectFlag);
	Report += FString::Printf(TEXT("object flag %s; "), Changed ? TEXT("turned on") : TEXT("already on"));

	int32 Matching = 0;
	TArray<UObject*> SubObjects;
	GetObjectsWithOuter(CustomizableObject, SubObjects, EGetObjectsFlags::IncludeNestedObjects);
	for (UObject* Node : SubObjects)
	{
		FSoftObjectProperty* MeshProperty = FindFProperty<FSoftObjectProperty>(Node->GetClass(), TEXT("SkeletalMesh"));
		FBoolProperty* UseAll = FindFProperty<FBoolProperty>(Node->GetClass(), TEXT("bUseAllRealTimeMorphs"));
		if (!MeshProperty || !UseAll)
		{
			continue;
		}
		const FString MeshPath = MeshProperty->GetPropertyValue_InContainer(Node).ToSoftObjectPath().ToString();
		if (!MeshPath.Contains(MeshNameContains))
		{
			continue;
		}
		++Matching;
		const int32 NodeChanged = TurnOn(*Node, *UseAll);
		Changed += NodeChanged;
		Report += FString::Printf(TEXT("node %s (%s): %s; "), *Node->GetName(), *FPaths::GetBaseFilename(MeshPath),
			NodeChanged ? TEXT("turned on") : TEXT("already on"));
	}
	if (Matching == 0)
	{
		// Epic's object takes the head as a mesh parameter ("Head"): the object's flag is enough (validated in 2.1).
		Report += FString::Printf(TEXT("no skeletal mesh node with a mesh containing '%s' (mesh given by a parameter)"), *MeshNameContains);
	}
	if (Changed > 0)
	{
		CustomizableObject->MarkPackageDirty();
	}
	return Changed;
}

bool UEudoriaAvatarEditorLibrary::MeasureMorphTarget(USkeletalMesh* Mesh, FName MorphName, int32 LodIndex,
	const TArray<FString>& PinnedBonePrefixes, float MinPinnedWeight, const TArray<FVector>& WatchedPositions,
	FEudoriaMorphMeasure& Measure, FString& Error)
{
	Measure = FEudoriaMorphMeasure();
	const FSkeletalMeshModel* Model = Mesh ? Mesh->GetImportedModel() : nullptr;
	if (!Model || !Model->LODModels.IsValidIndex(LodIndex))
	{
		Error = FString::Printf(TEXT("no LOD %d in %s"), LodIndex, *GetNameSafe(Mesh));
		return false;
	}
	const UMorphTarget* Morph = Mesh->FindMorphTarget(MorphName);
	if (!Morph)
	{
		Error = FString::Printf(TEXT("no morph target %s in %s"), *MorphName.ToString(), *Mesh->GetName());
		return false;
	}

	// Share of each vertex's skin weight that goes to the pinned bones, indexed like the morph deltas (SourceIdx).
	const FReferenceSkeleton& RefSkeleton = Mesh->GetRefSkeleton();
	TArray<bool> PinnedBone;
	PinnedBone.SetNumZeroed(RefSkeleton.GetNum());
	for (int32 Bone = 0; Bone < RefSkeleton.GetNum(); ++Bone)
	{
		const FString BoneName = RefSkeleton.GetBoneName(Bone).ToString();
		PinnedBone[Bone] = PinnedBonePrefixes.ContainsByPredicate(
			[&BoneName](const FString& Prefix) { return BoneName.StartsWith(Prefix, ESearchCase::IgnoreCase); });
	}
	const FSkeletalMeshLODModel& Lod = Model->LODModels[LodIndex];
	TArray<float> PinnedShare;
	PinnedShare.SetNumZeroed(Lod.NumVertices);
	TArray<bool> Watched;
	Watched.SetNumZeroed(Lod.NumVertices);
	for (const FSkelMeshSection& Section : Lod.Sections)
	{
		for (int32 Index = 0; Index < Section.SoftVertices.Num(); ++Index)
		{
			const FSoftSkinVertex& Vertex = Section.SoftVertices[Index];
			float Total = 0.f;
			float Pinned = 0.f;
			for (int32 Influence = 0; Influence < MAX_TOTAL_INFLUENCES; ++Influence)
			{
				const float Weight = Vertex.InfluenceWeights[Influence];
				const int32 Bone = Section.BoneMap.IsValidIndex(Vertex.InfluenceBones[Influence]) ? Section.BoneMap[Vertex.InfluenceBones[Influence]] : INDEX_NONE;
				Total += Weight;
				if (Weight > 0.f && PinnedBone.IsValidIndex(Bone) && PinnedBone[Bone])
				{
					Pinned += Weight;
				}
			}
			const int32 Global = static_cast<int32>(Section.BaseVertexIndex) + Index;
			if (Watched.IsValidIndex(Global))
			{
				const FVector Position(Vertex.Position);
				Watched[Global] = WatchedPositions.ContainsByPredicate(
					[&Position](const FVector& Seam) { return FVector::DistSquared(Seam, Position) < 1.e-6; });
			}
			if (PinnedShare.IsValidIndex(Global) && Total > 0.f)
			{
				PinnedShare[Global] = Pinned / Total;
			}
		}
	}

	TArray<float> Moves;
	Moves.SetNumZeroed(Lod.NumVertices);
	for (const FMorphTargetDelta& Delta : Morph->GetMorphTargetDeltas(LodIndex))
	{
		if (Moves.IsValidIndex(static_cast<int32>(Delta.SourceIdx)))
		{
			Moves[Delta.SourceIdx] = Delta.PositionDelta.Size();
		}
	}
	Measure.Vertices = Lod.NumVertices;
	for (int32 Vertex = 0; Vertex < Moves.Num(); ++Vertex)
	{
		const float Move = Moves[Vertex];
		Measure.MaxDelta = FMath::Max(Measure.MaxDelta, Move);
		Measure.MovedVertices += Move > 1.e-4f ? 1 : 0;
		if (Watched[Vertex])
		{
			++Measure.WatchedVertices;
			Measure.WatchedMaxDelta = FMath::Max(Measure.WatchedMaxDelta, Move);
		}
		if (PinnedShare[Vertex] >= MinPinnedWeight)
		{
			++Measure.PinnedVertices;
			Measure.PinnedMaxDelta = FMath::Max(Measure.PinnedMaxDelta, Move);
		}
		else if (PinnedShare[Vertex] >= 0.5f)
		{
			++Measure.BandVertices;
			Measure.BandMaxDelta = FMath::Max(Measure.BandMaxDelta, Move);
		}
	}
	return true;
}
