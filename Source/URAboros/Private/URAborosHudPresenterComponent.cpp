#include "URAborosHudPresenterComponent.h"

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "URAborosRunStateComponent.h"

UURAborosHudPresenterComponent::UURAborosHudPresenterComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	PrimaryComponentTick.bTickEvenWhenPaused = true;
}

void UURAborosHudPresenterComponent::BeginPlay()
{
	Super::BeginPlay();
	SetTickableWhenPaused(true);

	ResolveRunState();

	if (!HudWidgetClass && !HudWidgetPath.IsNone())
	{
		HudWidgetClass = LoadClass<UUserWidget>(nullptr, *HudWidgetPath.ToString());
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (PC && HudWidgetClass)
	{
		HudWidget = CreateWidget<UUserWidget>(PC, HudWidgetClass);
		if (HudWidget)
		{
			HudWidget->AddToViewport(50);
			HudWidget->SetIsFocusable(true);
			ResolveWidgetReferences();
			SetPausePanelVisible(false);
			RefreshHud();
		}
	}

	if (RunState)
	{
		RunState->OnRunStateChanged.RemoveDynamic(this, &UURAborosHudPresenterComponent::HandleRunStateChanged);
		RunState->OnRunStateChanged.AddDynamic(this, &UURAborosHudPresenterComponent::HandleRunStateChanged);
	}
}

void UURAborosHudPresenterComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (RunState)
	{
		RunState->OnRunStateChanged.RemoveDynamic(this, &UURAborosHudPresenterComponent::HandleRunStateChanged);
	}

	if (HudWidget)
	{
		HudWidget->RemoveFromParent();
	}

	Super::EndPlay(EndPlayReason);
}

void UURAborosHudPresenterComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC)
	{
		return;
	}

	if (PC->WasInputKeyJustPressed(EKeys::P) || PC->WasInputKeyJustPressed(EKeys::Escape))
	{
		TogglePauseMenu();
	}
}

void UURAborosHudPresenterComponent::ShowPauseMenu()
{
	SetPausePanelVisible(true);
	SetGamePausedWithInput(true);
}

void UURAborosHudPresenterComponent::HidePauseMenu()
{
	SetPausePanelVisible(false);
	SetGamePausedWithInput(false);
}

void UURAborosHudPresenterComponent::TogglePauseMenu()
{
	if (bPauseMenuVisible)
	{
		HidePauseMenu();
	}
	else
	{
		ShowPauseMenu();
	}
}

void UURAborosHudPresenterComponent::RefreshHud()
{
	if (!RunState)
	{
		ResolveRunState();
	}

	if (!RunState)
	{
		return;
	}

	if (LevelText)
	{
		LevelText->SetText(FText::AsNumber(RunState->CurrentLevel));
	}
	if (XPBar)
	{
		XPBar->SetPercent(RunState->GetXPPercent());
	}
	if (XPText)
	{
		XPText->SetText(FText::FromString(FString::Printf(TEXT("XP %d / %d"), RunState->CurrentXP, RunState->XPPerLevel)));
	}
	if (HPBar)
	{
		HPBar->SetPercent(RunState->GetHealthPercent());
	}
	if (HPText)
	{
		HPText->SetText(FText::FromString(FString::Printf(TEXT("HP %.0f / %.0f"), RunState->CurrentHealth, RunState->MaxHealth)));
	}
	if (LivesText)
	{
		LivesText->SetText(FText::FromString(FString::Printf(TEXT("Жизни %d"), RunState->CurrentLives)));
	}
	if (KillsText)
	{
		KillsText->SetText(FText::FromString(FString::Printf(TEXT("Убийства %d"), RunState->CurrentMonsterKills)));
	}
}

void UURAborosHudPresenterComponent::HandleRunStateChanged()
{
	RefreshHud();
}

void UURAborosHudPresenterComponent::HandlePauseButtonClicked()
{
	ShowPauseMenu();
}

void UURAborosHudPresenterComponent::HandleResumeButtonClicked()
{
	HidePauseMenu();
}

void UURAborosHudPresenterComponent::HandleRestartButtonClicked()
{
	SetGamePausedWithInput(false);
	if (UWorld* World = GetWorld())
	{
		const FName LevelName(*UGameplayStatics::GetCurrentLevelName(World, true));
		UGameplayStatics::OpenLevel(World, LevelName);
	}
}

void UURAborosHudPresenterComponent::ResolveRunState()
{
	RunState = nullptr;
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	TArray<UURAborosRunStateComponent*> Components;
	Owner->GetComponents<UURAborosRunStateComponent>(Components);
	for (UURAborosRunStateComponent* Component : Components)
	{
		if (Component && (RunStateComponentName.IsNone() || Component->GetFName() == RunStateComponentName))
		{
			RunState = Component;
			return;
		}
	}

	if (Components.Num() > 0)
	{
		RunState = Components[0];
	}
}

void UURAborosHudPresenterComponent::ResolveWidgetReferences()
{
	if (!HudWidget || !HudWidget->WidgetTree)
	{
		return;
	}

	HudWidget->WidgetTree->ForEachWidget([](UWidget* Widget)
	{
		if (UImage* Image = Cast<UImage>(Widget))
		{
			Image->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
	});

	LevelText = Cast<UTextBlock>(HudWidget->WidgetTree->FindWidget(TEXT("LevelText")));
	XPText = Cast<UTextBlock>(HudWidget->WidgetTree->FindWidget(TEXT("XPText")));
	HPText = Cast<UTextBlock>(HudWidget->WidgetTree->FindWidget(TEXT("HPText")));
	LivesText = Cast<UTextBlock>(HudWidget->WidgetTree->FindWidget(TEXT("LivesText")));
	KillsText = Cast<UTextBlock>(HudWidget->WidgetTree->FindWidget(TEXT("KillsText")));
	XPBar = Cast<UProgressBar>(HudWidget->WidgetTree->FindWidget(TEXT("XPBar")));
	HPBar = Cast<UProgressBar>(HudWidget->WidgetTree->FindWidget(TEXT("HPBar")));
	PausePanel = HudWidget->WidgetTree->FindWidget(TEXT("PausePanel"));
	PauseButton = Cast<UButton>(HudWidget->WidgetTree->FindWidget(TEXT("PauseButton")));
	ResumeButton = Cast<UButton>(HudWidget->WidgetTree->FindWidget(TEXT("ResumeButton")));
	RestartButton = Cast<UButton>(HudWidget->WidgetTree->FindWidget(TEXT("RestartButton")));

	if (PauseButton)
	{
		PauseButton->SetIsEnabled(true);
		PauseButton->SetVisibility(ESlateVisibility::Visible);
		PauseButton->OnClicked.RemoveDynamic(this, &UURAborosHudPresenterComponent::HandlePauseButtonClicked);
		PauseButton->OnClicked.AddDynamic(this, &UURAborosHudPresenterComponent::HandlePauseButtonClicked);
	}
	if (ResumeButton)
	{
		ResumeButton->SetIsEnabled(true);
		ResumeButton->SetVisibility(ESlateVisibility::Visible);
		ResumeButton->OnClicked.RemoveDynamic(this, &UURAborosHudPresenterComponent::HandleResumeButtonClicked);
		ResumeButton->OnClicked.AddDynamic(this, &UURAborosHudPresenterComponent::HandleResumeButtonClicked);
	}
	if (RestartButton)
	{
		RestartButton->SetIsEnabled(true);
		RestartButton->SetVisibility(ESlateVisibility::Visible);
		RestartButton->OnClicked.RemoveDynamic(this, &UURAborosHudPresenterComponent::HandleRestartButtonClicked);
		RestartButton->OnClicked.AddDynamic(this, &UURAborosHudPresenterComponent::HandleRestartButtonClicked);
	}

	if (PausePanel)
	{
		TFunction<void(UWidget*)> MakePauseMenuClickSafe = [&](UWidget* Widget)
		{
			if (!Widget)
			{
				return;
			}

			if (UButton* Button = Cast<UButton>(Widget))
			{
				Button->SetIsEnabled(true);
				Button->SetVisibility(ESlateVisibility::Visible);
				return;
			}

			Widget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			if (UImage* Image = Cast<UImage>(Widget))
			{
				Image->SetVisibility(ESlateVisibility::HitTestInvisible);
			}
			else if (UTextBlock* TextBlock = Cast<UTextBlock>(Widget))
			{
				TextBlock->SetVisibility(ESlateVisibility::HitTestInvisible);
			}

			if (UPanelWidget* Panel = Cast<UPanelWidget>(Widget))
			{
				for (int32 ChildIndex = 0; ChildIndex < Panel->GetChildrenCount(); ++ChildIndex)
				{
					MakePauseMenuClickSafe(Panel->GetChildAt(ChildIndex));
				}
			}
		};

		MakePauseMenuClickSafe(PausePanel);
	}
}

void UURAborosHudPresenterComponent::SetGamePausedWithInput(bool bPaused)
{
	UWorld* World = GetWorld();
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!World || !PC)
	{
		return;
	}

	PC->bShowMouseCursor = bPaused;
	PC->bEnableClickEvents = bPaused;
	PC->bEnableMouseOverEvents = bPaused;

	if (bPaused)
	{
		UGameplayStatics::SetGamePaused(World, true);
		FInputModeGameAndUI InputMode;
		if (HudWidget)
		{
			InputMode.SetWidgetToFocus(HudWidget->GetCachedWidget());
		}
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PC->SetInputMode(InputMode);
	}
	else
	{
		UGameplayStatics::SetGamePaused(World, false);
		PC->SetInputMode(FInputModeGameOnly());
	}
}

void UURAborosHudPresenterComponent::SetPausePanelVisible(bool bVisible)
{
	bPauseMenuVisible = bVisible;
	if (PausePanel)
	{
		PausePanel->SetRenderOpacity(bVisible ? 1.0f : 0.0f);
		PausePanel->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}
