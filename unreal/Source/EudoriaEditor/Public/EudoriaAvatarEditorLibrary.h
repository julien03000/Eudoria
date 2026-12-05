#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"

#include "EudoriaAvatarEditorLibrary.generated.h"

class USkeletalMesh;
class USkeleton;

/** What a morph target of a skeletal mesh moves, measured on the saved asset (MeasureMorphTarget). Lengths in cm. */
USTRUCT(BlueprintType)
struct FEudoriaMorphMeasure
{
	GENERATED_BODY()

	/** Vertices of the LOD. */
	UPROPERTY(BlueprintReadOnly, Category = "Eudoria|Avatar")
	int32 Vertices = 0;

	/** Vertices the morph moves (by more than 0.001 mm). */
	UPROPERTY(BlueprintReadOnly, Category = "Eudoria|Avatar")
	int32 MovedVertices = 0;

	/** Largest move over all vertices. */
	UPROPERTY(BlueprintReadOnly, Category = "Eudoria|Avatar")
	float MaxDelta = 0.f;

	/** Vertices skinned (weight >= the threshold) to the pinned bones (neck, spine...), which must not move. */
	UPROPERTY(BlueprintReadOnly, Category = "Eudoria|Avatar")
	int32 PinnedVertices = 0;

	/** Largest move of a pinned vertex. */
	UPROPERTY(BlueprintReadOnly, Category = "Eudoria|Avatar")
	float PinnedMaxDelta = 0.f;

	/** Vertices partly skinned to the pinned bones (weight between 0.5 and the threshold): the seam's transition band. */
	UPROPERTY(BlueprintReadOnly, Category = "Eudoria|Avatar")
	int32 BandVertices = 0;

	/** Largest move of a vertex of the transition band. */
	UPROPERTY(BlueprintReadOnly, Category = "Eudoria|Avatar")
	float BandMaxDelta = 0.f;

	/** Vertices at one of the watched positions (the seam with the body), render copies included. */
	UPROPERTY(BlueprintReadOnly, Category = "Eudoria|Avatar")
	int32 WatchedVertices = 0;

	/** Largest move of a watched vertex. */
	UPROPERTY(BlueprintReadOnly, Category = "Eudoria|Avatar")
	float WatchedMaxDelta = 0.f;
};

/**
 * Editor-only helpers for the avatar content scripts (unreal/Scripts/retouch_avatar_content.py, plan 2.3), for the
 * settings that Python cannot reach. Called from Python as unreal.EudoriaAvatarEditorLibrary.<function>.
 */
UCLASS()
class EUDORIAEDITOR_API UEudoriaAvatarEditorLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** The skeletal mesh the editor shows with this skeleton, as saved (none if unset); never searches for one. */
	UFUNCTION(BlueprintCallable, Category = "Eudoria|Avatar")
	static USkeletalMesh* GetSkeletonPreviewMesh(USkeleton* Skeleton);

	/**
	 * Sets the preview mesh of the skeleton (marks it dirty). Pinning it keeps the saved skeleton identical from one
	 * run to the next: left unresolved, the engine picks "the first compatible mesh found", which varies.
	 */
	UFUNCTION(BlueprintCallable, Category = "Eudoria|Avatar")
	static bool SetSkeletonPreviewMesh(USkeleton* Skeleton, USkeletalMesh* Mesh);

	/**
	 * Turns on the real-time morph targets of a customizable object (Mutable): the object's flag, and "use all real-time
	 * morphs" on every skeletal mesh node whose mesh path contains MeshNameContains, if any (Epic's object has none: the
	 * head is a mesh parameter). Needed to blend faces in game (ADR-0009). Node classes are private to Mutable's editor
	 * module, hence reflection.
	 * Returns how many settings were changed (0 = already on), or -1 if the object's flag was not found (see Report).
	 */
	UFUNCTION(BlueprintCallable, Category = "Eudoria|Avatar")
	static int32 EnableRealTimeMorphs(UObject* CustomizableObject, const FString& MeshNameContains, FString& Report);

	/**
	 * Measures a morph target as saved in the asset (its deltas), against the skin weights of the LOD: a vertex is
	 * "pinned" when its weights on the bones whose name starts with one of PinnedBonePrefixes (case ignored) add up to
	 * at least MinPinnedWeight. A vertex is "watched" when its rest position is within 0.01 mm of one of WatchedPositions
	 * (the seam with the body, found by the caller). Used to prove that the identity morphs leave the neck alone (plan 2.3).
	 * Returns false (with Error) if the mesh, the LOD or the morph does not exist.
	 */
	UFUNCTION(BlueprintCallable, Category = "Eudoria|Avatar")
	static bool MeasureMorphTarget(USkeletalMesh* Mesh, FName MorphName, int32 LodIndex, const TArray<FString>& PinnedBonePrefixes,
		float MinPinnedWeight, const TArray<FVector>& WatchedPositions, FEudoriaMorphMeasure& Measure, FString& Error);
};
