#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"

#include "EudoriaAvatarEditorLibrary.generated.h"

class USkeletalMesh;
class USkeleton;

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
};
