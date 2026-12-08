#include "MyCharacter.h"
#include "Practice.h"
#include "MyAnimInstance.h"
#include "MyGameMode.h"
#include "MyProjectile.h"
#include "HealthComponent.h"
#include "MyGameState.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "DrawDebugHelpers.h"
#include "NiagaraFunctionLibrary.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "Net/UnrealNetwork.h"

AMyCharacter::AMyCharacter()
{
	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);
	GetCapsuleComponent()->SetCollisionProfileName(TEXT("MyCharacter"));

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);
	GetCharacterMovement()->JumpZVelocity = 500.0f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.0f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.0f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.0f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 0.0f;
	CameraBoom->SetRelativeLocation(FVector(0.0f, 0.0f, 70.0f));
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	GetMesh()->SetOwnerNoSee(true);

	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));
}

void AMyCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	MyAnim = Cast<UMyAnimInstance>(GetMesh()->GetAnimInstance());
	if (MyAnim == nullptr)
	{
		return;
	}

	MyAnim->OnMontageEnded.AddDynamic(this, &AMyCharacter::OnAttackMontageEnded);

	MyAnim->OnNextAttackCheck.AddLambda([this]()
	{
		bCanNextCombo = false;

		if (bIsComboInputOn)
		{
			AttackStartComboState();
			MyAnim->JumpToAttackMontageSection(CurrentCombo);
		}
	});

	MyAnim->OnAttackHitCheck.AddUObject(this, &AMyCharacter::AttackCheck);
}

void AMyCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}

	for (int32 Index = 0; Index < GetMesh()->GetNumMaterials(); ++Index)
	{
		UMaterialInstanceDynamic* FlashMaterial = GetMesh()->CreateDynamicMaterialInstance(Index);
		if (FlashMaterial != nullptr)
		{
			FlashMaterial->SetVectorParameterValue(TEXT("FlashColor"), FlashColor);
			FlashMaterials.Add(FlashMaterial);
		}
	}

	AMyGameMode* GameMode = Cast<AMyGameMode>(GetWorld()->GetAuthGameMode());
	if (GameMode != nullptr)
	{
		GameMode->RegisterCharacter(this);
	}

	HealthComponent->OnDeath.AddDynamic(this, &AMyCharacter::HandleDeath);
	HealthComponent->OnHealthChanged.AddDynamic(this, &AMyCharacter::HandleHitFlash);
	LastHealthPercent = HealthComponent->GetHealthPercent();

	PLOG(Warning, TEXT("[%s] %s"), GetNetModeText(GetNetMode()), *GetName());
}

void AMyCharacter::LogNetInfo()
{
	PLOG(Warning, TEXT("[%s] %s Local=%s Remote=%s Authority=%s LocallyControlled=%s"),
		GetNetModeText(GetNetMode()),
		*GetName(),
		*UEnum::GetValueAsString(GetLocalRole()),
		*UEnum::GetValueAsString(GetRemoteRole()),
		HasAuthority() ? TEXT("true") : TEXT("false"),
		IsLocallyControlled() ? TEXT("true") : TEXT("false"));
}

void AMyCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMyCharacter, Ammo);
	DOREPLIFETIME_CONDITION(AMyCharacter, bIsSprinting, COND_SkipOwner);
}

void AMyCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMyCharacter::Move);
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMyCharacter::Look);
		EnhancedInputComponent->BindAction(AttackAction, ETriggerEvent::Started, this, &AMyCharacter::Attack);
		EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Started, this, &AMyCharacter::Fire);
		EnhancedInputComponent->BindAction(UseAmmoAction, ETriggerEvent::Started, this, &AMyCharacter::UseAmmo);
		EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Started, this, &AMyCharacter::StartSprint);
		EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Completed, this, &AMyCharacter::StopSprint);
		EnhancedInputComponent->BindAction(DashAction, ETriggerEvent::Started, this, &AMyCharacter::Dash);
	}
}

void AMyCharacter::Move(const FInputActionValue& Value)
{
	FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		const FRotator Rotation = Controller->GetControlRotation();
		const FRotator YawRotation(0.0f, Rotation.Yaw, 0.0f);

		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void AMyCharacter::Look(const FInputActionValue& Value)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void AMyCharacter::Attack()
{
	ComboAttack();     // 1) 내 화면에서 바로 재생
	Server_Attack();   // 2) 서버에 알린다
}

void AMyCharacter::Server_Attack_Implementation()
{
	if (HealthComponent->IsDead())
	{
		return;
	}

	const AMyGameState* MyGameState = GetWorld()->GetGameState<AMyGameState>();
	if (MyGameState != nullptr && MyGameState->IsMatchOver())
	{
		return;
	}

	Multicast_Attack();
}

void AMyCharacter::Multicast_Attack_Implementation()
{
	if (IsLocallyControlled())
	{
		return;        // 입력한 컴퓨터는 1)에서 이미 재생했다
	}

	ComboAttack();
}

void AMyCharacter::ComboAttack()
{
	if (MyAnim == nullptr)
	{
		return;
	}

	if (bIsAttacking)
	{
		if (bCanNextCombo)
		{
			bIsComboInputOn = true;
		}
	}
	else
	{
		AttackStartComboState();
		MyAnim->PlayAttackMontage();
		MyAnim->JumpToAttackMontageSection(CurrentCombo);
		bIsAttacking = true;
	}
}

void AMyCharacter::OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	bIsAttacking = false;
	AttackEndComboState();
}

void AMyCharacter::AttackStartComboState()
{
	bCanNextCombo = true;
	bIsComboInputOn = false;
	CurrentCombo = FMath::Clamp(CurrentCombo + 1, 1, MaxCombo);
}

void AMyCharacter::AttackEndComboState()
{
	bIsComboInputOn = false;
	bCanNextCombo = false;
	CurrentCombo = 0;
}

void AMyCharacter::AttackCheck()
{
	if (!HasAuthority())
	{
		return;
	}

	FHitResult HitResult;
	FCollisionQueryParams Params(NAME_None, false, this);

	const FVector Start = GetActorLocation();
	const FVector End = Start + GetActorForwardVector() * AttackRange;

	const bool bResult = GetWorld()->SweepSingleByChannel(
		HitResult,
		Start,
		End,
		FQuat::Identity,
		ECC_Attack,
		FCollisionShape::MakeSphere(AttackRadius),
		Params);

#if ENABLE_DRAW_DEBUG
	const FVector TraceVec = GetActorForwardVector() * AttackRange;
	const FVector Center = Start + TraceVec * 0.5f;
	const float HalfHeight = AttackRange * 0.5f + AttackRadius;
	const FQuat CapsuleRot = FRotationMatrix::MakeFromZ(TraceVec).ToQuat();
	const FColor DrawColor = bResult ? FColor::Green : FColor::Red;
	const float DebugLifeTime = 2.0f;

	DrawDebugCapsule(GetWorld(), Center, HalfHeight, AttackRadius, CapsuleRot, DrawColor, false, DebugLifeTime);
#endif

	if (bResult && HitResult.GetActor() != nullptr)
	{
		UGameplayStatics::ApplyDamage(
			HitResult.GetActor(),
			50.0f,
			GetController(),
			this,
			UDamageType::StaticClass());
	}
}

FTransform AMyCharacter::GetMuzzleTransform() const
{
	FVector ViewLocation;
	FRotator ViewRotation;
	GetActorEyesViewPoint(ViewLocation, ViewRotation);

	if (GetController() != nullptr)
	{
		ViewRotation = GetController()->GetControlRotation();
	}

	return FTransform(ViewRotation, ViewLocation + ViewRotation.Vector() * 50.0f);
}

void AMyCharacter::Fire()
{
	Server_RequestFire();
}

bool AMyCharacter::CanFire() const
{
	if (HealthComponent->IsDead())
	{
		return false;
	}

	const AMyGameState* MyGameState = GetWorld()->GetGameState<AMyGameState>();
	if (MyGameState != nullptr && MyGameState->IsMatchOver())
	{
		return false;
	}

	return GetWorld()->GetTimeSeconds() - LastFireTime >= FireInterval;
}

void AMyCharacter::Server_RequestFire_Implementation()
{
	if (!CanFire())
	{
		return;
	}

	LastFireTime = GetWorld()->GetTimeSeconds();
	PLOG(Warning, TEXT("%s fire on %s"), *GetName(),
		GetNetMode() == NM_Client ? TEXT("Client") : TEXT("Server"));

	if (bUseHitscan)
	{
		FireHitscan();
	}
	else
	{
		FireProjectile();
	}
}

void AMyCharacter::FireHitscan()
{
	const FTransform Muzzle = GetMuzzleTransform();
	const FVector Start = Muzzle.GetLocation();
	const FVector End = Start + Muzzle.GetRotation().Vector() * FireRange;

	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Attack, Params);

#if ENABLE_DRAW_DEBUG
	DrawDebugLine(GetWorld(), Start, bHit ? Hit.ImpactPoint : End,
		bHit ? FColor::Green : FColor::Red, false, 1.0f);
#endif

	if (bHit && Hit.GetActor() != nullptr)
	{
		UGameplayStatics::ApplyDamage(Hit.GetActor(), FireDamage, GetController(), this, UDamageType::StaticClass());
	}

	Multicast_PlayFireFX(bHit, Hit.ImpactPoint, Hit.ImpactNormal);
}

void AMyCharacter::Multicast_PlayFireFX_Implementation(bool bHit, FVector ImpactPoint, FVector ImpactNormal)
{
	if (FireSound != nullptr)
	{
		UGameplayStatics::PlaySoundAtLocation(this, FireSound, GetActorLocation());
	}

	if (!bHit)
	{
		return;
	}

	if (ImpactSound != nullptr)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ImpactSound, ImpactPoint);
	}

	if (ImpactFX != nullptr)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(), ImpactFX, ImpactPoint, ImpactNormal.Rotation());
	}
}

void AMyCharacter::FireProjectile()
{
	if (ProjectileClass == nullptr)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = this;

	GetWorld()->SpawnActor<AMyProjectile>(ProjectileClass, GetMuzzleTransform(), SpawnParams);
	Multicast_PlayFireFX(false, FVector::ZeroVector, FVector::ZeroVector);
}

void AMyCharacter::HandleDeath(AController* Killer)
{
	OnCharacterDead.Broadcast(Killer);

	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (PlayerController != nullptr)
	{
		GetCharacterMovement()->DisableMovement();
		DisableInput(PlayerController);

		AMyGameMode* GameMode = Cast<AMyGameMode>(GetWorld()->GetAuthGameMode());
		if (GameMode != nullptr)
		{
			GameMode->HandlePlayerDefeated(PlayerController);
		}
		return;
	}

	Destroy();
}

void AMyCharacter::HandleHitFlash(float Current, float Max)
{
	const float NewPercent = Current / Max;
	if (NewPercent < LastHealthPercent)
	{
		StartHitFlash();
	}
	LastHealthPercent = NewPercent;
}

static constexpr float FlashInterval = 0.02f;

void AMyCharacter::StartHitFlash()
{
	SetFlashAmount(1.0f);
	GetWorldTimerManager().SetTimer(FlashTimerHandle, this, &AMyCharacter::UpdateHitFlash, FlashInterval, true);
}

void AMyCharacter::UpdateHitFlash()
{
	SetFlashAmount(FlashAmount - FlashInterval / FlashDuration);

	if (FlashAmount <= 0.0f)
	{
		GetWorldTimerManager().ClearTimer(FlashTimerHandle);
	}
}

void AMyCharacter::SetFlashAmount(float NewAmount)
{
	FlashAmount = FMath::Clamp(NewAmount, 0.0f, 1.0f);

	for (UMaterialInstanceDynamic* FlashMaterial : FlashMaterials)
	{
		FlashMaterial->SetScalarParameterValue(TEXT("FlashAmount"), FlashAmount);
	}
}

void AMyCharacter::MoveToPoint(const FVector& Destination)
{
	UAIBlueprintHelperLibrary::SimpleMoveToLocation(GetController(), Destination);
}

float AMyCharacter::GetPathLengthTo(const FVector& Destination)
{
	UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(
		this, GetActorLocation(), Destination);

	if (Path != nullptr && Path->IsValid())
	{
		return Path->GetPathLength();
	}

	return -1.0f;
}

void AMyCharacter::UseAmmo()
{
	PLOG(Warning, TEXT("[%s] Ammo = %d"), GetNetModeText(GetNetMode()), Ammo);
	Server_UseAmmo();
}

void AMyCharacter::Server_UseAmmo_Implementation()
{
	if (Ammo <= 0)
	{
		Client_OutOfAmmo();
		return;
	}

	Ammo--;
	PLOG(Warning, TEXT("[%s] Ammo = %d"), GetNetModeText(GetNetMode()), Ammo);
	Multicast_AmmoUsed();
}

void AMyCharacter::Multicast_AmmoUsed_Implementation()
{
	PLOG(Warning, TEXT("[%s] %s"), GetNetModeText(GetNetMode()), *GetName());
}

void AMyCharacter::Client_OutOfAmmo_Implementation()
{
	PLOG(Warning, TEXT("[%s] Out of ammo"), GetNetModeText(GetNetMode()));
}

void AMyCharacter::StartSprint()
{
	bIsSprinting = true;
	ApplySprintSpeed();
	Server_SetSprinting(true);
}

void AMyCharacter::StopSprint()
{
	bIsSprinting = false;
	ApplySprintSpeed();
	Server_SetSprinting(false);
}

void AMyCharacter::Server_SetSprinting_Implementation(bool bNewSprinting)
{
	bIsSprinting = bNewSprinting;
	ApplySprintSpeed();
}

void AMyCharacter::OnRep_IsSprinting()
{
	ApplySprintSpeed();
}

void AMyCharacter::ApplySprintSpeed()
{
	GetCharacterMovement()->MaxWalkSpeed = bIsSprinting ? SprintSpeed : WalkSpeed;
	PLOG(Warning, TEXT("%s Role=%s MaxWalkSpeed=%.0f"),
		*GetName(), *UEnum::GetValueAsString(GetLocalRole()), GetCharacterMovement()->MaxWalkSpeed);
}

void AMyCharacter::Dash()
{
	Server_Dash();
}

bool AMyCharacter::CanDash() const
{
	if (HealthComponent != nullptr && HealthComponent->IsDead())
	{
		return false;
	}

	return GetWorld()->GetTimeSeconds() - LastDashTime >= DashInterval;
}

void AMyCharacter::Server_Dash_Implementation()
{
	if (!CanDash())
	{
		return;
	}

	LastDashTime = GetWorld()->GetTimeSeconds();
	LaunchCharacter(GetActorForwardVector() * DashPower, true, false);
	PLOG(Warning, TEXT("%s Role=%s Dash"), *GetName(), *UEnum::GetValueAsString(GetLocalRole()));
}
