// Copyright QueueBitGames


#include "Characters/AbilitySystem/SFAbilitySystemLibrary.h"

#include "Characters/SFPlayerState.h"
#include "Characters/Alyse/AlysePlayerState.h"
#include "Game/SFGameMode.h"
#include "UI/WidgetControllers/SFWidgetController.h"
#include "Kismet/GameplayStatics.h"
#include "UI/HUD/SFHUD.h"

UOverlayWidgetController* USFAbilitySystemLibrary::GetOverlayWidgetController(const UObject* WorldContextObject)
{
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(WorldContextObject, 0))
	{
		if (ASFHUD* SFHUD = Cast<ASFHUD>(PC->GetHUD()))
		{
			AAlysePlayerState* PS = PC->GetPlayerState<AAlysePlayerState>();
			UAbilitySystemComponent* ASC = PS->GetAbilitySystemComponent();
			UAttributeSet* AS = PS->GetAttributeSet();
			const FWidgetControllerParams WidgetControllerParams(PC, PS, ASC, AS);
			return SFHUD->GetOrCreateOverlayWidgetController(WidgetControllerParams);
		}
	}
	return nullptr;
}

UAttributeMenuWidgetController* USFAbilitySystemLibrary::GetAttributeMenuWidgetController(
	const UObject* WorldContextObject)
{
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(WorldContextObject, 0))
	{
		if (ASFHUD* SFHUD = Cast<ASFHUD>(PC->GetHUD()))
		{
			AAlysePlayerState* PS = PC->GetPlayerState<AAlysePlayerState>();
			UAbilitySystemComponent* ASC = PS->GetAbilitySystemComponent();
			UAttributeSet* AS = PS->GetAttributeSet();
			const FWidgetControllerParams WidgetControllerParams(PC, PS, ASC, AS);
			return SFHUD->GetOrCreateAttributeMenuWidgetController(WidgetControllerParams);
		}
	}
	return nullptr;
}

void USFAbilitySystemLibrary::InititalizeDefaultAttributes(const UObject* WorldContextObject, ECharacterClass CharacterClass, float Level, UAbilitySystemComponent* ASC)
{
	ASFGameMode* SFGameMode = Cast<ASFGameMode>(UGameplayStatics::GetGameMode(WorldContextObject));
	if (SFGameMode == nullptr) return;

	
	
	UCharacterClassInfo* CharacterClassInfo = SFGameMode->CharacterClassInfo;
	FCharacterClassDefaultInfo ClassDefaultInfo = CharacterClassInfo->GetClassDefaultInfo(CharacterClass);
	
	
	ApplyGameplayEffect(ASC, ClassDefaultInfo.PrimaryAttributes, Level);
	ApplyGameplayEffect(ASC, CharacterClassInfo->SecondaryAttributes, Level);
	ApplyGameplayEffect(ASC, CharacterClassInfo->VitalAttributes, Level);
}

void USFAbilitySystemLibrary::GiveStartupAbilities(const UObject* WorldContextObject, UAbilitySystemComponent* ASC)
{
	ASFGameMode* SFGameMode = Cast<ASFGameMode>(UGameplayStatics::GetGameMode(WorldContextObject));
	if (SFGameMode == nullptr) return;

	UCharacterClassInfo* CharacterClassInfo = SFGameMode->CharacterClassInfo;
	for (TSubclassOf<UGameplayAbility> AbilityClass : CharacterClassInfo->CommonAbilities)
	{
		FGameplayAbilitySpec AbilitySpec = FGameplayAbilitySpec(AbilityClass, 1);
		ASC->GiveAbility(AbilitySpec);
	}
}

void USFAbilitySystemLibrary::ApplyGameplayEffect(UAbilitySystemComponent* ASC, TSubclassOf<UGameplayEffect> GameplayEffect, float Level)
{
	AActor* AvatarActor = ASC->GetAvatarActor();
	FGameplayEffectContextHandle AttributesContextHandle = ASC->MakeEffectContext();
	AttributesContextHandle.AddSourceObject(AvatarActor);
	const FGameplayEffectSpecHandle AttributesSpecHandle = ASC->MakeOutgoingSpec(GameplayEffect, Level, AttributesContextHandle);
	ASC->ApplyGameplayEffectSpecToSelf(*AttributesSpecHandle.Data.Get());
}
