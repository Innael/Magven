// Magventures Game by Bolshakov Sergey.  All RightsReserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MyGameTypes.h"
#include "CHEnemyCharacter.generated.h"

class UBehaviorTree;
class AP_Character;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnStatusChangedSignature);


UCLASS()

class MAGVENTURES_API ACHEnemyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	ACHEnemyCharacter();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	FText GetStatusEffectDisplayName(EStatusEffectType EffectType);


public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(BlueprintAssignable, Category = "Combat | Events")
	FOnStatusChangedSignature OnStatusChanged;	

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "AI")
	UBehaviorTree* BehaviorTreeAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Name")
	FString Name;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Enemy Info")
	int32 EnemyGroupID;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Magic")
	TArray<class USpellDataAsset*> KnownSpells;

	UPROPERTY(BlueprintReadWrite)
	AP_Character* CurrentTarget;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target")
	ACHEnemyCharacter* ChosenAlly = nullptr;

	UPROPERTY(BlueprintReadWrite, Category = "Status Effects")
	TArray<FActiveStatusEffect> ActiveStatusEffects;

	UPROPERTY(BlueprintReadWrite, Category = "Status Effects")
	TArray<FActiveStatusEffect> ActivePositiveEffects;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attributes | Base")
	FCombatResistances BaseResistances;

	/** Текущие резисты с учетом наложенных баффов/дебаффов (именно они участвуют в формуле урона) */
	UPROPERTY(BlueprintReadOnly, Category = "Attributes | Current")
	FCombatResistances CurrentResistances;

	UPROPERTY(BlueprintReadOnly, Category = "Immunity")
	FCombatImmunity StatusImmunity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Planned Action")
	FVector PlannedRadialCenter;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Planned Action")
	FRotator PlannedSectorDirection;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Class")
	bool ArcherClass = false;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Class")
	bool MageClass = false;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Weapon")
	bool HaveLongWeapon = false;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Health")
	bool Live = true;

	UPROPERTY(BlueprintReadWrite)
	bool InBattle = false;

	UPROPERTY(BlueprintReadWrite)
	bool AlreadyMove = false;

	UPROPERTY(BlueprintReadWrite)
	bool CanAttack = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Magic")
	bool CanCast = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status")
	bool Unconscious = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turn")
	bool MyTurn = false;

	UPROPERTY(BlueprintReadWrite)
	bool NeedMove = false;

	UPROPERTY(BlueprintReadWrite)
	bool NeedShoot = false;

	UPROPERTY(BlueprintReadWrite)
	bool NeedCastAttackSpell = false;

	UPROPERTY(BlueprintReadWrite)
	bool MoveEnd = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status")
	bool CanAct = true;

	UPROPERTY(BlueprintReadWrite)
	int32 ShotResult = 2;

	UPROPERTY(BlueprintReadWrite)
	int32 CastingSpellIndx = 0;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	float MaxHealth = 100.0f;

	float Health = MaxHealth;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Initiative")
	int32 Initiative = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Initiative")
	int32 CurrentInitiative = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	int32 BaseAttack = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	float CurrentAttack = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	int32 BaseRangeAttack = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	float CurrentRangeAttack = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	EDamageType MeleeDamageType = EDamageType::Physical;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	EDamageType RangeDamageType = EDamageType::Physical;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	float CurrentDamage = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	float DamageModifier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Range Damage")
	float CurrentRangeDamage = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Range Damage")
	float RangeDamageModifier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Range Damage")
	float MaxRangeAttackDistance = 20000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	float DamageVariation = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Defence")
	int32 BaseDefence = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Defence")
	float CurrentDefence = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat | Stats")
	float MaxStamina = 100.0f;

	UPROPERTY(BlueprintReadWrite)
	float CurrentStamina = MaxStamina;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat | Stats")
	float MaxMana = 100.0f;

	UPROPERTY(BlueprintReadWrite)
	float CurrentMana = MaxMana;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat | Stats")
	int32 BaseSpellLevel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat | Stats")
	int32 CastingSpellLevel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat | Stats")
	float MaxMovementPoints = 100.0f;

	UPROPERTY(BlueprintReadWrite)
	float CurrentMovementPoints = MaxMovementPoints;	

	UFUNCTION(BlueprintCallable, Category = "Health")
	void ChangeHealth(float NewHealth);

	UFUNCTION(BlueprintCallable, Category = "Stamina")
	void ChangeStamina(float NewStamina);

	UFUNCTION(BlueprintCallable, Category = "Mana")
	void ChangeMana(float NewMana);

	UFUNCTION(BlueprintCallable, Category = "Status")
	void CheckStatus();

	UFUNCTION(BlueprintCallable)
	bool CanSeeTarget(AActor* Target);

	float CalculateRandomizedDamage(float BaseDamage);

	UFUNCTION(BlueprintCallable, Category = "Defence")
	void RecalculateDefence();

	UFUNCTION(BlueprintCallable, Category = "Defence")
	void RecalculateAttack();

	UFUNCTION(BlueprintCallable, Category = "Initiative")
	void RecalculateInitiative();

	UFUNCTION(BlueprintCallable, Category = "Сombat Qualities")
	void UpdateCombatQualities();

	UFUNCTION(BlueprintCallable, Category = "TickStatusEffects")
	void TickStatusEffects();

	UFUNCTION(BlueprintCallable, Category = "BattleLog")
	void AppealToHUD(const FString& Entry);

	UFUNCTION(BlueprintCallable, Category = "Healing")
	void CureStatusEffect(EStatusEffectType EffectToCure, int32 CurePower, const FString& FormatedName);

	UFUNCTION(BlueprintCallable, Category = "Damage")
	int32 TakeDamage(int32 RawDamage, EDamageType DamageType, AP_Character* Attacker);

	UFUNCTION(BlueprintCallable, Category = "Damage")
	int32 CalculateSpellPower(int32 SpellLevel);

};
