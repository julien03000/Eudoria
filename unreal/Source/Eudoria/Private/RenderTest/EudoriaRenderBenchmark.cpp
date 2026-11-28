#include "RenderTest/EudoriaRenderBenchmark.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "Eudoria.h"
#include "EngineUtils.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMemory.h"
#include "Misc/App.h"
#include "Misc/EngineVersion.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PipelineStateCache.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "RHI.h"
#include "RenderTimer.h" // GGameThreadTime
#include "Scalability.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(EudoriaRenderBenchmark)

namespace
{
	const TCHAR* KindName(EudoriaBenchmark::EStepKind Kind)
	{
		switch (Kind)
		{
		case EudoriaBenchmark::EStepKind::Warmup:
			return TEXT("warmup");
		case EudoriaBenchmark::EStepKind::View:
			return TEXT("view");
		case EudoriaBenchmark::EStepKind::Traverse:
			return TEXT("traverse");
		}
		return TEXT("?");
	}

	uint64 ToMB(uint64 Bytes)
	{
		return Bytes / (1024ull * 1024ull);
	}

	// The packaged game compiles its graphics states (PSOs) in the background for about the first 40 s, which
	// doubled every CPU time in a trial run: the warm-up goes on until that is over (bounded both ways).
	constexpr float MinWarmupSeconds = 45.0f;
	constexpr float MaxWarmupSeconds = 180.0f;

	int32 PendingPipelines()
	{
		return static_cast<int32>(PipelineStateCache::NumActivePrecacheRequests()) + PipelineStateCache::GetNumActivePipelinePrecompileTasks();
	}
}

AEudoriaRenderBenchmark::AEudoriaRenderBenchmark()
{
	PrimaryActorTick.bCanEverTick = true;
	// After the camera manager: the frame we record is the one the camera produced.
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
}

bool AEudoriaRenderBenchmark::Begin(APlayerController* InPlayer, const TArray<EudoriaBenchmark::FLevelRuns>& Levels, const FString& InTag, bool bInQuitWhenDone)
{
	if (!InPlayer || IsRunning())
	{
		return false;
	}

	// Viewpoints Eudoria.Benchmark.1, .2, ... placed by build_render_test_map.py, in order.
	TMap<int32, FTransform> Found;
	for (TActorIterator<ATargetPoint> It(GetWorld()); It; ++It)
	{
		for (const FName& ActorTag : It->Tags)
		{
			FString Index;
			if (ActorTag.ToString().Split(TEXT("Eudoria.Benchmark."), nullptr, &Index) && Index.IsNumeric())
			{
				Found.Add(FCString::Atoi(*Index), It->GetActorTransform());
			}
		}
	}
	Viewpoints.Reset();
	for (int32 Index = 1; Found.Contains(Index); ++Index)
	{
		Viewpoints.Add(Found[Index]);
	}
	if (Viewpoints.IsEmpty())
	{
		UE_LOG(LogEudoria, Error, TEXT("Render benchmark: no viewpoint (Eudoria.Benchmark.N) in this map."));
		return false;
	}

	EudoriaBenchmark::FTimings Timings;
	Timings.ViewCount = Viewpoints.Num();
	Steps = EudoriaBenchmark::BuildPlan(Levels, Timings);
	Player = InPlayer;
	Tag = InTag;
	bQuitWhenDone = bInQuitWhenDone;
	StartedAt = FDateTime::Now();
	Results.Reset();
	ProfiledLevels.Reset();
	WarmupElapsed = 0.0f;
	PendingPipelinesAfterWarmup = 0;
	OriginalLevel = Scalability::GetQualityLevels().GetSingleQualityLevel();

	Camera = GetWorld()->SpawnActor<ACameraActor>(Viewpoints[0].GetLocation(), Viewpoints[0].Rotator());
	Camera->GetCameraComponent()->SetConstraintAspectRatio(false);
	PreviousViewTarget = Player->GetViewTarget();
	Player->SetViewTargetWithBlend(Camera, 0.0f);

	// Measure the engine, not the screen: no vertical sync, no frame cap. Through the user settings too: the
	// console variable alone was overridden for the first half minute of a trial run (60 fps, then 130).
	if (UGameUserSettings* UserSettings = GEngine->GetGameUserSettings())
	{
		UserSettings->SetVSyncEnabled(false);
		UserSettings->SetFrameRateLimit(0.0f);
		UserSettings->ApplyNonResolutionSettings();
	}
	GEngine->Exec(GetWorld(), TEXT("r.VSync 0"));
	GEngine->Exec(GetWorld(), TEXT("t.MaxFPS 0"));
	GEngine->Exec(GetWorld(), TEXT("csvprofile start"));

	UE_LOG(LogEudoria, Display, TEXT("Render benchmark started: %d steps, about %.0f s, %d viewpoints, tag '%s'."),
		Steps.Num(), EudoriaBenchmark::PlanSeconds(Steps), Viewpoints.Num(), *Tag);
	StartStep(0);
	return true;
}

void AEudoriaRenderBenchmark::StartStep(int32 Index)
{
	StepIndex = Index;
	StepElapsed = 0.0f;
	bMeasuring = false;
	Frames.Reset();
	MaxUsedPhysicalMB = 0;
	MinAvailablePhysicalMB = TNumericLimits<uint64>::Max();
	ApplyQualityLevel(Steps[Index].Level);
	PlaceCamera(0.0f);
}

void AEudoriaRenderBenchmark::ApplyQualityLevel(int32 Level)
{
	if (Level == AppliedLevel)
	{
		return;
	}
	Scalability::FQualityLevels Levels = Scalability::GetQualityLevels();
	Levels.SetFromSingleQualityLevel(Level);
	Scalability::SetQualityLevels(Levels, true);
	AppliedLevel = Level;
}

void AEudoriaRenderBenchmark::PlaceCamera(float StepSeconds)
{
	const EudoriaBenchmark::FStep& Step = Steps[StepIndex];
	if (Step.Kind != EudoriaBenchmark::EStepKind::Traverse)
	{
		const FTransform& Point = Viewpoints[FMath::Clamp(Step.View, 1, Viewpoints.Num()) - 1];
		Camera->SetActorLocationAndRotation(Point.GetLocation(), Point.Rotator());
		return;
	}

	// Traverse: still at the first viewpoint while settling, then along 1 -> 2 -> ... -> N at constant speed.
	const float MoveSeconds = FMath::Max(Step.MeasureSeconds, 0.001f);
	const float Alpha = FMath::Clamp((StepSeconds - Step.SettleSeconds) / MoveSeconds, 0.0f, 1.0f);
	TArray<float> Lengths;
	float Total = 0.0f;
	for (int32 Index = 1; Index < Viewpoints.Num(); ++Index)
	{
		Lengths.Add(FVector::Dist(Viewpoints[Index - 1].GetLocation(), Viewpoints[Index].GetLocation()));
		Total += Lengths.Last();
	}
	float Distance = Alpha * Total;
	for (int32 Index = 0; Index < Lengths.Num(); ++Index)
	{
		if (Distance <= Lengths[Index] || Index == Lengths.Num() - 1)
		{
			const float SegmentAlpha = Lengths[Index] > 0.0f ? FMath::Clamp(Distance / Lengths[Index], 0.0f, 1.0f) : 1.0f;
			const FTransform& From = Viewpoints[Index];
			const FTransform& To = Viewpoints[Index + 1];
			Camera->SetActorLocationAndRotation(
				FMath::Lerp(From.GetLocation(), To.GetLocation(), SegmentAlpha),
				FQuat::Slerp(From.GetRotation(), To.GetRotation(), SegmentAlpha).Rotator());
			return;
		}
		Distance -= Lengths[Index];
	}
}

void AEudoriaRenderBenchmark::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!IsRunning())
	{
		return;
	}

	const EudoriaBenchmark::FStep& Step = Steps[StepIndex];
	// Real frame time (not dilated, not clamped by the game).
	const float FrameSeconds = static_cast<float>(FApp::GetDeltaTime());
	StepElapsed += FrameSeconds;
	if (Step.Kind == EudoriaBenchmark::EStepKind::Warmup)
	{
		WarmupElapsed += FrameSeconds;
	}
	PlaceCamera(StepElapsed);

	if (StepElapsed > Step.SettleSeconds)
	{
		if (!bMeasuring)
		{
			// Marker in the CSV profile: the rows between "<segment>/begin" and "<segment>/end" belong to it.
			bMeasuring = true;
			CSV_EVENT_GLOBAL(TEXT("Eudoria/%s/begin"), *EudoriaBenchmark::SegmentName(Step));
		}
		EudoriaBenchmark::FFrame Frame;
		Frame.FrameMs = FrameSeconds * 1000.0f;
		Frame.GameMs = static_cast<float>(FPlatformTime::ToMilliseconds(GGameThreadTime));
		Frame.GpuMs = static_cast<float>(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles(0)));
		Frames.Add(Frame);

		const FPlatformMemoryStats Memory = FPlatformMemory::GetStats();
		MaxUsedPhysicalMB = FMath::Max(MaxUsedPhysicalMB, ToMB(Memory.UsedPhysical));
		MinAvailablePhysicalMB = FMath::Min(MinAvailablePhysicalMB, ToMB(Memory.AvailablePhysical));

		// One GPU breakdown (Lumen, Nanite, shadows...) per level, written to the log: what to lighten if needed.
		if (Step.Kind == EudoriaBenchmark::EStepKind::View && Step.View == 1 && !ProfiledLevels.Contains(Step.Level))
		{
			ProfiledLevels.Add(Step.Level);
			UE_LOG(LogEudoria, Display, TEXT("Render benchmark: GPU breakdown for quality level %d follows."), Step.Level);
			GEngine->Exec(GetWorld(), TEXT("ProfileGPU"));
		}
	}

	if (StepElapsed >= Step.SettleSeconds + Step.MeasureSeconds)
	{
		FinishStep();
	}
}

void AEudoriaRenderBenchmark::FinishStep()
{
	CSV_EVENT_GLOBAL(TEXT("Eudoria/%s/end"), *EudoriaBenchmark::SegmentName(Steps[StepIndex]));
	FSegmentResult Result;
	Result.Step = Steps[StepIndex];
	Result.Summary = EudoriaBenchmark::Summarize(Frames);
	Result.MaxUsedPhysicalMB = MaxUsedPhysicalMB;
	Result.MinAvailablePhysicalMB = MinAvailablePhysicalMB == TNumericLimits<uint64>::Max() ? 0 : MinAvailablePhysicalMB;
	Results.Add(Result);
	UE_LOG(LogEudoria, Display, TEXT("Render benchmark: %s level %d run %d view %d: %.1f fps (median %.1f, 1%% low %.1f), p99 %.1f ms, GPU %.1f ms."),
		KindName(Result.Step.Kind), Result.Step.Level, Result.Step.Run, Result.Step.View, Result.Summary.FpsMean,
		Result.Summary.FpsMedian, Result.Summary.Low1PercentFps, Result.Summary.P99FrameMs, Result.Summary.GpuMsMedian);

	// End of a warm-up round: another round while the graphics states are still compiling.
	const bool bLastWarmup = Result.Step.Kind == EudoriaBenchmark::EStepKind::Warmup
		&& (StepIndex + 1 >= Steps.Num() || Steps[StepIndex + 1].Kind != EudoriaBenchmark::EStepKind::Warmup);
	if (bLastWarmup)
	{
		const int32 Pending = PendingPipelines();
		if (WarmupElapsed < MinWarmupSeconds || (Pending > 0 && WarmupElapsed < MaxWarmupSeconds))
		{
			UE_LOG(LogEudoria, Display, TEXT("Render benchmark: warm-up goes on (%.0f s so far, %d graphics states compiling)."), WarmupElapsed, Pending);
			StartStep(0);
			return;
		}
		PendingPipelinesAfterWarmup = Pending;
		UE_LOG(LogEudoria, Display, TEXT("Render benchmark: warm-up done after %.0f s (%d graphics states still compiling)."), WarmupElapsed, Pending);
	}

	if (StepIndex + 1 < Steps.Num())
	{
		StartStep(StepIndex + 1);
	}
	else
	{
		Finish();
	}
}

void AEudoriaRenderBenchmark::Finish()
{
	GEngine->Exec(GetWorld(), TEXT("csvprofile stop"));
	const FString Path = WriteResults();
	UE_LOG(LogEudoria, Display, TEXT("Render benchmark finished: %s"), *Path);

	StepIndex = INDEX_NONE;
	if (OriginalLevel != INDEX_NONE)
	{
		ApplyQualityLevel(OriginalLevel);
	}
	if (Player && PreviousViewTarget)
	{
		Player->SetViewTargetWithBlend(PreviousViewTarget, 0.0f);
	}
	if (Camera)
	{
		Camera->Destroy();
		Camera = nullptr;
	}
	if (bQuitWhenDone)
	{
		FPlatformMisc::RequestExit(false, TEXT("Render benchmark finished"));
	}
}

FString AEudoriaRenderBenchmark::WriteResults() const
{
	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetStringField(TEXT("tag"), Tag);
	Root->SetStringField(TEXT("startedAt"), StartedAt.ToIso8601());
	Root->SetStringField(TEXT("engine"), FEngineVersion::Current().ToString());
	Root->SetStringField(TEXT("buildConfiguration"), LexToString(FApp::GetBuildConfiguration()));
	Root->SetStringField(TEXT("rhi"), GDynamicRHI ? GDynamicRHI->GetName() : TEXT("?"));
	Root->SetStringField(TEXT("adapter"), GRHIAdapterName);
	Root->SetStringField(TEXT("driver"), GRHIAdapterUserDriverVersion);
	Root->SetNumberField(TEXT("physicalMemoryGB"), FPlatformMemory::GetConstants().TotalPhysicalGB);
	Root->SetNumberField(TEXT("cpuCores"), FPlatformMisc::NumberOfCores());
	Root->SetStringField(TEXT("cpu"), FPlatformMisc::GetCPUBrand().TrimStartAndEnd());
	if (GEngine && GEngine->GameViewport)
	{
		FVector2D Size;
		GEngine->GameViewport->GetViewportSize(Size);
		Root->SetStringField(TEXT("resolution"), FString::Printf(TEXT("%dx%d"), FMath::RoundToInt(Size.X), FMath::RoundToInt(Size.Y)));
	}
	Root->SetStringField(TEXT("commandLine"), FCommandLine::Get());
	Root->SetNumberField(TEXT("warmupSeconds"), WarmupElapsed);
	Root->SetNumberField(TEXT("pendingPipelinesAfterWarmup"), PendingPipelinesAfterWarmup);

	TArray<TSharedPtr<FJsonValue>> Segments;
	for (const FSegmentResult& Result : Results)
	{
		TSharedRef<FJsonObject> Segment = MakeShared<FJsonObject>();
		const EudoriaBenchmark::FSummary& S = Result.Summary;
		Segment->SetStringField(TEXT("name"), EudoriaBenchmark::SegmentName(Result.Step));
		Segment->SetStringField(TEXT("kind"), KindName(Result.Step.Kind));
		Segment->SetNumberField(TEXT("level"), Result.Step.Level);
		Segment->SetNumberField(TEXT("run"), Result.Step.Run);
		Segment->SetNumberField(TEXT("view"), Result.Step.View);
		Segment->SetNumberField(TEXT("frames"), S.Frames);
		Segment->SetNumberField(TEXT("seconds"), S.Seconds);
		Segment->SetNumberField(TEXT("fpsMean"), S.FpsMean);
		Segment->SetNumberField(TEXT("fpsMedian"), S.FpsMedian);
		Segment->SetNumberField(TEXT("low1PercentFps"), S.Low1PercentFps);
		Segment->SetNumberField(TEXT("p99FrameMs"), S.P99FrameMs);
		Segment->SetNumberField(TEXT("maxFrameMs"), S.MaxFrameMs);
		Segment->SetNumberField(TEXT("over33Ms"), S.Over33Ms);
		Segment->SetNumberField(TEXT("over100Ms"), S.Over100Ms);
		Segment->SetNumberField(TEXT("gameMsMedian"), S.GameMsMedian);
		Segment->SetNumberField(TEXT("gpuMsMedian"), S.GpuMsMedian);
		Segment->SetNumberField(TEXT("maxUsedPhysicalMB"), static_cast<double>(Result.MaxUsedPhysicalMB));
		Segment->SetNumberField(TEXT("minAvailablePhysicalMB"), static_cast<double>(Result.MinAvailablePhysicalMB));
		Segments.Add(MakeShared<FJsonValueObject>(Segment));
	}
	Root->SetArrayField(TEXT("segments"), Segments);

	FString Text;
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Text);
	FJsonSerializer::Serialize(Root, Writer);
	const FString Path = FPaths::ProjectSavedDir() / TEXT("Benchmarks")
		/ FString::Printf(TEXT("benchmark-%s.json"), *StartedAt.ToString(TEXT("%Y%m%d-%H%M%S")));
	if (!FFileHelper::SaveStringToFile(Text, *Path))
	{
		UE_LOG(LogEudoria, Error, TEXT("Render benchmark: cannot write %s"), *Path);
	}
	return FPaths::ConvertRelativePathToFull(Path);
}

void AEudoriaRenderBenchmark::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsRunning())
	{
		UE_LOG(LogEudoria, Warning, TEXT("Render benchmark interrupted after %d of %d steps: nothing written."), StepIndex, Steps.Num());
		StepIndex = INDEX_NONE;
	}
	Super::EndPlay(EndPlayReason);
}
