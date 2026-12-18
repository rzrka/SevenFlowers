// Copyright QueueBitGames


#include "Characters/SFCharacter.h"
#include "AbilitySystemComponent.h"
#include "Characters/AbilitySystem/SFAbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "SevenFlower/SevenFlower.h"

ASFCharacter::ASFCharacter()
{	
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetCapsuleComponent()->SetGenerateOverlapEvents(false);
	GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Projectile, ECR_Overlap);
	GetMesh()->SetGenerateOverlapEvents(true);
	
	Weapon = CreateDefaultSubobject<USkeletalMeshComponent>("Weapon");
	Weapon->SetupAttachment(GetMesh(), FName("WeaponHandSocket"));
	Weapon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

UAbilitySystemComponent* ASFCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}


UAnimMontage* ASFCharacter::GetHitReactMontage_Implementation()
{
	return HitReactMontage;
}

void ASFCharacter::Die()
{
	HandleDeath();
}


void ASFCharacter::HandleDeath_Implementation()
{
	Weapon->DetachFromComponent(FDetachmentTransformRules(EDetachmentRule::KeepWorld, true));
	Weapon->SetSimulatePhysics(true);
	Weapon->SetEnableGravity(true);
	Weapon->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);

	GetMesh()->SetSimulatePhysics(true);
	GetMesh()->SetEnableGravity(true);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
	GetMesh()->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Dissolve();
	
}

void ASFCharacter::BeginPlay()
{
	Super::BeginPlay();
	
}

FVector ASFCharacter::GetCombatSocketLocation()
{
	check(Weapon);
	return Weapon->GetSocketLocation(WeaponTipSocketName);
}
 
void ASFCharacter::InitAbilityActorInfo()
{
}



void ASFCharacter::ApplyEffectToSelf(const TSubclassOf<UGameplayEffect>& GameplayEffectClass, const float Level = 1.f) const
{
	check(IsValid(GetAbilitySystemComponent()));
	check(GameplayEffectClass);
	FGameplayEffectContextHandle ContextHandle = GetAbilitySystemComponent()->MakeEffectContext();
	ContextHandle.AddSourceObject(this);
	const FGameplayEffectSpecHandle SpecHandle = GetAbilitySystemComponent()->MakeOutgoingSpec(GameplayEffectClass, Level, ContextHandle);
	GetAbilitySystemComponent()->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), GetAbilitySystemComponent());
}

void ASFCharacter::InitializeDefaultAttributes() const
{
	ApplyEffectToSelf(DefaultPrimaryAttributes);
	ApplyEffectToSelf(DefaultSecondaryAttributes);
	ApplyEffectToSelf(DefaultVitalAttributes);
}

void ASFCharacter::Dissolve()
{
	if (!IsValid(DissolveMaterial)) 
		return;
	
	
	TArray<UMaterialInstanceDynamic*> CharacterDynamicMatsIns = CreateDynamicsMaterials(GetMesh());
	TArray<UMaterialInstanceDynamic*> WeaponDynamicMatsIns = CreateDynamicsMaterials(Weapon);
	
	StartDissolveTimeline(CharacterDynamicMatsIns);
	StartWeaponDissolveTimeline(WeaponDynamicMatsIns);
}

TArray<UMaterialInstanceDynamic*> ASFCharacter::CreateDynamicsMaterials(
	USkeletalMeshComponent* MeshComponent)
{
	TArray<TObjectPtr<UMaterialInstanceDynamic>> DynamicMaterialsInstance;
	for (int32 Index = 0; Index < MeshComponent->GetNumMaterials(); ++Index)
	{
		UMaterialInterface* Material = MeshComponent->GetMaterial(Index);
		
		UTexture* Albedo = nullptr;
		UTexture* Normal = nullptr;
		UTexture* Gloss = nullptr;
		UTexture* Illum = nullptr;
		UTexture* Metalness = nullptr;
		
		
		Material->GetTextureParameterValue(
			FMaterialParameterInfo(FName("Albedo")),
			Albedo
		);
		Material->GetTextureParameterValue(
			FMaterialParameterInfo(FName("Normal")),
			Normal
		);
		Material->GetTextureParameterValue(
			FMaterialParameterInfo(FName("Gloss")),
			Gloss
		);
		Material->GetTextureParameterValue(
			FMaterialParameterInfo(FName("Illum")),
			Illum
		);
		Material->GetTextureParameterValue(
			FMaterialParameterInfo(FName("Metalness")),
			Metalness
		);
		
		if (!Albedo or !Normal or !Gloss or !Illum or !Metalness) 
			continue;
		
		UMaterialInstanceDynamic* DynamicMatInst = UMaterialInstanceDynamic::Create(DissolveMaterial, this);
		DynamicMatInst->SetTextureParameterValue(FName("Albedo"), Albedo);
		DynamicMatInst->SetTextureParameterValue(FName("Normal"), Normal);
		DynamicMatInst->SetTextureParameterValue(FName("Gloss"), Gloss);
		DynamicMatInst->SetTextureParameterValue(FName("Illum"), Illum);
		DynamicMatInst->SetTextureParameterValue(FName("Metalness"), Metalness);
		
		MeshComponent->SetMaterial(Index, DynamicMatInst);
		DynamicMaterialsInstance.Add(DynamicMatInst);
	}
	
	return DynamicMaterialsInstance;
}

void ASFCharacter::InitCharacterAbilities()
{
	// Инициализировать доступные спосоности персонажа
	USFAbilitySystemComponent* SFASC = CastChecked<USFAbilitySystemComponent>(AbilitySystemComponent);
	if (!HasAuthority()) return;

	SFASC->AddCharacterAbilities(StartupAbilities);
}

