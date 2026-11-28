#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RenderTest/EudoriaBenchmarkStats.h"

#include "EudoriaRenderBenchmark.generated.h"

class ACameraActor;

/**
 * Runs the render benchmark of the test scene (plan 1.7, § 7.2): for each quality level, a camera goes to each
 * viewpoint (TargetPoint tagged Eudoria.Benchmark.N), settles, records every frame, then moves through all the
 * viewpoints. Results: Saved/Benchmarks/benchmark-<date>.json. Started with F8 in the scene, or by launching the
 * game on the test map with -EudoriaBenchmark (then the game quits at the end).
 *
 * Command-line options: -EudoriaBenchmarkLevels=2x2,3x2,1x2,4x1 (level x runs), -EudoriaBenchmarkTag=<label>.
 */
UCLASS()
class EUDORIA_API AEudoriaRenderBenchmark : public AActor
{
	GENERATED_BODY()

public:
	AEudoriaRenderBenchmark();

	/** Starts the run for the given player. Returns false (and logs why) if the scene has no viewpoints. */
	bool Begin(APlayerController* InPlayer, const TArray<EudoriaBenchmark::FLevelRuns>& Levels, const FString& Tag, bool bQuitWhenDone);

	bool IsRunning() const { return StepIndex != INDEX_NONE; }

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	struct FSegmentResult
	{
		EudoriaBenchmark::FStep Step;
		EudoriaBenchmark::FSummary Summary;
		uint64 MaxUsedPhysicalMB = 0;
		uint64 MinAvailablePhysicalMB = 0;
	};

	void StartStep(int32 Index);
	void FinishStep();
	void Finish();
	void ApplyQualityLevel(int32 Level);
	void PlaceCamera(float StepSeconds);
	FString WriteResults() const;

	UPROPERTY(Transient)
	TObjectPtr<APlayerController> Player;

	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> Camera;

	UPROPERTY(Transient)
	TObjectPtr<AActor> PreviousViewTarget;

	TArray<FTransform> Viewpoints;
	TArray<EudoriaBenchmark::FStep> Steps;
	TArray<EudoriaBenchmark::FFrame> Frames;
	TArray<FSegmentResult> Results;
	int32 StepIndex = INDEX_NONE;
	float StepElapsed = 0.0f;
	bool bMeasuring = false;
	/** Time spent warming up so far, and how many graphics states were still compiling when it ended. */
	float WarmupElapsed = 0.0f;
	int32 PendingPipelinesAfterWarmup = 0;
	int32 AppliedLevel = INDEX_NONE;
	int32 OriginalLevel = INDEX_NONE;
	TSet<int32> ProfiledLevels;
	uint64 MaxUsedPhysicalMB = 0;
	uint64 MinAvailablePhysicalMB = 0;
	FString Tag;
	FDateTime StartedAt;
	bool bQuitWhenDone = false;
};
