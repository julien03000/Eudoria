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
};
