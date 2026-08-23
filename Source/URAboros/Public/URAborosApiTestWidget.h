#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "URAborosApiTypes.h"
#include "URAborosApiTestWidget.generated.h"

class UButton;
class UEditableTextBox;
class UTextBlock;
class UVerticalBox;
class UWidget;
class UURAborosApiClientSubsystem;

UCLASS(BlueprintType, Blueprintable)
class URABOROS_API UURAborosApiTestWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "URAboros|API Test UI")
	void RefreshAll();

	UFUNCTION(BlueprintCallable, Category = "URAboros|API Test UI")
	void RefreshBoss();

	UFUNCTION(BlueprintCallable, Category = "URAboros|API Test UI")
	void RegisterPlayerFromInput();

	UFUNCTION(BlueprintCallable, Category = "URAboros|API Test UI")
	void SubmitSacrificeFromInput();

	UFUNCTION(BlueprintCallable, Category = "URAboros|API Test UI")
	void RefreshLeaderboard();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "URAboros|API Test UI")
	bool bBuildDefaultLayout = false;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadOnly, Category = "URAboros|API Test UI")
	TObjectPtr<UEditableTextBox> PlayerNameTextBox;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadOnly, Category = "URAboros|API Test UI")
	TObjectPtr<UEditableTextBox> DamageTextBox;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadOnly, Category = "URAboros|API Test UI")
	TObjectPtr<UEditableTextBox> LevelTextBox;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadOnly, Category = "URAboros|API Test UI")
	TObjectPtr<UEditableTextBox> RunSecondsTextBox;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadOnly, Category = "URAboros|API Test UI")
	TObjectPtr<UButton> RefreshBossButton;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadOnly, Category = "URAboros|API Test UI")
	TObjectPtr<UButton> RegisterPlayerButton;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadOnly, Category = "URAboros|API Test UI")
	TObjectPtr<UButton> SubmitSacrificeButton;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadOnly, Category = "URAboros|API Test UI")
	TObjectPtr<UButton> RefreshLeaderboardButton;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadOnly, Category = "URAboros|API Test UI")
	TObjectPtr<UTextBlock> BossTextBlock;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadOnly, Category = "URAboros|API Test UI")
	TObjectPtr<UWidget> BossTextBox;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadOnly, Category = "URAboros|API Test UI")
	TObjectPtr<UTextBlock> PlayerTextBlock;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadOnly, Category = "URAboros|API Test UI")
	TObjectPtr<UTextBlock> SingleMatchLeaderboardTextBlock;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadOnly, Category = "URAboros|API Test UI")
	TObjectPtr<UWidget> SingleMatchLeaderboardTextBox;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadOnly, Category = "URAboros|API Test UI")
	TObjectPtr<UTextBlock> LifetimeLeaderboardTextBlock;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadOnly, Category = "URAboros|API Test UI")
	TObjectPtr<UTextBlock> StatusTextBlock;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadOnly, Category = "URAboros|API Test UI")
	TObjectPtr<UEditableTextBox> StatusTextBox;

private:
	UFUNCTION()
	void HandleRefreshBossClicked();

	UFUNCTION()
	void HandleRegisterPlayerClicked();

	UFUNCTION()
	void HandleSubmitSacrificeClicked();

	UFUNCTION()
	void HandleRefreshLeaderboardClicked();

	UFUNCTION()
	void HandleBossLoaded(bool bSuccess, FURAborosBossState Boss);

	UFUNCTION()
	void HandlePlayerRegistered(bool bSuccess, FURAborosPlayerState Player);

	UFUNCTION()
	void HandleSacrificeSubmitted(bool bSuccess, FURAborosBossState Boss, FURAborosPlayerState Player, FString MatchId);

	UFUNCTION()
	void HandleLeaderboardLoaded(bool bSuccess, FURAborosLeaderboard Leaderboard);

	UFUNCTION()
	void HandleApiError(FString Action, int32 HttpStatus, FString ErrorMessage);

	UURAborosApiClientSubsystem* GetApiClient() const;
	FString GetPlayerName() const;
	int32 GetInputInt(const UEditableTextBox* TextBox, int32 DefaultValue) const;
	void SetStatus(const FString& Message) const;
	void UpdateSubmitButtonState() const;
	void ApplyDefaultWidgetText();
	void SetButtonLabel(UButton* Button, const FString& Label);
	void SetTextBoxDefaults(UEditableTextBox* TextBox, const FString& Hint, const FString& InitialText);
	void SetTextBlockDefault(UTextBlock* TextBlock, const FString& Text);
	void SetOutputWidgetDefault(UWidget* Widget, const FString& InitialText);
	void SetWidgetText(UWidget* Widget, const FText& Text) const;
	void BuildDefaultLayout();
	UEditableTextBox* AddTextBoxRow(UVerticalBox* RootBox, const FString& Label, const FString& InitialText);
	void AddButtonRow(UVerticalBox* RootBox);
	UTextBlock* AddOutputBlock(UVerticalBox* RootBox, const FString& InitialText);
	UButton* MakeButton(const FString& Label);
	void WriteBoss(const FURAborosBossState& Boss) const;
	void WritePlayer(const FURAborosPlayerState& Player) const;
	void WriteLeaderboard(const FURAborosLeaderboard& Leaderboard) const;
	static FString FormatLeaderboardRows(const TArray<FURAborosLeaderboardRow>& Rows);
};
