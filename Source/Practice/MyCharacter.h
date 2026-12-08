#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "MyCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;
class UMaterialInstanceDynamic;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnCharacterDeadDelegate, AController* /*Killer*/);

UCLASS(config=Game)
class PRACTICE_API AMyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AMyCharacter();

	virtual void PostInitializeComponents() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	class UHealthComponent* GetHealthComponent() const { return HealthComponent; }

	FOnCharacterDeadDelegate OnCharacterDead;

	UFUNCTION(BlueprintCallable, Category = Navigation)
	void MoveToPoint(const FVector& Destination);

	UFUNCTION(BlueprintCallable, Category = Navigation)
	float GetPathLengthTo(const FVector& Destination);

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void Attack();
	void Fire();
	void FireHitscan();
	void FireProjectile();
	FTransform GetMuzzleTransform() const;

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputMappingContext* DefaultMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* JumpAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* LookAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* AttackAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* FireAction;

	UFUNCTION()
	void OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	void AttackStartComboState();
	void AttackEndComboState();
	void AttackCheck();

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = Attack, meta = (AllowPrivateAccess = "true"))
	bool bIsAttacking = false;

	bool bCanNextCombo = false;
	bool bIsComboInputOn = false;
	int32 CurrentCombo = 0;
	int32 MaxCombo = 4;

	UPROPERTY()
	class UMyAnimInstance* MyAnim;

	UPROPERTY(EditAnywhere, Category = Attack)
	float AttackRange = 200.0f;

	UPROPERTY(EditAnywhere, Category = Attack)
	float AttackRadius = 50.0f;

	UPROPERTY(EditAnywhere, Category = Attack)
	float FireRange = 10000.0f;

	UPROPERTY(EditAnywhere, Category = Attack)
	float FireDamage = 20.0f;

	UPROPERTY(EditAnywhere, Category = Attack)
	TSubclassOf<class AMyProjectile> ProjectileClass;

	UPROPERTY(EditAnywhere, Category = Attack)
	bool bUseHitscan = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Stat, meta = (AllowPrivateAccess = "true"))
	class UHealthComponent* HealthComponent;

	UFUNCTION()
	void HandleDeath(AController* Killer);

	UFUNCTION()
	void HandleHitFlash(float Current, float Max);

	float LastHealthPercent = 1.0f;

	void StartHitFlash();
	void UpdateHitFlash();
	void SetFlashAmount(float NewAmount);

	UPROPERTY()
	TArray<UMaterialInstanceDynamic*> FlashMaterials;

	UPROPERTY(EditAnywhere, Category = HitFlash, meta = (AllowPrivateAccess = "true"))
	FLinearColor FlashColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, Category = HitFlash, meta = (AllowPrivateAccess = "true"))
	float FlashDuration = 0.2f;

	float FlashAmount = 0.0f;
	FTimerHandle FlashTimerHandle;

	UPROPERTY(EditAnywhere, Category = Feedback)
	class USoundBase* FireSound;

	UPROPERTY(EditAnywhere, Category = Feedback)
	class USoundBase* ImpactSound;

	UPROPERTY(EditAnywhere, Category = Feedback)
	class UNiagaraSystem* ImpactFX;

	UPROPERTY(Replicated)
	int32 Ammo = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* UseAmmoAction;

	void UseAmmo();

	UFUNCTION(Server, Reliable)
	void Server_UseAmmo();

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_AmmoUsed();

	UFUNCTION(Client, Reliable)
	void Client_OutOfAmmo();

	UFUNCTION(Server, Reliable)
	void Server_RequestFire();

	bool CanFire() const;

	UPROPERTY(EditAnywhere, Category = Attack)
	float FireInterval = 0.2f;

	float LastFireTime = -100.0f;

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_PlayFireFX(bool bHit, FVector ImpactPoint, FVector ImpactNormal);

	void ComboAttack();

	void LogNetInfo();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* SprintAction;

	void StartSprint();
	void StopSprint();

	UPROPERTY(EditAnywhere, Category = Movement)
	float WalkSpeed = 500.0f;

	UPROPERTY(EditAnywhere, Category = Movement)
	float SprintSpeed = 900.0f;

	UFUNCTION(Server, Reliable)
	void Server_SetSprinting(bool bNewSprinting);

	UFUNCTION()
	void OnRep_IsSprinting();

	void ApplySprintSpeed();

	UPROPERTY(ReplicatedUsing = OnRep_IsSprinting)
	bool bIsSprinting = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* DashAction;

	void Dash();

	UFUNCTION(Server, Reliable)
	void Server_Dash();

	bool CanDash() const;

	UPROPERTY(EditAnywhere, Category = Movement)
	float DashPower = 1500.0f;

	UPROPERTY(EditAnywhere, Category = Movement)
	float DashInterval = 1.0f;

	float LastDashTime = -100.0f;

	UFUNCTION(Server, Reliable)
	void Server_Attack();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_Attack();
};
