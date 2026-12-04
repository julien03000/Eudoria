#include "EudoriaAvatarEditorLibrary.h"

#include "Animation/Skeleton.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/Paths.h"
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
