#include "RenderTest/EudoriaBenchmarkStats.h"

#include "Misc/Parse.h"

namespace EudoriaBenchmark
{
	float Percentile(TArray<float> Values, float Percent)
	{
		if (Values.IsEmpty())
		{
			return 0.0f;
		}
		Values.Sort();
		const float Clamped = FMath::Clamp(Percent, 0.0f, 100.0f);
		// Nearest rank: the smallest value with at least Percent % of the values at or below it.
		const int32 Rank = FMath::Max(1, FMath::CeilToInt(Clamped / 100.0f * Values.Num()));
		return Values[FMath::Min(Rank, Values.Num()) - 1];
	}

	FSummary Summarize(TConstArrayView<FFrame> Frames)
	{
		FSummary Summary;
		Summary.Frames = Frames.Num();
		if (Frames.IsEmpty())
		{
			return Summary;
		}

		TArray<float> FrameMs;
		TArray<float> GameMs;
		TArray<float> GpuMs;
		double TotalMs = 0.0;
		for (const FFrame& Frame : Frames)
		{
			FrameMs.Add(Frame.FrameMs);
			GameMs.Add(Frame.GameMs);
			GpuMs.Add(Frame.GpuMs);
			TotalMs += Frame.FrameMs;
			Summary.MaxFrameMs = FMath::Max(Summary.MaxFrameMs, Frame.FrameMs);
			Summary.Over33Ms += Frame.FrameMs > 33.3f ? 1 : 0;
			Summary.Over100Ms += Frame.FrameMs > 100.0f ? 1 : 0;
		}

		Summary.Seconds = TotalMs / 1000.0;
		Summary.FpsMean = TotalMs > 0.0 ? static_cast<float>(Frames.Num() * 1000.0 / TotalMs) : 0.0f;
		const float MedianMs = Percentile(FrameMs, 50.0f);
		Summary.FpsMedian = MedianMs > 0.0f ? 1000.0f / MedianMs : 0.0f;
		Summary.P99FrameMs = Percentile(FrameMs, 99.0f);

		TArray<float> Slowest = FrameMs;
		Slowest.Sort(TGreater<float>());
		const int32 SlowCount = FMath::Max(1, Slowest.Num() / 100);
		double SlowMs = 0.0;
		for (int32 Index = 0; Index < SlowCount; ++Index)
		{
			SlowMs += Slowest[Index];
		}
		const double SlowMeanMs = SlowMs / SlowCount;
		Summary.Low1PercentFps = SlowMeanMs > 0.0 ? static_cast<float>(1000.0 / SlowMeanMs) : 0.0f;

		Summary.GameMsMedian = Percentile(GameMs, 50.0f);
		Summary.GpuMsMedian = Percentile(GpuMs, 50.0f);
		return Summary;
	}

	FString DefaultLevels()
	{
		return TEXT("2x2,3x2,1x2,4x1");
	}

	FString LevelsFromCommandLine(const TCHAR* CommandLine)
	{
		FString Levels;
		if (CommandLine && FParse::Value(CommandLine, TEXT("EudoriaBenchmarkLevels="), Levels, false))
		{
			return Levels;
		}
		return DefaultLevels();
	}

	bool ParseLevels(const FString& Text, TArray<FLevelRuns>& OutLevels)
	{
		TArray<FString> Items;
		Text.ParseIntoArray(Items, TEXT(","), true);
		TArray<FLevelRuns> Parsed;
		for (FString Item : Items)
		{
			Item.TrimStartAndEndInline();
			FString LevelText;
			FString RunsText;
			if (!Item.Split(TEXT("x"), &LevelText, &RunsText) || !LevelText.IsNumeric() || !RunsText.IsNumeric()
				|| LevelText.Contains(TEXT(".")) || RunsText.Contains(TEXT(".")))
			{
				return false;
			}
			const int32 Level = FCString::Atoi(*LevelText);
			const int32 Runs = FCString::Atoi(*RunsText);
			if (Level < 0 || Level > 4 || Runs < 1 || Runs > 10)
			{
				return false;
			}
			Parsed.Add(FLevelRuns{Level, Runs});
		}
		if (Parsed.IsEmpty())
		{
			return false;
		}
		OutLevels = MoveTemp(Parsed);
		return true;
	}

	TArray<FStep> BuildPlan(TConstArrayView<FLevelRuns> Levels, const FTimings& Timings)
	{
		TArray<FStep> Steps;
		if (Levels.IsEmpty() || Timings.ViewCount <= 0)
		{
			return Steps;
		}
		for (int32 View = 1; View <= Timings.ViewCount; ++View)
		{
			Steps.Add(FStep{EStepKind::Warmup, Levels[0].Level, 0, View, 0.0f, Timings.WarmupSecondsPerView});
		}
		for (const FLevelRuns& Entry : Levels)
		{
			for (int32 Run = 1; Run <= Entry.Runs; ++Run)
			{
				for (int32 View = 1; View <= Timings.ViewCount; ++View)
				{
					Steps.Add(FStep{EStepKind::View, Entry.Level, Run, View, Timings.SettleSeconds, Timings.MeasureSeconds});
				}
				// The traverse lasts as long as two views: long enough to stream the scene while moving.
				Steps.Add(FStep{EStepKind::Traverse, Entry.Level, Run, 0, Timings.SettleSeconds, 2.0f * Timings.MeasureSeconds});
			}
		}
		return Steps;
	}

	FString SegmentName(const FStep& Step)
	{
		const TCHAR* Kind = Step.Kind == EStepKind::Warmup ? TEXT("warmup") : Step.Kind == EStepKind::View ? TEXT("view") : TEXT("traverse");
		return FString::Printf(TEXT("%s-L%d-R%d-V%d"), Kind, Step.Level, Step.Run, Step.View);
	}

	float PlanSeconds(TConstArrayView<FStep> Steps)
	{
		float Total = 0.0f;
		for (const FStep& Step : Steps)
		{
			Total += Step.SettleSeconds + Step.MeasureSeconds;
		}
		return Total;
	}
}
