#include "EudoriaAvatarRules.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "EudoriaBlueprintRules.h"
#include "GroomAsset.h"
#include "GroomAssetPhysics.h"

namespace EudoriaAvatarRules
{
	TArray<FString> FindGroomSolverViolations(const UGroomAsset& Groom)
	{
		TArray<FString> Violations;
		const TArray<FHairGroupsPhysics>& Groups = Groom.GetHairGroupsPhysics();
		for (int32 Index = 0; Index < Groups.Num(); ++Index)
		{
			const EGroomNiagaraSolvers Solver = Groups[Index].SolverSettings.NiagaraSolver;
			if (Solver != EGroomNiagaraSolvers::AngularSprings)
			{
				Violations.Add(FString::Printf(TEXT("group %d: solver %s, only AngularSprings is allowed (ADR-0009, C7)"),
					Index, *UEnum::GetValueAsString(Solver)));
			}
		}
		return Violations;
	}

	TArray<FString> ScanProjectGrooms(int32& OutGroomCount)
	{
		IAssetRegistry& Registry = FAssetRegistryModule::GetRegistry();
		Registry.SearchAllAssets(/*bSynchronousSearch*/ true);

		FARFilter Filter;
		Filter.ClassPaths.Add(UGroomAsset::StaticClass()->GetClassPathName());
		Filter.bRecursiveClasses = true;
		Filter.PackagePaths = EudoriaBlueprintRules::GetProjectContentRoots();
		Filter.bRecursivePaths = true;

		TArray<FAssetData> Assets;
		Registry.GetAssets(Filter, Assets);

		TArray<FString> Problems;
		OutGroomCount = 0;
		for (const FAssetData& Asset : Assets)
		{
			if (EudoriaBlueprintRules::IsWorkshopContent(Asset.PackageName.ToString()))
			{
				continue;
			}
			const UGroomAsset* Groom = Cast<UGroomAsset>(Asset.GetAsset());
			if (!Groom)
			{
				Problems.Add(FString::Printf(TEXT("%s -> cannot be loaded"), *Asset.GetObjectPathString()));
				continue;
			}
			++OutGroomCount;
			for (const FString& Line : FindGroomSolverViolations(*Groom))
			{
				Problems.Add(FString::Printf(TEXT("%s -> %s"), *Asset.GetObjectPathString(), *Line));
			}
		}
		return Problems;
	}
}
