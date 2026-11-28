#pragma once

#include "CoreMinimal.h"

/**
 * Render benchmark of the test scene (sub-step 1.7, part C), as pure functions (testable without the engine):
 * what to measure, in which order, and the statistics of a series of frames. Plan 1.7, § 7.
 */
namespace EudoriaBenchmark
{
	/**
	 * One frame: total time, game thread time and GPU time, in milliseconds. The render thread time is not read
	 * here (the engine only fills it reliably while its own stats run): it comes from the CSV profile, split by
	 * the segment markers (tools/dev/measure-render.ps1).
	 */
	struct FFrame
	{
		float FrameMs = 0.0f;
		float GameMs = 0.0f;
		float GpuMs = 0.0f;
	};

	struct FSummary
	{
		int32 Frames = 0;
		double Seconds = 0.0;
		float FpsMean = 0.0f;       // frames / seconds
		float FpsMedian = 0.0f;     // 1000 / median frame time
		float Low1PercentFps = 0.0f; // 1000 / mean of the slowest 1 % of frames (at least one frame)
		float P99FrameMs = 0.0f;    // 99th percentile of the frame time (nearest rank)
		float MaxFrameMs = 0.0f;
		int32 Over33Ms = 0;         // frames slower than 30 images/s
		int32 Over100Ms = 0;        // visible hitches
		float GameMsMedian = 0.0f;
		float GpuMsMedian = 0.0f;
	};

	/** Nearest-rank percentile (Percent in [0, 100]) of Values; 0 for an empty array. */
	EUDORIA_API float Percentile(TArray<float> Values, float Percent);

	EUDORIA_API FSummary Summarize(TConstArrayView<FFrame> Frames);

	/** A quality level (Unreal scalability: 0 low ... 4 cinematic) and how many times it is measured. */
	struct FLevelRuns
	{
		int32 Level = 2;
		int32 Runs = 1;
	};

	/** The plan's order: High twice, Epic twice, Medium twice, Cinematic once. */
	EUDORIA_API FString DefaultLevels();

	/**
	 * The -EudoriaBenchmarkLevels= value of a command line, whole (commas included), else DefaultLevels().
	 * Unreal's FParse::Value stops at the first comma by default: campaign 1 measured only "2x2" because of it.
	 */
	EUDORIA_API FString LevelsFromCommandLine(const TCHAR* CommandLine);

	/**
	 * Parses "2x2,3x2,1x2,4x1" (level x runs). Returns false, with no partial result, on anything else:
	 * a level outside 0..4, runs outside 1..10, an empty list.
	 */
	EUDORIA_API bool ParseLevels(const FString& Text, TArray<FLevelRuns>& OutLevels);

	enum class EStepKind : uint8
	{
		Warmup,   // first pass, thrown away (shaders, GPU states, streaming): its hitches are reported apart
		View,     // camera still at one of the viewpoints
		Traverse, // camera moving through the viewpoints (streaming, Nanite in motion)
	};

	struct FStep
	{
		EStepKind Kind = EStepKind::View;
		int32 Level = 2;
		int32 Run = 1;       // 1-based; 0 for the warm-up
		int32 View = 0;      // 1-based viewpoint for View steps, 0 otherwise
		float SettleSeconds = 0.0f;
		float MeasureSeconds = 0.0f;
	};

	struct FTimings
	{
		int32 ViewCount = 5;
		float SettleSeconds = 5.0f;
		float MeasureSeconds = 15.0f;
		float WarmupSecondsPerView = 4.0f;
	};

	/** Warm-up at the first level (every view), then, per level and run: every view, then the traverse. */
	EUDORIA_API TArray<FStep> BuildPlan(TConstArrayView<FLevelRuns> Levels, const FTimings& Timings);

	/** Total duration of a plan, in seconds (to tell the owner how long to keep away from the PC). */
	EUDORIA_API float PlanSeconds(TConstArrayView<FStep> Steps);

	/** Name of a segment in the CSV profile markers and in the results, e.g. "view-L2-R1-V3". */
	EUDORIA_API FString SegmentName(const FStep& Step);
}
