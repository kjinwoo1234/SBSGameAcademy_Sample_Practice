#include "HealthComponent.h"
#include "Net/UnrealNetwork.h"
#include "Practice.h"

UHealthComponent::UHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UHealthComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UHealthComponent, CurrentHealth);
}

void UHealthComponent::OnRep_CurrentHealth()
{
	PLOG(Warning, TEXT("%s OnRep Health = %.0f"), *GetOwner()->GetName(), CurrentHealth);
	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
}

void UHealthComponent::BeginPlay()
{
	Super::BeginPlay();

	AActor* Owner = GetOwner();
	if (Owner == nullptr || !Owner->HasAuthority())
	{
		return;
	}

	CurrentHealth = MaxHealth;
	Owner->OnTakeAnyDamage.AddDynamic(this, &UHealthComponent::HandleTakeAnyDamage);
}

void UHealthComponent::HandleTakeAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
	AController* InstigatedBy, AActor* DamageCauser)
{
	ReduceHealth(Damage, InstigatedBy);
}

void UHealthComponent::ReduceHealth(float Amount, AController* DamageInstigator)
{
	if (!GetOwner()->HasAuthority())
	{
		return;
	}

	if (Amount <= 0.0f || IsDead())
	{
		return;
	}

	CurrentHealth = FMath::Clamp(CurrentHealth - Amount, 0.0f, MaxHealth);
	PLOG(Warning, TEXT("%s Server Health = %.0f"), *GetOwner()->GetName(), CurrentHealth);
	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);

	if (IsDead())
	{
		OnDeath.Broadcast(DamageInstigator);
	}
}

void UHealthComponent::Heal(float Amount)
{
	if (!GetOwner()->HasAuthority())
	{
		return;
	}

	if (Amount <= 0.0f || IsDead())
	{
		return;
	}

	CurrentHealth = FMath::Clamp(CurrentHealth + Amount, 0.0f, MaxHealth);
	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
}
