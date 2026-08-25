#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "URAborosHudPresenterComponent.generated.h"

class UButton;
class UProgressBar;
class UTextBlock;
class UURAborosRunStateComponent;
class UUserWidget;
class UWidget;

UCLASS(ClassGroup=(URAboros), meta=(BlueprintSpawnableComponent))
class URABOROS_API UURAborosHudPresenterComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UURAborosHudPresenterComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category="URAboros|HUD")
	void ShowPauseMenu();

	UFUNCTION(BlueprintCallable, Category="URAboros|HUD")
	void HidePauseMenu();

	UFUNCTION(BlueprintCallable, Category="URAboros|HUD")
	void TogglePauseMenu();

	UFUNCTION(BlueprintCallable, Category="URAboros|HUD")
	void RefreshHud();

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="URAboros|HUD")
	TSubclassOf<UUserWidget> HudWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="URAboros|HUD")
	FName HudWidgetPath = TEXT("/Game/UI/Widgets/WBP_RunHUD.WBP_RunHUD_C");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="URAboros|HUD")
	FName RunStateComponentName = TEXT("RunState");

private:
	UPROPERTY()
	TObjectPtr<UUserWidget> HudWidget;

	UPROPERTY()
	TObjectPtr<UURAborosRunStateComponent> RunState;

	UPROPERTY()
	TObjectPtr<UWidget> PausePanel;

	UPROPERTY()
	TObjectPtr<UTextBlock> LevelText;

	UPROPERTY()
	TObjectPtr<UTextBlock> XPText;

	UPROPERTY()
	TObjectPtr<UTextBlock> HPText;

	UPROPERTY()
	TObjectPtr<UTextBlock> LivesText;

	UPROPERTY()
	TObjectPtr<UTextBlock> KillsText;

	UPROPERTY()
	TObjectPtr<UProgressBar> XPBar;

	UPROPERTY()
	TObjectPtr<UProgressBar> HPBar;

	UPROPERTY()
	TObjectPtr<UButton> PauseButton;

	UPROPERTY()
	TObjectPtr<UButton> ResumeButton;

	UPROPERTY()
	TObjectPtr<UButton> RestartButton;

	bool bPauseMenuVisible = false;

	UFUNCTION()
	void HandleRunStateChanged();

	UFUNCTION()
	void HandlePauseButtonClicked();

	UFUNCTION()
	void HandleResumeButtonClicked();

	UFUNCTION()
	void HandleRestartButtonClicked();

	void ResolveRunState();
	void ResolveWidgetReferences();
	void SetGamePausedWithInput(bool bPaused);
	void SetPausePanelVisible(bool bVisible);
};
