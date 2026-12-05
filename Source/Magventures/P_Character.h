// Magventures Game by Bolshakov Sergey.  All RightsReserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "AttributeComponent.h"
#include "UObject/NameTypes.h"
#include "ItemData.h"
#include "SpellDataAsset.h"
#include "CHEnemyCharacter.h"
#include "P_Character.generated.h"

class UPartyBuffComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FStaminaChanged, float, CurrentStamina);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHealthChanged, float, CurrentHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FManaChanged, float, CurrentMana);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FStatusChanged, int32, Position);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FEquipStatsChanged);


UCLASS()
class MAGVENTURES_API AP_Character : public APawn
{
	GENERATED_BODY()

public:
	// Sets default values for this pawn's properties
	AP_Character();

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FStaminaChanged StaminaChanged;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FStaminaChanged StaminaChangedToUI;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FHealthChanged HealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FHealthChanged HealthChangedToUI;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FManaChanged ManaChanged;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FManaChanged ManaChangedToUI;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FStatusChanged DebaffStatusChangedToUI;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FEquipStatsChanged EquipStatsChanged;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FEquipStatsChanged AmmunitionDecreased;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FEquipStatsChanged ThrowingWeaponDecreased;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UAttributeComponent* CharAttribute;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ACHEnemyCharacter* ChosenEnemy = nullptr;

	/** Центр взрыва (для радиальных заклинаний типа Огненного шара) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Planned Action")
	FVector PlannedRadialCenter;

	/** Направление конуса (для секторных заклинаний) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Planned Action")
	FRotator PlannedSectorDirection;

	UPROPERTY(BlueprintReadWrite, Category = "Status Effects")
	TArray<FActiveStatusEffect> ActiveStatusEffects;

	UPROPERTY(BlueprintReadWrite, Category = "Status Effects")
	TArray<FActiveStatusEffect> ActivePositiveEffects;	

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attributes | Base")
	FCombatResistances BaseResistances;

	UPROPERTY(BlueprintReadOnly, Category = "Attributes | Current")
	FCombatResistances CurrentResistances;

	UPROPERTY(BlueprintReadOnly, Category = "Immunity")
	FCombatImmunity StatusImmunity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	UWeaponData* MeleeWeapon = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	UWeaponData* SecondMeleeWeapon = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	UWeaponData* RangedWeapon = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	UAmmunition* Quiver = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	UWeaponData* ThrowingWeapon = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Armor")
	UArmorData* Mail = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Armor")
	UArmorData* Helm = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Armor")
	UArmorData* Gauntlets = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Armor")
	UArmorData* Boots = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Armor")
	UArmorData* Shield = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Planned Action")
	FSpellData PlannedSpellData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Planned Action")
	int32 PlannedSpellPowerLevel = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	int32 CharacterLevel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Name")
	FString Name;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Existed")
	bool Char_Exist = false;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Health")
	bool Live = true;
		
	UPROPERTY(BlueprintReadWrite)
	bool CanAct = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status")
	bool Unconscious = false;

	UPROPERTY(BlueprintReadWrite)
	bool AlreadyMove = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	bool HaveRangedWeapon = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shoot")
	bool CanShoot = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shoot")
	bool CanThrow = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Magic")
	bool CanCast = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Defence")
	int32 BaseDefence = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	int32 BaseAttack = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	int32 BaseRangedAttack = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	int32 BaseThrowingAttack = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	float CurrentAttack = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	float CurrentSecondWeaponAttack = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ammunition")
	int32 AmmunitionCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ammunition")
	int32 ThrowingWeaponCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	float CurrentRangeAttack = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	float CurrentThrowAttack = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	float CurrentMinRangeDamage = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	float CurrentMaxRangeDamage = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	float CurrentMinThrowDamage = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	float CurrentMaxThrowDamage = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	float CurrentMinDamage = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	float CurrentMaxDamage = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	float CurrentMinSWDamage = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	float CurrentMaxSWDamage = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Defence")
	float CurrentDefence = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weight")
	float CarryingModifier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat | Stats")
	float MaxStamina = 100;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Formation")
	int32 Formation = 1; // Положение персонажа в боевом построении отряда.

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Position")
	int32 Position = 1;  // Положение персонажа на панели интерфейса. 

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Action")
	int32 PlayerActionTypeInd = 1;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Action")
	int32 PlayerMenuChoiceInd = 0;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Melee | Weapon | Range")
	int32 PlayerMeleeRangeType = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target")
	int32 ChosenGroup = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target")	
	AP_Character* ChosenAlly = nullptr;

	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target")
	int32 ChosenAllyIndx = 0;
	

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;	

	UPROPERTY()
	UPartyBuffComponent* PartyBuffs = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	float MaxHealth = 100.0f;

	float Health = 100.0f;	

	UPROPERTY(BlueprintReadWrite)
	float CurrentStamina = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mana")
	float MaxMana = 50;

	UPROPERTY(BlueprintReadWrite)
	float CurrentMana = 50;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weight")
	float EquipmentWeight = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weight")
	float InventoryWeight = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weight")
	float SharedWeight = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weight")
	float TotalWeight = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Initiative")
	int32 Initiative = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Initiative")
	int32 CurrentInitiative = 5;
	
	FText GetStatusEffectDisplayName(EStatusEffectType EffectType);

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	// Сеттер, который вызывается один раз при добавлении персонажа в отряд
	UFUNCTION(BlueprintCallable)
	void SetPartyBuffSource(UPartyBuffComponent* InBuffComponent) { PartyBuffs = InBuffComponent; }

	FString GetName(){ return Name;
	}

	int32 GetCurrentInitiative() { return CurrentInitiative;
	}

	float GetCurrentMana() { return CurrentMana;
	}

	UFUNCTION(BlueprintCallable, Category = "Health")
	void ChangeHealth(float NewHealth);

	UFUNCTION(BlueprintCallable, Category = "Stamina")
	void ChangeStamina(float NewStamina);

	UFUNCTION(BlueprintCallable, Category = "Mana")
	void ChangeMana(float NewMana);
	
	UFUNCTION(BlueprintCallable, Category = "Сombat Qualities")
	void UpdateCombatQualities();

	UFUNCTION(BlueprintCallable)
	bool CheckCanShoot();

	UFUNCTION(BlueprintCallable)
	bool CheckCanThrow();

	UFUNCTION(BlueprintCallable, Category = "Damage")
	void RecalculateDamage();

	UFUNCTION(BlueprintCallable, Category = "Defence")
	void RecalculateDefence();

	UFUNCTION(BlueprintCallable, Category = "Defence")
	void RecalculateAttack();
		
	UFUNCTION(BlueprintCallable, Category = "Defence")
	void RecalculateResistance();

	UFUNCTION(BlueprintCallable, Category = "Initiative")
	void RecalculateInitiative();

	UFUNCTION(BlueprintCallable, Category = "Weight")
	void RecalculateWeight(float PersonalInventoryWeight, float ShrdWeight);

	UFUNCTION(BlueprintCallable, Category = "Weight")
	float GetMaxCarryingCapacity();

	UFUNCTION(BlueprintCallable, Category = "Ammunition")
	void SubtractAmmunition();

	UFUNCTION(BlueprintCallable, Category = "Ammunition")
	void SubtractThrowingWeapon();

	UFUNCTION(BlueprintCallable, Category = "Healing")
	void CureStatusEffect(EStatusEffectType EffectToCure, int32 CurePower, const FString& FormatedName);

	void AppealToHUD(const FString& Entry);

	UFUNCTION(BlueprintCallable, Category = "Damage")
	int32 TakeDamage(int32 RawDamage, EDamageType DamageType, ACHEnemyCharacter* Attacker);

	UFUNCTION(BlueprintCallable, Category = "TickStatusEffects")
	void TickStatusEffects();

};



