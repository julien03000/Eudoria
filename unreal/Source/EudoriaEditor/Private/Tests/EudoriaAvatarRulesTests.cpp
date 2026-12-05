// Rules on the avatar content (plan 2.3, step 7), run with the other tests by tools/dev/test-unreal.ps1.
// Category: Eudoria.Editor.

#include "EudoriaAvatarRules.h"
#include "EudoriaBlueprintRules.h"
#include "GroomAsset.h"
#include "GroomAssetPhysics.h"
#include "Misc/AutomationTest.h"
#include "UObject/Package.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace EudoriaAvatarRulesTests
{
	constexpr EAutomationTestFlags EditorTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
}

// Every groom of the project uses "Angular Springs" (ADR-0009, C7). Needs the Epic content (tools/dev/setup-avatars.ps1).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEudoriaGroomSolversTest, "Eudoria.Editor.GroomSolvers", EudoriaAvatarRulesTests::EditorTestFlags)

bool FEudoriaGroomSolversTest::RunTest(const FString& Parameters)
{
	int32 GroomCount = 0;
	for (const FString& Problem : EudoriaAvatarRules::ScanProjectGrooms(GroomCount))
	{
		AddError(Problem);
	}
	if (GroomCount == 0)
	{
		AddWarning(TEXT("No groom in the project: Epic avatar content absent? (run tools/dev/setup-avatars.ps1)"));
	}
	else
	{
		AddInfo(FString::Printf(TEXT("%d groom(s) checked"), GroomCount));
	}
	return true;
}

// Test of the test: a groom built in memory (never saved), with a forbidden solver in some groups, must be refused;
// and the workshop folders are recognised exactly (a look-alike name is NOT skipped).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEudoriaGroomSolversDetectsFaultTest, "Eudoria.Editor.GroomSolversDetectsFault", EudoriaAvatarRulesTests::EditorTestFlags)

bool FEudoriaGroomSolversDetectsFaultTest::RunTest(const FString& Parameters)
{
	UGroomAsset* Groom = NewObject<UGroomAsset>(GetTransientPackage(), NAME_None, RF_Transient);
	TArray<FHairGroupsPhysics>& Groups = Groom->GetHairGroupsPhysics();
	Groups.SetNum(3);
	for (FHairGroupsPhysics& Group : Groups)
	{
		Group.SolverSettings.NiagaraSolver = EGroomNiagaraSolvers::AngularSprings;
	}
	TestEqual(TEXT("all groups in AngularSprings: accepted"), EudoriaAvatarRules::FindGroomSolverViolations(*Groom).Num(), 0);

	Groups[1].SolverSettings.NiagaraSolver = EGroomNiagaraSolvers::CosseratRods; // Epic's afro, which explodes in 5.8
	Groups[2].SolverSettings.NiagaraSolver = EGroomNiagaraSolvers::CustomSolver;
	const TArray<FString> Violations = EudoriaAvatarRules::FindGroomSolverViolations(*Groom);
	if (TestEqual(TEXT("two forbidden solvers: two violations"), Violations.Num(), 2))
	{
		TestTrue(TEXT("group 1 named, with its solver"), Violations[0].Contains(TEXT("group 1")) && Violations[0].Contains(TEXT("CosseratRods")));
		TestTrue(TEXT("group 2 named, with its solver"), Violations[1].Contains(TEXT("group 2")) && Violations[1].Contains(TEXT("CustomSolver")));
	}
	Groom->MarkAsGarbage();

	TestTrue(TEXT("a face made in the workshop is skipped"), EudoriaBlueprintRules::IsWorkshopContent(TEXT("/Game/AvatarFaces/Built/Common/Face/ABP_Face")));
	TestFalse(TEXT("a look-alike folder is not skipped"), EudoriaBlueprintRules::IsWorkshopContent(TEXT("/Game/AvatarFacesExtra/Groom")));
	TestFalse(TEXT("the folder itself is not a package inside it"), EudoriaBlueprintRules::IsWorkshopContent(TEXT("/Game/AvatarFaces")));
	TestFalse(TEXT("Epic's avatar content is checked"), EudoriaBlueprintRules::IsWorkshopContent(TEXT("/Game/MetaHumans/Common/Face/ABP_Face_PostProcess")));
	return true;
}

#endif
