#include "DamageVolume.h"
#include "Components/BoxComponent.h"
#include "HealthComponent.h"
#include "Kismet/GameplayStatics.h"

ADamageVolume::ADamageVolume()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetBoxExtent(FVector(100.0f, 100.0f, 50.0f));
	Box->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Box->SetCollisionResponseToAllChannels(ECR_Overlap);
	RootComponent = Box;
}

void ADamageVolume::BeginPlay()
{
	Super::BeginPlay();
	Box->OnComponentBeginOverlap.AddDynamic(this, &ADamageVolume::OnBeginOverlap);
}

void ADamageVolume::OnBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority() || OtherActor == nullptr)
	{
		return;
	}

	if (bIsHeal)
	{
		UHealthComponent* Health = OtherActor->FindComponentByClass<UHealthComponent>();
		if (Health != nullptr && !Health->IsDead() && Health->GetHealthPercent() < 1.0f)
		{
			Health->Heal(Amount);
			Destroy();
		}
	}
	else
	{
		UGameplayStatics::ApplyDamage(OtherActor, Amount, nullptr, this, UDamageType::StaticClass());
	}
}
