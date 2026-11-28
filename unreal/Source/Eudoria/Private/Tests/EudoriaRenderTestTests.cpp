// Automation tests of the render test (sub-step 1.7): animation choice, keys, settings, character.
// Category: Eudoria.RenderTest. Run by tools/dev/test-unreal.ps1.

#include "Camera/CameraComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TargetPoint.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "RenderTest/EudoriaRenderTestFlow.h"
#include "RenderTest/EudoriaRenderTestGameMode.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EnhancedActionKeyMapping.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Misc/AutomationTest.h"
#include "RenderTest/EudoriaBenchmarkStats.h"
#include "RenderTest/EudoriaLocomotion.h"
#include "RenderTest/EudoriaRenderTestInput.h"
#include "RenderTest/EudoriaRenderTestSettings.h"
#include "RenderTest/EudoriaThirdPersonCharacter.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace EudoriaRenderTestTests
{
	constexpr EAutomationTestFlags TestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	using namespace EudoriaLocomotion;

	FInput Ground(const FVector& Velocity, float Yaw = 0.0f)
	{
		return FInput{Velocity, Yaw, false};
	}

	FInput Air(float VerticalSpeed)
	{
		return FInput{FVector(0.0f, 0.0f, VerticalSpeed), 0.0f, true};
	}

	/** Value given by a mapping for a pressed 1D key, through its modifiers (as Enhanced Input does). */
	FVector2D KeyValue(const FEnhancedActionKeyMapping& Mapping)
	{
		FInputActionValue Value(EInputActionValueType::Axis2D, FVector(1.0f, 0.0f, 0.0f));
		for (const UInputModifier* Modifier : Mapping.Modifiers)
		{
			Value = Modifier->ModifyRaw(nullptr, Value, 0.016f);
		}
		return Value.Get<FVector2D>();
	}

	const FEnhancedActionKeyMapping* FindMapping(const UInputMappingContext& Context, const FKey& Key)
	{
		return Context.GetMappings().FindByPredicate([&Key](const FEnhancedActionKeyMapping& Mapping) { return Mapping.Key == Key; });
	}
}

using namespace EudoriaRenderTestTests;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEudoriaLocomotionStatesTest, "Eudoria.RenderTest.Locomotion.States", TestFlags)
bool FEudoriaLocomotionStatesTest::RunTest(const FString&)
{
	const FTimings Timings; // jump 0.87 s, land 0.87 s, interrupt above 50 cm/s

	FStatus Status;
	Status = Advance(Status, Ground(FVector(300.0f, 0.0f, 0.0f)), 0.1f, Timings);
	TestTrue(TEXT("walking stays on the ground"), Status.State == EState::Grounded);
	TestEqual(TEXT("time in state grows"), Status.SecondsInState, 0.1f);

	Status = Advance(Status, Air(500.0f), 0.1f, Timings);
	TestTrue(TEXT("leaving the ground upwards = jump"), Status.State == EState::Jumping);
	TestEqual(TEXT("time restarts on a new state"), Status.SecondsInState, 0.0f);

	Status = Advance(Status, Air(100.0f), 0.5f, Timings);
	TestTrue(TEXT("still jumping before the jump animation ends"), Status.State == EState::Jumping);
	Status = Advance(Status, Air(-200.0f), 0.5f, Timings);
	TestTrue(TEXT("falling once the jump animation is over"), Status.State == EState::Falling);

	Status = Advance(Status, Ground(FVector::ZeroVector), 0.016f, Timings);
	TestTrue(TEXT("touching the ground = landing"), Status.State == EState::Landing);
	Status = Advance(Status, Ground(FVector::ZeroVector), 0.5f, Timings);
	TestTrue(TEXT("landing plays while standing still"), Status.State == EState::Landing);
	Status = Advance(Status, Ground(FVector::ZeroVector), 0.5f, Timings);
	TestTrue(TEXT("back to the ground locomotion after the landing"), Status.State == EState::Grounded);

	// Walking off a ledge: no jump animation.
	FStatus Ledge = Advance(FStatus(), Air(-50.0f), 0.016f, Timings);
	TestTrue(TEXT("leaving the ground downwards = falling"), Ledge.State == EState::Falling);

	// Moving again cuts the landing short.
	FStatus Landing{EState::Landing, 0.1f};
	Landing = Advance(Landing, Ground(FVector(300.0f, 0.0f, 0.0f)), 0.016f, Timings);
	TestTrue(TEXT("moving ends the landing at once"), Landing.State == EState::Grounded);

	// A negative delta (should not happen) never makes time go back.
	const FStatus Same = Advance(FStatus{EState::Grounded, 1.0f}, Ground(FVector::ZeroVector), -1.0f, Timings);
	TestEqual(TEXT("negative delta ignored"), Same.SecondsInState, 1.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEudoriaLocomotionBlendSpaceTest, "Eudoria.RenderTest.Locomotion.BlendSpacePosition", TestFlags)
bool FEudoriaLocomotionBlendSpaceTest::RunTest(const FString&)
{
	constexpr float Tolerance = 0.01f;
	TestTrue(TEXT("standing still = idle"), BlendSpacePosition(Ground(FVector::ZeroVector)).Equals(FVector2D::ZeroVector, Tolerance));
	TestTrue(TEXT("forward walk"), BlendSpacePosition(Ground(FVector(300.0f, 0.0f, 0.0f))).Equals(FVector2D(0.0f, 300.0f), Tolerance));
	TestTrue(TEXT("to its right = +90"), BlendSpacePosition(Ground(FVector(0.0f, 300.0f, 0.0f))).Equals(FVector2D(90.0f, 300.0f), Tolerance));
	TestTrue(TEXT("to its left = -90"), BlendSpacePosition(Ground(FVector(0.0f, -300.0f, 0.0f))).Equals(FVector2D(-90.0f, 300.0f), Tolerance));
	TestEqual(TEXT("backward = 180 (either sign)"), static_cast<float>(FMath::Abs(BlendSpacePosition(Ground(FVector(-300.0f, 0.0f, 0.0f))).X)), 180.0f, Tolerance);
	TestTrue(TEXT("relative to where it faces (yaw 90, moving +Y = forward)"),
		BlendSpacePosition(Ground(FVector(0.0f, 300.0f, 0.0f), 90.0f)).Equals(FVector2D(0.0f, 300.0f), Tolerance));
	TestEqual(TEXT("speed capped at the jog samples (600)"), static_cast<float>(BlendSpacePosition(Ground(FVector(900.0f, 0.0f, 0.0f))).Y), 600.0f, Tolerance);
	TestEqual(TEXT("vertical speed ignored"), static_cast<float>(BlendSpacePosition(Ground(FVector(300.0f, 0.0f, -400.0f))).Y), 300.0f, Tolerance);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEudoriaRenderTestKeysTest, "Eudoria.RenderTest.Input.Keys", TestFlags)
bool FEudoriaRenderTestKeysTest::RunTest(const FString&)
{
	const UEudoriaRenderTestInput* Input = UEudoriaRenderTestInput::Create(GetTransientPackage());
	if (!TestNotNull(TEXT("input created"), Input) || !TestNotNull(TEXT("mapping context"), Input->Context.Get()))
	{
		return false;
	}
	TestEqual(TEXT("one mapping per binding"), Input->Context->GetMappings().Num(), EudoriaRenderTestInput::DefaultBindings().Num());

	// ZQSD (French keyboard) and arrows: each key moves the right way.
	const TArray<TPair<FKey, FVector2D>> Expected = {
		{EKeys::Z, FVector2D(0.0f, 1.0f)}, {EKeys::S, FVector2D(0.0f, -1.0f)},
		{EKeys::Q, FVector2D(-1.0f, 0.0f)}, {EKeys::D, FVector2D(1.0f, 0.0f)},
		{EKeys::Up, FVector2D(0.0f, 1.0f)}, {EKeys::Down, FVector2D(0.0f, -1.0f)},
		{EKeys::Left, FVector2D(-1.0f, 0.0f)}, {EKeys::Right, FVector2D(1.0f, 0.0f)},
	};
	for (const TPair<FKey, FVector2D>& Pair : Expected)
	{
		const FEnhancedActionKeyMapping* Mapping = FindMapping(*Input->Context, Pair.Key);
		if (!TestNotNull(*FString::Printf(TEXT("%s is mapped"), *Pair.Key.ToString()), Mapping))
		{
			continue;
		}
		TestTrue(*FString::Printf(TEXT("%s moves"), *Pair.Key.ToString()), Mapping->Action == Input->Move);
		TestTrue(*FString::Printf(TEXT("%s direction"), *Pair.Key.ToString()), KeyValue(*Mapping).Equals(Pair.Value, 0.001f));
	}

	const TArray<TPair<FKey, const UInputAction*>> Others = {
		{EKeys::Gamepad_Left2D, Input->Move}, {EKeys::Mouse2D, Input->Look}, {EKeys::Gamepad_Right2D, Input->Look},
		{EKeys::SpaceBar, Input->Jump}, {EKeys::Gamepad_FaceButton_Bottom, Input->Jump},
		{EKeys::LeftShift, Input->Run}, {EKeys::Gamepad_LeftThumbstick, Input->Run},
		{EKeys::Escape, Input->Pause}, {EKeys::Gamepad_Special_Right, Input->Pause},
		{EKeys::F8, Input->Benchmark},
	};
	for (const TPair<FKey, const UInputAction*>& Pair : Others)
	{
		const FEnhancedActionKeyMapping* Mapping = FindMapping(*Input->Context, Pair.Key);
		TestTrue(*FString::Printf(TEXT("%s bound to the right action"), *Pair.Key.ToString()), Mapping && Mapping->Action == Pair.Value);
	}

	TestTrue(TEXT("move and look are 2D"), Input->Move->ValueType == EInputActionValueType::Axis2D && Input->Look->ValueType == EInputActionValueType::Axis2D);
	TestTrue(TEXT("jump, run and pause are buttons"), Input->Jump->ValueType == EInputActionValueType::Boolean
		&& Input->Run->ValueType == EInputActionValueType::Boolean && Input->Pause->ValueType == EInputActionValueType::Boolean);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEudoriaRenderTestSettingsTest, "Eudoria.RenderTest.Settings.Configured", TestFlags)
bool FEudoriaRenderTestSettingsTest::RunTest(const FString&)
{
	const UEudoriaRenderTestSettings* Settings = GetDefault<UEudoriaRenderTestSettings>();
	const TArray<FString> Empty = Settings->FindEmptySettings();
	TestTrue(FString::Printf(TEXT("every setting filled in DefaultGame.ini (empty: %s)"), *FString::Join(Empty, TEXT(", "))), Empty.IsEmpty());
	TestTrue(TEXT("the map is project content"), Settings->Map.ToSoftObjectPath().GetLongPackageName().StartsWith(TEXT("/Game/")));

	// The content is out of git: absent on a fresh clone. Say so instead of passing silently.
	const TArray<FString> Missing = Settings->FindMissingContent();
	if (!Missing.IsEmpty())
	{
		AddWarning(FString::Printf(TEXT("Render test content not set up (%s): run tools/dev/setup-render-test.ps1."), *FString::Join(Missing, TEXT(", "))));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEudoriaRenderTestCharacterTest, "Eudoria.RenderTest.Character.Setup", TestFlags)
bool FEudoriaRenderTestCharacterTest::RunTest(const FString&)
{
	// A throwaway game world, never saved.
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
	Context.SetCurrentWorld(World);

	AEudoriaThirdPersonCharacter* Character = World->SpawnActor<AEudoriaThirdPersonCharacter>();
	if (TestNotNull(TEXT("character spawned"), Character))
	{
		TestTrue(TEXT("camera on the spring arm"), Character->GetFollowCamera()->GetAttachParent() == Character->GetCameraBoom());
		TestTrue(TEXT("the spring arm follows the mouse"), Character->GetCameraBoom()->bUsePawnControlRotation);
		TestFalse(TEXT("the body does not turn with the camera"), Character->bUseControllerRotationYaw);
		TestTrue(TEXT("turns towards where it walks"), Character->GetCharacterMovement()->bOrientRotationToMovement);
		TestEqual(TEXT("walks at the walk samples speed"), Character->GetCharacterMovement()->MaxWalkSpeed, AEudoriaThirdPersonCharacter::WalkSpeed);
		Character->SetRunning(true);
		TestEqual(TEXT("runs at the jog samples speed"), Character->GetCharacterMovement()->MaxWalkSpeed, AEudoriaThirdPersonCharacter::RunSpeed);
		Character->SetRunning(false);
		TestEqual(TEXT("back to walking"), Character->GetCharacterMovement()->MaxWalkSpeed, AEudoriaThirdPersonCharacter::WalkSpeed);
		TestTrue(TEXT("animation driven by C++ (single node, no Animation Blueprint)"),
			Character->GetMesh()->GetAnimationMode() == EAnimationMode::AnimationSingleNode);

		if (GetDefault<UEudoriaRenderTestSettings>()->FindMissingCharacterContent().IsEmpty())
		{
			TestTrue(TEXT("mesh and animations loaded"), Character->ApplyContent());
			TestNotNull(TEXT("mannequin mesh assigned"), Character->GetMesh()->GetSkeletalMeshAsset());
			TestTrue(TEXT("starts on the ground locomotion"), Character->GetLocomotionState() == EudoriaLocomotion::EState::Grounded);
		}
		else
		{
			AddWarning(TEXT("Render test content not set up: mesh and animations not checked (run tools/dev/setup-render-test.ps1)."));
		}
	}

	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEudoriaRenderTestFlowTest, "Eudoria.RenderTest.Flow.InAndOut", TestFlags)
bool FEudoriaRenderTestFlowTest::RunTest(const FString&)
{
	using namespace EudoriaRenderTestFlow;
	TestTrue(TEXT("session open -> back on Bienvenue"), ScreenOnArrival(true) == EFrontEndScreen::Welcome);
	TestTrue(TEXT("no session -> login"), ScreenOnArrival(false) == EFrontEndScreen::Login);

	const FEnterButton Ready = EnterButtonState({});
	TestTrue(TEXT("content set up -> button usable"), Ready.bEnabled);
	TestTrue(TEXT("no reason shown"), Ready.Reason.IsEmpty());

	const FEnterButton Missing = EnterButtonState({TEXT("Map")});
	TestFalse(TEXT("content missing -> button disabled"), Missing.bEnabled);
	TestTrue(TEXT("the reason says what to run"), Missing.Reason.ToString().Contains(TEXT("setup-render-test.ps1")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEudoriaRenderTestMapTest, "Eudoria.RenderTest.Map.Contents", TestFlags)
bool FEudoriaRenderTestMapTest::RunTest(const FString&)
{
	const UEudoriaRenderTestSettings* Settings = GetDefault<UEudoriaRenderTestSettings>();
	if (!Settings->FindMissingContent().IsEmpty())
	{
		AddWarning(TEXT("Render test map not built: not checked (run tools/dev/setup-render-test.ps1 -BuildMap)."));
		return true;
	}
	const UWorld* World = Settings->Map.LoadSynchronous();
	if (!TestNotNull(TEXT("map loads"), World) || !TestNotNull(TEXT("persistent level"), World->PersistentLevel.Get()))
	{
		return false;
	}

	const AWorldSettings* WorldSettings = World->GetWorldSettings();
	TestTrue(TEXT("the map uses the render test game mode"),
		WorldSettings && WorldSettings->DefaultGameMode == AEudoriaRenderTestGameMode::StaticClass());

	int32 PlayerStarts = 0;
	int32 Meshes = 0;
	int32 NaniteMeshes = 0;
	TSet<FName> BenchmarkTags;
	for (const AActor* Actor : World->PersistentLevel->Actors)
	{
		if (!Actor)
		{
			continue;
		}
		if (Actor->IsA<APlayerStart>())
		{
			++PlayerStarts;
		}
		if (Actor->IsA<ATargetPoint>())
		{
			for (const FName& Tag : Actor->Tags)
			{
				if (Tag.ToString().StartsWith(TEXT("Eudoria.Benchmark.")))
				{
					BenchmarkTags.Add(Tag);
				}
			}
		}
		if (const AStaticMeshActor* MeshActor = Cast<AStaticMeshActor>(Actor))
		{
			const UStaticMesh* Mesh = MeshActor->GetStaticMeshComponent()->GetStaticMesh();
			if (Mesh && Mesh->GetPathName().StartsWith(TEXT("/Game/Fab/")))
			{
				++Meshes;
				NaniteMeshes += Mesh->HasValidNaniteData() ? 1 : 0; // built Nanite data (the settings accessors are editor-only)
			}
		}
	}
	TestEqual(TEXT("one player start"), PlayerStarts, 1);
	TestEqual(TEXT("five benchmark viewpoints"), BenchmarkTags.Num(), 5);
	for (int32 Index = 1; Index <= 5; ++Index)
	{
		TestTrue(*FString::Printf(TEXT("viewpoint %d"), Index), BenchmarkTags.Contains(FName(*FString::Printf(TEXT("Eudoria.Benchmark.%d"), Index))));
	}
	TestTrue(TEXT("hundreds of Fab props"), Meshes > 300);
	TestEqual(TEXT("every Fab prop is Nanite"), NaniteMeshes, Meshes);
	AddInfo(FString::Printf(TEXT("%d Fab props, %d Nanite."), Meshes, NaniteMeshes));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEudoriaBenchmarkStatsTest, "Eudoria.RenderTest.Benchmark.Statistics", TestFlags)
bool FEudoriaBenchmarkStatsTest::RunTest(const FString&)
{
	using namespace EudoriaBenchmark;
	constexpr float Tolerance = 0.01f;

	TestEqual(TEXT("percentile of nothing"), Percentile({}, 50.0f), 0.0f);
	TestEqual(TEXT("median (nearest rank)"), Percentile({4.0f, 1.0f, 3.0f, 2.0f}, 50.0f), 2.0f);
	TestEqual(TEXT("99th of 1..100"), Percentile([] { TArray<float> V; for (int32 I = 1; I <= 100; ++I) { V.Add(static_cast<float>(I)); } return V; }(), 99.0f), 99.0f);

	// 198 frames at 10 ms, then 2 hitches of 50 and 150 ms: 2000 ms in all, 200 frames.
	TArray<EudoriaBenchmark::FFrame> Frames;
	for (int32 Index = 0; Index < 198; ++Index)
	{
		Frames.Add(EudoriaBenchmark::FFrame{10.0f, 4.0f, 8.0f});
	}
	Frames.Add(EudoriaBenchmark::FFrame{50.0f, 4.0f, 30.0f});
	Frames.Add(EudoriaBenchmark::FFrame{150.0f, 4.0f, 9.0f});
	const FSummary S = Summarize(Frames);
	TestEqual(TEXT("frames"), S.Frames, 200);
	TestEqual(TEXT("seconds"), static_cast<float>(S.Seconds), 2.18f, Tolerance);
	TestEqual(TEXT("mean fps = frames / time"), S.FpsMean, 200.0f / 2.18f, Tolerance);
	TestEqual(TEXT("median fps"), S.FpsMedian, 100.0f, Tolerance);
	TestEqual(TEXT("1% low = mean of the 2 slowest (100 ms) -> 10 fps"), S.Low1PercentFps, 10.0f, Tolerance);
	// Nearest rank: the 198th of 200 sorted frames is still a 10 ms frame (only 2 hitches = 1 %).
	TestEqual(TEXT("p99 frame time with 1 % of hitches"), S.P99FrameMs, 10.0f, Tolerance);
	TArray<EudoriaBenchmark::FFrame> ThreeHitches = Frames;
	ThreeHitches[0].FrameMs = 50.0f; // now 3 slow frames: 50, 50, 150
	TestEqual(TEXT("p99 frame time with 1.5 % of hitches"), Summarize(ThreeHitches).P99FrameMs, 50.0f, Tolerance);
	TestEqual(TEXT("max frame"), S.MaxFrameMs, 150.0f, Tolerance);
	TestEqual(TEXT("frames over 33 ms"), S.Over33Ms, 2);
	TestEqual(TEXT("frames over 100 ms"), S.Over100Ms, 1);
	TestEqual(TEXT("GPU median"), S.GpuMsMedian, 8.0f, Tolerance);
	TestEqual(TEXT("game median"), S.GameMsMedian, 4.0f, Tolerance);

	const FSummary Empty = Summarize({});
	TestEqual(TEXT("no frame -> zeros"), Empty.FpsMean, 0.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEudoriaBenchmarkPlanTest, "Eudoria.RenderTest.Benchmark.Plan", TestFlags)
bool FEudoriaBenchmarkPlanTest::RunTest(const FString&)
{
	using namespace EudoriaBenchmark;

	TArray<FLevelRuns> Levels;
	TestTrue(TEXT("default levels parse"), ParseLevels(DefaultLevels(), Levels));
	TestEqual(TEXT("4 levels by default"), Levels.Num(), 4);
	TestTrue(TEXT("High first, twice"), Levels.Num() == 4 && Levels[0].Level == 2 && Levels[0].Runs == 2);
	TestTrue(TEXT("Cinematic last, once"), Levels.Num() == 4 && Levels[3].Level == 4 && Levels[3].Runs == 1);

	TArray<FLevelRuns> Untouched = Levels;
	for (const TCHAR* Bad : {TEXT(""), TEXT("5x1"), TEXT("2x0"), TEXT("2x11"), TEXT("2"), TEXT("ax2"), TEXT("2x2,9x1"), TEXT("-1x2"), TEXT("2.5x1")})
	{
		TestFalse(*FString::Printf(TEXT("'%s' refused"), Bad), ParseLevels(Bad, Untouched));
	}
	TestEqual(TEXT("a refused text leaves the list as it was"), Untouched.Num(), Levels.Num());

	EudoriaBenchmark::FTimings Timings; // 5 views, settle 5 s, measure 15 s, warm-up 4 s per view
	const TArray<FStep> Steps = BuildPlan(Levels, Timings);
	// Warm-up 5 + 7 runs x (5 views + 1 traverse) = 47 steps.
	TestEqual(TEXT("steps"), Steps.Num(), 5 + 7 * 6);
	TestTrue(TEXT("starts with the warm-up at the first level"), Steps.Num() > 0 && Steps[0].Kind == EStepKind::Warmup && Steps[0].Level == 2);
	TestTrue(TEXT("then view 1 of High, run 1"), Steps.Num() > 5 && Steps[5].Kind == EStepKind::View && Steps[5].View == 1 && Steps[5].Run == 1);
	TestTrue(TEXT("each run ends with a traverse"), Steps.Num() > 10 && Steps[10].Kind == EStepKind::Traverse);
	TestTrue(TEXT("ends with Cinematic"), Steps.Num() > 0 && Steps.Last().Level == 4 && Steps.Last().Kind == EStepKind::Traverse);
	// 5 x 4 + 7 x (5 x 20 + 35) = 965 s: about 16 minutes away from the PC.
	TestEqual(TEXT("total duration"), PlanSeconds(Steps), 965.0f, 0.01f);
	TestEqual(TEXT("no level, no plan"), BuildPlan({}, Timings).Num(), 0);

	// The whole list is read from the command line, commas included (bug of campaign 1: only "2x2" was read).
	TestEqual(TEXT("levels with commas from the command line"),
		LevelsFromCommandLine(TEXT("/Game/RenderTest/L_RenderTest -fullscreen -EudoriaBenchmark -EudoriaBenchmarkLevels=3x2,1x2,4x1 -EudoriaBenchmarkTag=t")),
		FString(TEXT("3x2,1x2,4x1")));
	TestEqual(TEXT("no option -> default levels"), LevelsFromCommandLine(TEXT("-EudoriaBenchmark")), DefaultLevels());
	TestEqual(TEXT("segment name (CSV markers)"), SegmentName(Steps[5]), FString(TEXT("view-L2-R1-V1")));
	TestEqual(TEXT("traverse name"), SegmentName(Steps[10]), FString(TEXT("traverse-L2-R1-V0")));
	return true;
}

#endif
