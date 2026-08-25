#include "URAborosApiTestWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/MultiLineEditableTextBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/Widget.h"
#include "Engine/GameInstance.h"
#include "URAborosApiClientSubsystem.h"

void UURAborosApiTestWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (bBuildDefaultLayout && WidgetTree && !WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}

	ApplyDefaultWidgetText();

	if (RefreshBossButton)
	{
		RefreshBossButton->OnClicked.RemoveDynamic(this, &UURAborosApiTestWidget::HandleRefreshBossClicked);
		RefreshBossButton->OnClicked.AddDynamic(this, &UURAborosApiTestWidget::HandleRefreshBossClicked);
	}

	if (RegisterPlayerButton)
	{
		RegisterPlayerButton->OnClicked.RemoveDynamic(this, &UURAborosApiTestWidget::HandleRegisterPlayerClicked);
		RegisterPlayerButton->OnClicked.AddDynamic(this, &UURAborosApiTestWidget::HandleRegisterPlayerClicked);
	}

	if (SubmitSacrificeButton)
	{
		SubmitSacrificeButton->OnClicked.RemoveDynamic(this, &UURAborosApiTestWidget::HandleSubmitSacrificeClicked);
		SubmitSacrificeButton->OnClicked.AddDynamic(this, &UURAborosApiTestWidget::HandleSubmitSacrificeClicked);
	}

	if (RefreshLeaderboardButton)
	{
		RefreshLeaderboardButton->OnClicked.RemoveDynamic(this, &UURAborosApiTestWidget::HandleRefreshLeaderboardClicked);
		RefreshLeaderboardButton->OnClicked.AddDynamic(this, &UURAborosApiTestWidget::HandleRefreshLeaderboardClicked);
	}

	if (UURAborosApiClientSubsystem* ApiClient = GetApiClient())
	{
		ApiClient->OnBossLoaded.RemoveDynamic(this, &UURAborosApiTestWidget::HandleBossLoaded);
		ApiClient->OnBossLoaded.AddDynamic(this, &UURAborosApiTestWidget::HandleBossLoaded);
		ApiClient->OnPlayerRegistered.RemoveDynamic(this, &UURAborosApiTestWidget::HandlePlayerRegistered);
		ApiClient->OnPlayerRegistered.AddDynamic(this, &UURAborosApiTestWidget::HandlePlayerRegistered);
		ApiClient->OnSacrificeSubmitted.RemoveDynamic(this, &UURAborosApiTestWidget::HandleSacrificeSubmitted);
		ApiClient->OnSacrificeSubmitted.AddDynamic(this, &UURAborosApiTestWidget::HandleSacrificeSubmitted);
		ApiClient->OnLeaderboardLoaded.RemoveDynamic(this, &UURAborosApiTestWidget::HandleLeaderboardLoaded);
		ApiClient->OnLeaderboardLoaded.AddDynamic(this, &UURAborosApiTestWidget::HandleLeaderboardLoaded);
		ApiClient->OnApiError.RemoveDynamic(this, &UURAborosApiTestWidget::HandleApiError);
		ApiClient->OnApiError.AddDynamic(this, &UURAborosApiTestWidget::HandleApiError);
	}

	SetStatus(TEXT("Интерфейс готов."));
	RefreshAll();
}

void UURAborosApiTestWidget::NativeDestruct()
{
	if (UURAborosApiClientSubsystem* ApiClient = GetApiClient())
	{
		ApiClient->OnBossLoaded.RemoveDynamic(this, &UURAborosApiTestWidget::HandleBossLoaded);
		ApiClient->OnPlayerRegistered.RemoveDynamic(this, &UURAborosApiTestWidget::HandlePlayerRegistered);
		ApiClient->OnSacrificeSubmitted.RemoveDynamic(this, &UURAborosApiTestWidget::HandleSacrificeSubmitted);
		ApiClient->OnLeaderboardLoaded.RemoveDynamic(this, &UURAborosApiTestWidget::HandleLeaderboardLoaded);
		ApiClient->OnApiError.RemoveDynamic(this, &UURAborosApiTestWidget::HandleApiError);
	}

	Super::NativeDestruct();
}

void UURAborosApiTestWidget::RefreshAll()
{
	RefreshBoss();
	RefreshLeaderboard();
}

void UURAborosApiTestWidget::RefreshBoss()
{
	if (UURAborosApiClientSubsystem* ApiClient = GetApiClient())
	{
		SetStatus(TEXT("Loading monster goal..."));
		ApiClient->GetBoss();
	}
}

void UURAborosApiTestWidget::RegisterPlayerFromInput()
{
	const FString PlayerName = GetPlayerName();
	if (PlayerName.IsEmpty())
	{
		SetStatus(TEXT("Enter player name first."));
		return;
	}

	if (UURAborosApiClientSubsystem* ApiClient = GetApiClient())
	{
		SetStatus(TEXT("Registering player..."));
		ApiClient->RegisterPlayer(PlayerName);
	}
}

void UURAborosApiTestWidget::SubmitSacrificeFromInput()
{
	const FString PlayerName = GetPlayerName();
	if (PlayerName.IsEmpty())
	{
		SetStatus(TEXT("Enter player name first."));
		return;
	}

	const int32 Kills = GetInputInt(DamageTextBox, 0);
	if (Kills <= 0)
	{
		SetStatus(TEXT("Kills must be greater than zero."));
		return;
	}

	if (UURAborosApiClientSubsystem* ApiClient = GetApiClient())
	{
		if (ApiClient->IsSacrificeInFlight())
		{
			SetStatus(TEXT("Kill submit request is already in progress."));
			return;
		}

		UpdateSubmitButtonState();
		SetStatus(TEXT("Sending kills..."));
		ApiClient->SubmitMonsterKills(PlayerName, Kills, GetInputInt(LevelTextBox, 1), GetInputInt(RunSecondsTextBox, 0));
	}
}

void UURAborosApiTestWidget::RefreshLeaderboard()
{
	if (UURAborosApiClientSubsystem* ApiClient = GetApiClient())
	{
		SetStatus(TEXT("Loading leaderboard..."));
		ApiClient->GetLeaderboard();
	}
}

void UURAborosApiTestWidget::HandleRefreshBossClicked()
{
	RefreshBoss();
}

void UURAborosApiTestWidget::HandleRegisterPlayerClicked()
{
	RegisterPlayerFromInput();
}

void UURAborosApiTestWidget::HandleSubmitSacrificeClicked()
{
	SubmitSacrificeFromInput();
}

void UURAborosApiTestWidget::HandleRefreshLeaderboardClicked()
{
	RefreshLeaderboard();
}

void UURAborosApiTestWidget::HandleBossLoaded(bool bSuccess, FURAborosBossState Boss)
{
	if (bSuccess)
	{
		WriteBoss(Boss);
		SetStatus(TEXT("Monster goal loaded."));
	}
	else
	{
		SetStatus(TEXT("Failed to load monster goal."));
	}
}

void UURAborosApiTestWidget::HandlePlayerRegistered(bool bSuccess, FURAborosPlayerState Player)
{
	if (bSuccess)
	{
		WritePlayer(Player);
		SetStatus(TEXT("Player ready."));
	}
	else
	{
		SetStatus(TEXT("Failed to register player."));
	}
}

void UURAborosApiTestWidget::HandleSacrificeSubmitted(bool bSuccess, FURAborosBossState Boss, FURAborosPlayerState Player, FString MatchId)
{
	UpdateSubmitButtonState();

	if (bSuccess)
	{
		WriteBoss(Boss);
		WritePlayer(Player);
		SetStatus(FString::Printf(TEXT("Kills sent. Match: %s"), *MatchId));
		RefreshLeaderboard();
	}
	else
	{
		SetStatus(TEXT("Failed to send kills."));
	}
}

void UURAborosApiTestWidget::HandleLeaderboardLoaded(bool bSuccess, FURAborosLeaderboard Leaderboard)
{
	if (bSuccess)
	{
		WriteLeaderboard(Leaderboard);
		SetStatus(TEXT("Leaderboard loaded."));
	}
	else
	{
		SetStatus(TEXT("Failed to load leaderboard."));
	}
}

void UURAborosApiTestWidget::HandleApiError(FString Action, int32 HttpStatus, FString ErrorMessage)
{
	UpdateSubmitButtonState();
	SetStatus(FString::Printf(TEXT("%s failed (%d): %s"), *Action, HttpStatus, *ErrorMessage));
}

UURAborosApiClientSubsystem* UURAborosApiTestWidget::GetApiClient() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UURAborosApiClientSubsystem>() : nullptr;
}

FString UURAborosApiTestWidget::GetPlayerName() const
{
	return PlayerNameTextBox ? PlayerNameTextBox->GetText().ToString().TrimStartAndEnd() : FString();
}

int32 UURAborosApiTestWidget::GetInputInt(const UEditableTextBox* TextBox, int32 DefaultValue) const
{
	if (!TextBox)
	{
		return DefaultValue;
	}

	const FString RawValue = TextBox->GetText().ToString().TrimStartAndEnd();
	if (RawValue.IsEmpty())
	{
		return DefaultValue;
	}

	return FCString::Atoi(*RawValue);
}

void UURAborosApiTestWidget::SetStatus(const FString& Message) const
{
	const FText StatusText = FText::FromString(Message);
	if (StatusTextBox)
	{
		StatusTextBox->SetText(StatusText);
	}
	if (StatusTextBlock)
	{
		StatusTextBlock->SetText(StatusText);
	}
}

void UURAborosApiTestWidget::UpdateSubmitButtonState() const
{
	if (SubmitSacrificeButton)
	{
		const UURAborosApiClientSubsystem* ApiClient = GetApiClient();
		SubmitSacrificeButton->SetIsEnabled(!ApiClient || !ApiClient->IsSacrificeInFlight());
	}
}

void UURAborosApiTestWidget::ApplyDefaultWidgetText()
{
	SetTextBoxDefaults(PlayerNameTextBox, TEXT("Имя игрока"), TEXT("Player"));
	SetTextBoxDefaults(DamageTextBox, TEXT("Убийства"), TEXT("10"));
	SetTextBoxDefaults(LevelTextBox, TEXT("Уровень"), TEXT("1"));
	SetTextBoxDefaults(RunSecondsTextBox, TEXT("Секунды забега"), TEXT("0"));

	SetButtonLabel(RefreshBossButton, TEXT("Цель"));
	SetButtonLabel(RegisterPlayerButton, TEXT("Игрок"));
	SetButtonLabel(SubmitSacrificeButton, TEXT("Записать убийства"));
	SetButtonLabel(RefreshLeaderboardButton, TEXT("Лидерборд"));

	SetTextBlockDefault(BossTextBlock, TEXT("Цель: загрузка..."));
	SetOutputWidgetDefault(BossTextBox, TEXT("Осталось монстров: загрузка..."));
	SetTextBlockDefault(PlayerTextBlock, TEXT("Игрок: нет данных"));
	SetTextBlockDefault(SingleMatchLeaderboardTextBlock, TEXT("Топ за матч"));
	SetOutputWidgetDefault(SingleMatchLeaderboardTextBox, TEXT("Лидерборд: загрузка..."));
	SetTextBlockDefault(LifetimeLeaderboardTextBlock, TEXT("Топ за все время"));
	SetTextBlockDefault(StatusTextBlock, TEXT("Интерфейс готов."));
	SetTextBoxDefaults(StatusTextBox, TEXT("Статус"), TEXT("Интерфейс готов."));
}

void UURAborosApiTestWidget::SetButtonLabel(UButton* Button, const FString& Label)
{
	if (!Button || !WidgetTree)
	{
		return;
	}

	if (UTextBlock* ExistingText = Cast<UTextBlock>(Button->GetContent()))
	{
		ExistingText->SetText(FText::FromString(Label));
		ExistingText->SetJustification(ETextJustify::Center);
		return;
	}

	UTextBlock* ButtonText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	ButtonText->SetText(FText::FromString(Label));
	ButtonText->SetJustification(ETextJustify::Center);
	Button->ClearChildren();
	Button->AddChild(ButtonText);
}

void UURAborosApiTestWidget::SetTextBoxDefaults(UEditableTextBox* TextBox, const FString& Hint, const FString& InitialText)
{
	if (!TextBox)
	{
		return;
	}

	TextBox->SetHintText(FText::FromString(Hint));
	TextBox->SetForegroundColor(FLinearColor(0.02f, 0.02f, 0.025f, 1.0f));
	TextBox->SetJustification(ETextJustify::Left);
	if (TextBox->GetText().IsEmpty())
	{
		TextBox->SetText(FText::FromString(InitialText));
	}
}

void UURAborosApiTestWidget::SetTextBlockDefault(UTextBlock* TextBlock, const FString& Text)
{
	if (TextBlock && TextBlock->GetText().IsEmpty())
	{
		TextBlock->SetText(FText::FromString(Text));
	}
}

void UURAborosApiTestWidget::SetOutputWidgetDefault(UWidget* Widget, const FString& InitialText)
{
	if (!Widget)
	{
		return;
	}

	if (UTextBlock* TextBlock = Cast<UTextBlock>(Widget))
	{
		SetTextBlockDefault(TextBlock, InitialText);
		return;
	}

	if (UEditableTextBox* TextBox = Cast<UEditableTextBox>(Widget))
	{
		SetTextBoxDefaults(TextBox, InitialText, InitialText);
		TextBox->SetIsReadOnly(true);
		TextBox->SetForegroundColor(FLinearColor(0.02f, 0.02f, 0.025f, 1.0f));
		TextBox->SetJustification(ETextJustify::Left);
		return;
	}

	if (UMultiLineEditableTextBox* MultiLineTextBox = Cast<UMultiLineEditableTextBox>(Widget))
	{
		MultiLineTextBox->SetIsReadOnly(true);
		MultiLineTextBox->SetForegroundColor(FLinearColor(0.02f, 0.02f, 0.025f, 1.0f));
		if (MultiLineTextBox->GetText().IsEmpty())
		{
			MultiLineTextBox->SetText(FText::FromString(InitialText));
		}
	}
}

void UURAborosApiTestWidget::SetWidgetText(UWidget* Widget, const FText& Text) const
{
	if (!Widget)
	{
		return;
	}

	if (UTextBlock* TextBlock = Cast<UTextBlock>(Widget))
	{
		TextBlock->SetText(Text);
		return;
	}

	if (UMultiLineEditableTextBox* MultiLineTextBox = Cast<UMultiLineEditableTextBox>(Widget))
	{
		MultiLineTextBox->SetText(Text);
		return;
	}

	if (UEditableTextBox* TextBox = Cast<UEditableTextBox>(Widget))
	{
		FString FlatText = Text.ToString();
		FlatText.ReplaceInline(TEXT("\r\n"), TEXT(" | "));
		FlatText.ReplaceInline(TEXT("\n"), TEXT(" | "));
		TextBox->SetText(FText::FromString(FlatText));
	}
}
void UURAborosApiTestWidget::BuildDefaultLayout()
{
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("AutoCanvas"));
	WidgetTree->RootWidget = Canvas;

	UVerticalBox* RootBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("AutoRootBox"));
	UCanvasPanelSlot* RootSlot = Canvas->AddChildToCanvas(RootBox);
	RootSlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
	RootSlot->SetPosition(FVector2D(32.0f, 32.0f));
	RootSlot->SetSize(FVector2D(720.0f, 620.0f));

	PlayerNameTextBox = AddTextBoxRow(RootBox, TEXT("Player name"), TEXT("Player"));
	DamageTextBox = AddTextBoxRow(RootBox, TEXT("Kills"), TEXT("10"));
	SubmitSacrificeButton = MakeButton(TEXT("Submit kills"));
	UVerticalBoxSlot* ButtonSlot = RootBox->AddChildToVerticalBox(SubmitSacrificeButton);
	ButtonSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));

	BossTextBlock = AddOutputBlock(RootBox, TEXT("Goal: loading..."));
	SingleMatchLeaderboardTextBlock = AddOutputBlock(RootBox, TEXT("Leaderboard"));
	StatusTextBlock = AddOutputBlock(RootBox, TEXT("Ready"));
}

UEditableTextBox* UURAborosApiTestWidget::AddTextBoxRow(UVerticalBox* RootBox, const FString& Label, const FString& InitialText)
{
	if (!WidgetTree || !RootBox)
	{
		return nullptr;
	}

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UVerticalBoxSlot* RowSlot = RootBox->AddChildToVerticalBox(Row);
	RowSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));

	UTextBlock* LabelBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	LabelBlock->SetText(FText::FromString(Label));
	UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(LabelBlock);
	LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
	LabelSlot->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));

	UEditableTextBox* TextBox = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass());
	TextBox->SetText(FText::FromString(InitialText));
	TextBox->SetHintText(FText::FromString(Label));
	UHorizontalBoxSlot* InputSlot = Row->AddChildToHorizontalBox(TextBox);
	InputSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	return TextBox;
}

void UURAborosApiTestWidget::AddButtonRow(UVerticalBox* RootBox)
{
	if (!WidgetTree || !RootBox)
	{
		return;
	}

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("AutoButtonRow"));
	UVerticalBoxSlot* RowSlot = RootBox->AddChildToVerticalBox(Row);
	RowSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));

	RefreshBossButton = MakeButton(TEXT("Refresh goal"));
	RegisterPlayerButton = MakeButton(TEXT("Register player"));
	SubmitSacrificeButton = MakeButton(TEXT("Submit kills"));
	RefreshLeaderboardButton = MakeButton(TEXT("Refresh leaderboard"));

	TArray<UButton*> Buttons = { RefreshBossButton, RegisterPlayerButton, SubmitSacrificeButton, RefreshLeaderboardButton };
	for (UButton* Button : Buttons)
	{
		UHorizontalBoxSlot* ButtonSlot = Row->AddChildToHorizontalBox(Button);
		ButtonSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		ButtonSlot->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
	}
}

UTextBlock* UURAborosApiTestWidget::AddOutputBlock(UVerticalBox* RootBox, const FString& InitialText)
{
	if (!WidgetTree || !RootBox)
	{
		return nullptr;
	}

	UTextBlock* TextBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	TextBlock->SetText(FText::FromString(InitialText));
	TextBlock->SetAutoWrapText(true);

	UVerticalBoxSlot* TextBlockSlot = RootBox->AddChildToVerticalBox(TextBlock);
	TextBlockSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));
	TextBlockSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
	return TextBlock;
}

UButton* UURAborosApiTestWidget::MakeButton(const FString& Label)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	UTextBlock* ButtonText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	ButtonText->SetText(FText::FromString(Label));
	ButtonText->SetJustification(ETextJustify::Center);
	Button->AddChild(ButtonText);
	return Button;
}

void UURAborosApiTestWidget::WriteBoss(const FURAborosBossState& Boss) const
{
	const FText BossText = FText::FromString(FString::Printf(
		TEXT("%s\nОсталось монстров: %d / %d\nУничтожено всего: %lld\nПобеда: %s"),
		*Boss.DisplayName,
		Boss.RemainingKills,
		Boss.TargetKills,
		Boss.TotalKills,
		Boss.bIsDefeated ? TEXT("да") : TEXT("нет")));

	if (BossTextBlock)
	{
		BossTextBlock->SetText(BossText);
	}

	SetWidgetText(BossTextBox, BossText);
}

void UURAborosApiTestWidget::WritePlayer(const FURAborosPlayerState& Player) const
{
	if (!PlayerTextBlock)
	{
		return;
	}

	PlayerTextBlock->SetText(FText::FromString(FString::Printf(
		TEXT("%s\nВсего убийств: %lld\nЛучший забег: %d\nЗабегов: %d"),
		*Player.PlayerName,
		Player.TotalKills,
		Player.BestMatchKills,
		Player.RunCount)));
}

void UURAborosApiTestWidget::WriteLeaderboard(const FURAborosLeaderboard& Leaderboard) const
{
	const FText SingleMatchText = FText::FromString(FormatLeaderboardRows(Leaderboard.SingleMatch));
	if (SingleMatchLeaderboardTextBlock)
	{
		SingleMatchLeaderboardTextBlock->SetText(SingleMatchText);
	}
	SetWidgetText(SingleMatchLeaderboardTextBox, SingleMatchText);

	if (LifetimeLeaderboardTextBlock)
	{
		LifetimeLeaderboardTextBlock->SetText(FText::FromString(FormatLeaderboardRows(Leaderboard.Lifetime)));
	}
}

FString UURAborosApiTestWidget::FormatLeaderboardRows(const TArray<FURAborosLeaderboardRow>& Rows)
{
	if (Rows.IsEmpty())
	{
		return TEXT("Место | Игрок | Убийства\nпусто");
	}

	FString Result = TEXT("Место | Игрок | Убийства\n");
	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		const FURAborosLeaderboardRow& Row = Rows[Index];
		Result += FString::Printf(TEXT("%d | %s | %lld"), Index + 1, *Row.PlayerName, Row.Kills);
		if (Index + 1 < Rows.Num())
		{
			Result += LINE_TERMINATOR;
		}
	}

	return Result;
}
