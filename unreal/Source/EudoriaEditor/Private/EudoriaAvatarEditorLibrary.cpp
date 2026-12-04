#include "EudoriaAvatarEditorLibrary.h"

#include "Animation/Skeleton.h"
#include "Engine/SkeletalMesh.h"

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
