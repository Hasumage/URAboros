#include "URAborosApiClientSubsystem.h"

#include "HttpModule.h"
#include "Interfaces/IHttpResponse.h"
#include "Misc/Guid.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	constexpr int32 RequestTimeoutSeconds = 12;
	const FString DefaultApiBaseUrl = TEXT("http://uraboros.user9317.royal-hosting.top");
}

void UURAborosApiClientSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ApiBaseUrl = NormalizeApiBaseUrl(ApiBaseUrl);
}

void UURAborosApiClientSubsystem::SetApiBaseUrl(const FString& InApiBaseUrl)
{
	ApiBaseUrl = NormalizeApiBaseUrl(InApiBaseUrl);
}

FString UURAborosApiClientSubsystem::GetApiBaseUrl() const
{
	return ApiBaseUrl;
}

bool UURAborosApiClientSubsystem::IsSacrificeInFlight() const
{
	return bSacrificeInFlight;
}

void UURAborosApiClientSubsystem::GetBoss()
{
	SendGet(TEXT("boss"), [this](bool bSuccess, const TSharedPtr<FJsonObject>& Root)
	{
		const TSharedPtr<FJsonObject>* BossObject = nullptr;
		if (bSuccess && Root->TryGetObjectField(TEXT("boss"), BossObject))
		{
			OnBossLoaded.Broadcast(true, ParseBoss(*BossObject));
			return;
		}

		OnBossLoaded.Broadcast(false, FURAborosBossState());
	});
}

void UURAborosApiClientSubsystem::RegisterPlayer(const FString& PlayerName)
{
	TSharedPtr<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("player_name"), PlayerName);

	SendPost(TEXT("players"), Body, [this](bool bSuccess, const TSharedPtr<FJsonObject>& Root)
	{
		const TSharedPtr<FJsonObject>* PlayerObject = nullptr;
		if (bSuccess && Root->TryGetObjectField(TEXT("player"), PlayerObject))
		{
			OnPlayerRegistered.Broadcast(true, ParsePlayer(*PlayerObject));
			return;
		}

		OnPlayerRegistered.Broadcast(false, FURAborosPlayerState());
	});
}

void UURAborosApiClientSubsystem::SubmitSacrifice(const FString& PlayerName, int32 Damage, int32 Level, int32 RunSeconds)
{
	SubmitMonsterKillsWithMatchId(PlayerName, Damage, Level, RunSeconds, BuildMatchId());
}

void UURAborosApiClientSubsystem::SubmitSacrificeWithMatchId(const FString& PlayerName, int32 Damage, int32 Level, int32 RunSeconds, const FString& MatchId)
{
	SubmitMonsterKillsWithMatchId(PlayerName, Damage, Level, RunSeconds, MatchId);
}

void UURAborosApiClientSubsystem::SubmitMonsterKills(const FString& PlayerName, int32 Kills, int32 Level, int32 RunSeconds)
{
	SubmitMonsterKillsWithMatchId(PlayerName, Kills, Level, RunSeconds, BuildMatchId());
}

void UURAborosApiClientSubsystem::SubmitMonsterKillsWithMatchId(const FString& PlayerName, int32 Kills, int32 Level, int32 RunSeconds, const FString& MatchId)
{
	if (bSacrificeInFlight)
	{
		BroadcastError(TEXT("sacrifice"), 0, TEXT("Kill submit request is already in flight."));
		return;
	}

	if (PlayerName.TrimStartAndEnd().IsEmpty())
	{
		BroadcastError(TEXT("sacrifice"), 0, TEXT("Player name is empty."));
		OnSacrificeSubmitted.Broadcast(false, FURAborosBossState(), FURAborosPlayerState(), MatchId);
		return;
	}

	if (Kills <= 0)
	{
		BroadcastError(TEXT("sacrifice"), 0, TEXT("Kills must be greater than zero."));
		OnSacrificeSubmitted.Broadcast(false, FURAborosBossState(), FURAborosPlayerState(), MatchId);
		return;
	}

	bSacrificeInFlight = true;

	TSharedPtr<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("player_name"), PlayerName.TrimStartAndEnd());
	Body->SetNumberField(TEXT("kills"), Kills);
	Body->SetNumberField(TEXT("damage"), Kills);
	Body->SetNumberField(TEXT("level"), FMath::Max(0, Level));
	Body->SetNumberField(TEXT("run_seconds"), FMath::Max(0, RunSeconds));
	Body->SetStringField(TEXT("match_id"), MatchId.IsEmpty() ? BuildMatchId() : MatchId);

	SendPost(TEXT("sacrifice"), Body, [this](bool bSuccess, const TSharedPtr<FJsonObject>& Root)
	{
		bSacrificeInFlight = false;

		const TSharedPtr<FJsonObject>* BossObject = nullptr;
		const TSharedPtr<FJsonObject>* PlayerObject = nullptr;
		if (bSuccess && Root->TryGetObjectField(TEXT("boss"), BossObject) && Root->TryGetObjectField(TEXT("player"), PlayerObject))
		{
			FString ReturnedMatchId;
			Root->TryGetStringField(TEXT("match_id"), ReturnedMatchId);
			OnSacrificeSubmitted.Broadcast(true, ParseBoss(*BossObject), ParsePlayer(*PlayerObject), ReturnedMatchId);
			return;
		}

		OnSacrificeSubmitted.Broadcast(false, FURAborosBossState(), FURAborosPlayerState(), FString());
	});
}

void UURAborosApiClientSubsystem::GetLeaderboard()
{
	SendGet(TEXT("leaderboard"), [this](bool bSuccess, const TSharedPtr<FJsonObject>& Root)
	{
		FURAborosLeaderboard Leaderboard;

		const TArray<TSharedPtr<FJsonValue>>* SingleMatchRows = nullptr;
		const TArray<TSharedPtr<FJsonValue>>* LifetimeRows = nullptr;
		if (bSuccess)
		{
			Root->TryGetArrayField(TEXT("single_match"), SingleMatchRows);
			Root->TryGetArrayField(TEXT("lifetime"), LifetimeRows);
			Leaderboard.SingleMatch = ParseRows(SingleMatchRows);
			Leaderboard.Lifetime = ParseRows(LifetimeRows);
		}

		OnLeaderboardLoaded.Broadcast(bSuccess, Leaderboard);
	});
}

FString UURAborosApiClientSubsystem::NormalizeApiBaseUrl(const FString& InApiBaseUrl) const
{
	FString Result = InApiBaseUrl.TrimStartAndEnd();
	if (Result.IsEmpty() || !Result.Contains(TEXT("://")))
	{
		Result = DefaultApiBaseUrl;
	}

	while (Result.EndsWith(TEXT("/")))
	{
		Result.LeftChopInline(1);
	}
	return Result;
}

FString UURAborosApiClientSubsystem::BuildUrl(const FString& Action) const
{
	return FString::Printf(TEXT("%s/index.php?action=%s"), *ApiBaseUrl, *Action);
}

FString UURAborosApiClientSubsystem::BuildMatchId() const
{
	return FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower);
}

void UURAborosApiClientSubsystem::BroadcastError(const FString& Action, int32 HttpStatus, const FString& ErrorMessage)
{
	OnApiError.Broadcast(Action, HttpStatus, ErrorMessage);
}

void UURAborosApiClientSubsystem::SendGet(const FString& Action, TFunction<void(bool, const TSharedPtr<FJsonObject>&)> Handler)
{
	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(BuildUrl(Action));
	Request->SetVerb(TEXT("GET"));
	Request->SetTimeout(RequestTimeoutSeconds);
	Request->OnProcessRequestComplete().BindLambda([this, Action, Handler](FHttpRequestPtr, FHttpResponsePtr Response, bool bConnected)
	{
		TSharedPtr<FJsonObject> Root;
		const int32 HttpStatus = Response.IsValid() ? Response->GetResponseCode() : 0;
		const FString Content = Response.IsValid() ? Response->GetContentAsString() : FString();
		const bool bParsed = bConnected
			&& Response.IsValid()
			&& HttpStatus >= 200
			&& HttpStatus < 300
			&& FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Content), Root)
			&& IsOkResponse(Root);

		if (!bParsed)
		{
			BroadcastError(Action, HttpStatus, Content.IsEmpty() ? TEXT("Request failed or returned invalid JSON.") : Content);
		}

		Handler(bParsed, Root);
	});
	Request->ProcessRequest();
}

void UURAborosApiClientSubsystem::SendPost(const FString& Action, const TSharedPtr<FJsonObject>& Body, TFunction<void(bool, const TSharedPtr<FJsonObject>&)> Handler)
{
	FString Payload;
	FJsonSerializer::Serialize(Body.ToSharedRef(), TJsonWriterFactory<>::Create(&Payload));

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(BuildUrl(Action));
	Request->SetVerb(TEXT("POST"));
	Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	Request->SetContentAsString(Payload);
	Request->SetTimeout(RequestTimeoutSeconds);
	Request->OnProcessRequestComplete().BindLambda([this, Action, Handler](FHttpRequestPtr, FHttpResponsePtr Response, bool bConnected)
	{
		TSharedPtr<FJsonObject> Root;
		const int32 HttpStatus = Response.IsValid() ? Response->GetResponseCode() : 0;
		const FString Content = Response.IsValid() ? Response->GetContentAsString() : FString();
		const bool bParsed = bConnected
			&& Response.IsValid()
			&& HttpStatus >= 200
			&& HttpStatus < 300
			&& FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Content), Root)
			&& IsOkResponse(Root);

		if (!bParsed)
		{
			BroadcastError(Action, HttpStatus, Content.IsEmpty() ? TEXT("Request failed or returned invalid JSON.") : Content);
		}

		Handler(bParsed, Root);
	});
	Request->ProcessRequest();
}

bool UURAborosApiClientSubsystem::IsOkResponse(const TSharedPtr<FJsonObject>& Root)
{
	bool bOk = false;
	return Root.IsValid() && Root->TryGetBoolField(TEXT("ok"), bOk) && bOk;
}

FString UURAborosApiClientSubsystem::GetJsonString(const TSharedPtr<FJsonObject>& Object, const FString& FieldName)
{
	FString Value;
	if (Object.IsValid())
	{
		Object->TryGetStringField(FieldName, Value);
	}
	return Value;
}

int32 UURAborosApiClientSubsystem::GetJsonInt(const TSharedPtr<FJsonObject>& Object, const FString& FieldName)
{
	double Value = 0.0;
	if (Object.IsValid())
	{
		Object->TryGetNumberField(FieldName, Value);
	}
	return static_cast<int32>(Value);
}

int64 UURAborosApiClientSubsystem::GetJsonInt64(const TSharedPtr<FJsonObject>& Object, const FString& FieldName)
{
	double Value = 0.0;
	if (Object.IsValid())
	{
		Object->TryGetNumberField(FieldName, Value);
	}
	return static_cast<int64>(Value);
}

FURAborosBossState UURAborosApiClientSubsystem::ParseBoss(const TSharedPtr<FJsonObject>& Object)
{
	FURAborosBossState Result;
	Result.BossKey = GetJsonString(Object, TEXT("boss_key"));
	Result.DisplayName = GetJsonString(Object, TEXT("display_name"));
	Result.MaxHp = GetJsonInt(Object, TEXT("max_hp"));
	Result.CurrentHp = GetJsonInt(Object, TEXT("current_hp"));
	Result.TotalDamage = GetJsonInt64(Object, TEXT("total_damage"));
	Result.TargetKills = GetJsonInt(Object, TEXT("target_kills"));
	Result.RemainingKills = GetJsonInt(Object, TEXT("remaining_kills"));
	Result.TotalKills = GetJsonInt64(Object, TEXT("total_kills"));
	if (Result.TargetKills <= 0)
	{
		Result.TargetKills = Result.MaxHp;
	}
	if (Result.RemainingKills <= 0 && Result.CurrentHp > 0)
	{
		Result.RemainingKills = Result.CurrentHp;
	}
	if (Result.TotalKills <= 0 && Result.TotalDamage > 0)
	{
		Result.TotalKills = Result.TotalDamage;
	}
	Result.bIsDefeated = GetJsonInt(Object, TEXT("is_defeated")) != 0;
	return Result;
}

FURAborosPlayerState UURAborosApiClientSubsystem::ParsePlayer(const TSharedPtr<FJsonObject>& Object)
{
	FURAborosPlayerState Result;
	Result.Id = GetJsonInt(Object, TEXT("id"));
	Result.PlayerName = GetJsonString(Object, TEXT("player_name"));
	Result.TotalDamage = GetJsonInt64(Object, TEXT("total_damage"));
	Result.BestMatchDamage = GetJsonInt(Object, TEXT("best_match_damage"));
	Result.SacrificeCount = GetJsonInt(Object, TEXT("sacrifice_count"));
	Result.TotalKills = GetJsonInt64(Object, TEXT("total_kills"));
	Result.BestMatchKills = GetJsonInt(Object, TEXT("best_match_kills"));
	Result.RunCount = GetJsonInt(Object, TEXT("run_count"));
	if (Result.TotalKills <= 0 && Result.TotalDamage > 0)
	{
		Result.TotalKills = Result.TotalDamage;
	}
	if (Result.BestMatchKills <= 0 && Result.BestMatchDamage > 0)
	{
		Result.BestMatchKills = Result.BestMatchDamage;
	}
	if (Result.RunCount <= 0 && Result.SacrificeCount > 0)
	{
		Result.RunCount = Result.SacrificeCount;
	}
	return Result;
}

TArray<FURAborosLeaderboardRow> UURAborosApiClientSubsystem::ParseRows(const TArray<TSharedPtr<FJsonValue>>* Values)
{
	TArray<FURAborosLeaderboardRow> Rows;
	if (!Values)
	{
		return Rows;
	}

	for (const TSharedPtr<FJsonValue>& Value : *Values)
	{
		const TSharedPtr<FJsonObject> Object = Value.IsValid() ? Value->AsObject() : nullptr;
		if (!Object.IsValid())
		{
			continue;
		}

		FURAborosLeaderboardRow Row;
		Row.PlayerName = GetJsonString(Object, TEXT("player_name"));
		Row.Damage = GetJsonInt64(Object, TEXT("damage"));
		Row.Kills = GetJsonInt64(Object, TEXT("kills"));
		if (Row.Kills <= 0 && Row.Damage > 0)
		{
			Row.Kills = Row.Damage;
		}
		Rows.Add(Row);
	}

	return Rows;
}
