#include "RenderTest/EudoriaRenderTestPlayerController.h"

#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Eudoria.h"
#include "EudoriaSession.h"
#include "EudoriaSessionSubsystem.h"
#include "GameMapsSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "RenderTest/EudoriaBenchmarkStats.h"
#include "RenderTest/EudoriaRenderBenchmark.h"
#include "RenderTest/EudoriaRenderTestInput.h"
#include "UI/EudoriaPauseMenu.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(EudoriaRenderTestPlayerController)

UEudoriaRenderTestInput* AEudoriaRenderTestPlayerController::GetRenderTestInput()
{
	if (!RenderTestInput)
	{
		RenderTestInput = UEudoriaRenderTestInput::Create(this);
	}
	return RenderTestInput;
}

void AEudoriaRenderTestPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController())
	{
		return;
	}
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(GetRenderTestInput()->Context, 0);
	}
	UseGameInput();

	// Unattended measurement: the game was launched on the test map with -EudoriaBenchmark.
	if (FParse::Param(FCommandLine::Get(), TEXT("EudoriaBenchmark")))
	{
		StartBenchmark(true);
	}
}

void AEudoriaRenderTestPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (UEnhancedInputComponent* Enhanced = Cast<UEnhancedInputComponent>(InputComponent))
	{
		Enhanced->BindAction(GetRenderTestInput()->Pause, ETriggerEvent::Started, this, &ThisClass::OpenPauseMenu);
		Enhanced->BindAction(GetRenderTestInput()->Benchmark, ETriggerEvent::Started, this, &ThisClass::HandleBenchmarkKey);
	}
}

void AEudoriaRenderTestPlayerController::OpenPauseMenu()
{
	if (IsPauseMenuOpen())
	{
		return;
	}
	PauseMenu = CreateWidget<UEudoriaPauseMenu>(this, UEudoriaPauseMenu::StaticClass());
	if (!PauseMenu)
	{
		return;
	}
	PauseMenu->AddToViewport();

	// The world keeps running (a shared world will not pause for one player); only the input changes.
	FInputModeUIOnly InputMode;
	if (UWidget* Focus = PauseMenu->GetInitialFocus())
	{
		InputMode.SetWidgetToFocus(Focus->TakeWidget());
	}
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	SetShowMouseCursor(true);
}

void AEudoriaRenderTestPlayerController::ClosePauseMenu()
{
	if (PauseMenu)
	{
		PauseMenu->RemoveFromParent();
		PauseMenu = nullptr;
	}
	UseGameInput();
}

bool AEudoriaRenderTestPlayerController::IsPauseMenuOpen() const
{
	return PauseMenu && PauseMenu->IsInViewport();
}

void AEudoriaRenderTestPlayerController::ReturnToFrontEnd()
{
	UGameplayStatics::OpenLevel(this, FName(*UGameMapsSettings::GetGameDefaultMap()));
}

void AEudoriaRenderTestPlayerController::LogoutAndReturnToFrontEnd()
{
	const UGameInstance* GameInstance = GetGameInstance();
	if (UEudoriaSessionSubsystem* Sessions = GameInstance ? GameInstance->GetSubsystem<UEudoriaSessionSubsystem>() : nullptr)
	{
		// Same as the welcome screen: the tokens are forgotten at once (plan 1.3).
		Sessions->GetSession().Logout([](const FEudoriaApiStatus& Result)
		{
			if (Result.IsSet())
			{
				UE_LOG(LogEudoria, Warning, TEXT("The core did not confirm the logout (status %d)."), Result.GetValue().StatusCode);
			}
		});
	}
	ReturnToFrontEnd();
}

void AEudoriaRenderTestPlayerController::HandleBenchmarkKey()
{
	StartBenchmark(false);
}

void AEudoriaRenderTestPlayerController::StartBenchmark(bool bQuitWhenDone)
{
	if (Benchmark && Benchmark->IsRunning())
	{
		return;
	}
	FString LevelsText = EudoriaBenchmark::DefaultLevels();
	FParse::Value(FCommandLine::Get(), TEXT("EudoriaBenchmarkLevels="), LevelsText);
	TArray<EudoriaBenchmark::FLevelRuns> Levels;
	if (!EudoriaBenchmark::ParseLevels(LevelsText, Levels))
	{
		UE_LOG(LogEudoria, Error, TEXT("Render benchmark: invalid -EudoriaBenchmarkLevels=%s (expected e.g. 2x2,3x2,1x2,4x1)."), *LevelsText);
		return;
	}
	FString Tag;
	FParse::Value(FCommandLine::Get(), TEXT("EudoriaBenchmarkTag="), Tag);

	ClosePauseMenu();
	if (!Benchmark)
	{
		Benchmark = GetWorld()->SpawnActor<AEudoriaRenderBenchmark>();
	}
	if (!Benchmark || !Benchmark->Begin(this, Levels, Tag, bQuitWhenDone))
	{
		UE_LOG(LogEudoria, Error, TEXT("Render benchmark could not start."));
		if (bQuitWhenDone)
		{
			FPlatformMisc::RequestExit(false, TEXT("Render benchmark could not start"));
		}
	}
}

void AEudoriaRenderTestPlayerController::UseGameInput()
{
	SetShowMouseCursor(false);
	SetInputMode(FInputModeGameOnly());
}
