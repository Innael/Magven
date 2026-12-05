// Magventures Game by Bolshakov Sergey.  All RightsReserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Actor.h"
#include "GenericPlatform/GenericPlatformMath.h"
#include "BattleSystem.generated.h"

class AP_Character;
class ACHEnemyCharacter;
class UCombatCharacterWrapper;
class AMagventure_HUD;
class UPartyBuffComponent;

UENUM(BlueprintType)
enum class EFormationSide : uint8
{
	Front UMETA(DisplayName = "Front"),
	Back UMETA(DisplayName = "Back"),
	Left UMETA(DisplayName = "Left"),
	Right UMETA(DisplayName = "Right")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FCharacterChangeTarget);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlayerRadialMagicAttack, AActor*, Caster);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCombatActionRequested, int32, SlotIndex, int32, CharIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPlayerShootSignature, int32, ActionCode, AActor*, TargetEnemy);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnGroupMagicAttack, const TArray<ACHEnemyCharacter*>&, TargetEnemies, AP_Character*, Caster);

UCLASS(Blueprintable)
class MAGVENTURES_API UBattleSystem : public UObject
{
	GENERATED_BODY()
	
	public:
	// Конструктор
	UBattleSystem();	

	UPROPERTY(BlueprintAssignable, Category = "Combat | Events")
	FCharacterChangeTarget CharacterTargetChanged;

	UPROPERTY(BlueprintAssignable, Category = "Combat | Events")
	FCharacterChangeTarget CharacterActionChanged;

	UPROPERTY(BlueprintAssignable, Category = "Combat | Events")
	FOnPlayerShootSignature OnPlayerShoot;

	UPROPERTY(BlueprintAssignable, Category = "Combat | Events")
	FOnPlayerShootSignature OnPlayerThrow;

	UPROPERTY(BlueprintAssignable, Category = "Combat | Events")
	FOnPlayerShootSignature OnPlayerAttack;

	UPROPERTY(BlueprintAssignable, Category = "Combat | Events")
	FOnPlayerShootSignature OnPlayerSecondWeaponAttack;

	UPROPERTY(BlueprintAssignable, Category = "Combat | Events")
	FOnPlayerRadialMagicAttack OnPlayerSingleAllyMagic;

	UPROPERTY(BlueprintAssignable, Category = "Combat | Events")
	FOnPlayerRadialMagicAttack OnPlayerAllAllyMagic;

	UPROPERTY(BlueprintAssignable, Category = "Combat | Events")
	FOnPlayerShootSignature OnPlayerMagicAttack;

	UPROPERTY(BlueprintAssignable, Category = "Combat | Events")
	FOnPlayerRadialMagicAttack OnPlayerRadialMagicAttack;

	UPROPERTY(BlueprintAssignable, Category = "Combat | Events")
	FOnPlayerRadialMagicAttack OnPlayerConeSectorlMagicAttack;

	UPROPERTY(BlueprintAssignable, Category = "Combat | Delegates")
	FOnGroupMagicAttack OnGroupMagicAttack;

	UPROPERTY(BlueprintAssignable, Category = "Combat | Delegates")
	FOnGroupMagicAttack OnAllEnemiesMagicAttack;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnCombatActionRequested OnActionRequested;

	// Пример функции для начала боя
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void StartBattle(TArray<AP_Character*> PC_Arr);

	// Пример функции для завершения боя
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void EndBattle();

	UFUNCTION(BlueprintCallable, Category = "Battle")
	void FindEnemiesInRange(float Radius);

	UFUNCTION(BlueprintCallable, Category = "Battle")
	void ExecuteNextFighterTurn();

	UFUNCTION(BlueprintCallable, Category = "Battle")
	void NextFighterTurn();

	UFUNCTION(BlueprintCallable)
	void SetPartyBuffSource(UPartyBuffComponent* InBuffComponent) { PartyBuffs = InBuffComponent; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	// Переменные для хранения состояния боя
	bool BattleGoing = false;

	UPROPERTY(BlueprintReadWrite)
	bool TurnNowOn = false;

	bool EndBattleTurn = false;


	bool FormationCentre = false;

	bool FormationFront = false;

	bool FormationLeft = false;

	bool FormationRight = false;

	bool FormationRear = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ThrowingMaxDistance = 1500;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FText ActionItemName;

	UFUNCTION(BlueprintCallable, Category = "Combat | Formation")
	void SavePlayerDirection(FRotator NewRotation);
	
	UFUNCTION(BlueprintCallable, Category = "Combat | Tactics")
	bool IsInEnemyBackSemicircle(const ACHEnemyCharacter* Enemy);

	UFUNCTION(BlueprintCallable, Category = "Combat | Tactics")
	void StartTurn();

	UFUNCTION(BlueprintCallable, Category = "Combat | Math")
	int32 GetRandomCombatValue(int32 MaxValue);

	/** Пытается наложить эффекты заклинания игрока на противника */
	UFUNCTION(BlueprintCallable, Category = "Combat | Status Effects")
	void TryApplySpellEffectsToEnemy(const FSpellData& SpellData, int32 PowerLevel, ACHEnemyCharacter* TargetEnemy, AP_Character* Caster);

	/** Пытается наложить эффекты заклинания противника на персонажа игрока */
	UFUNCTION(BlueprintCallable, Category = "Combat | Status Effects")
	void TryApplySpellEffectsToPlayer(const FSpellData& SpellData, int32 PowerLevel, AP_Character* TargetPlayer, ACHEnemyCharacter* Caster);

private:
	UPROPERTY()
	TArray<ACHEnemyCharacter*> FoundEnemies;
	

protected:

	UPROPERTY()
	AMagventure_HUD* HUD;

	UPROPERTY()
	TArray<UCombatCharacterWrapper*> Fighters;

	UPROPERTY()
	TArray<UCombatCharacterWrapper*> CharactersPawns;

	UPROPERTY(BlueprintReadWrite, Category = "Combat | Formation")
	FRotator SavedPlayerRotation;

	UPROPERTY()
	UPartyBuffComponent* PartyBuffs = nullptr;

	UFUNCTION(BlueprintCallable, Category = "Combat | Tactics")
	EFormationSide GetEnemyRelativePosition(const ACHEnemyCharacter* Enemy);

	UFUNCTION(BlueprintCallable)
	void EnemyUnconsciousMessage(const ACHEnemyCharacter* Enemy);

	UPROPERTY()
	int32 Dice = 1;

	UPROPERTY()
	int32 RoundNumber = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Combat | Tactics")
	float AttackRange = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat | Stamina")
	float AttackStaminaCost = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat | Stamina")
	float DodgeStaminaCost = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat | Stamina")
	float ReciveAttackStaminaCost = 2.f;

	void SetFormation();

	void ResetFormation();

	void EnemyTurn(ACHEnemyCharacter* Enemy);

	void EnemyAttack(ACHEnemyCharacter* Enemy, TArray<UCombatCharacterWrapper*> CharactersAtEnemy, int32& CountCharatersAtEnemy);

	void PlayerTurn(AP_Character* Character);

	FString FormatLogName(FString CharName, int32 TypeIndex);

	UFUNCTION(BlueprintPure, Category = "Combat")
	const TArray<UCombatCharacterWrapper*>& GetFighters() const { return Fighters; }	

	void EndTurn();

	UFUNCTION(BlueprintCallable)
	void CloseCombat(ACHEnemyCharacter* Enemy);

	UFUNCTION(BlueprintCallable)
	void EnemyShoot(ACHEnemyCharacter* Enemy, int32 ShotResult);

	UFUNCTION(BlueprintCallable)
	void RangedCombat(ACHEnemyCharacter* Enemy);

	UFUNCTION(BlueprintCallable)
	void MagicCombat(ACHEnemyCharacter* Enemy, int32 SpellIndx);

	UFUNCTION(BlueprintCallable)
	void EnemyAttackMagicEnd(ACHEnemyCharacter* Enemy, int32 CastResult);

	UFUNCTION(BlueprintCallable)
	bool CheckPlayerTarget(ACHEnemyCharacter* Enemy, AP_Character* Character);

	UFUNCTION(BlueprintCallable)
	void PlayerAttack(ACHEnemyCharacter* Enemy, AP_Character* Character);

	UFUNCTION(BlueprintCallable)
	void PlayerSecondWeaponAttack(ACHEnemyCharacter* Enemy, AP_Character* Character);

	UFUNCTION(BlueprintCallable)
	void PlayerShotEnd(AP_Character* Character, int32 ShotResult);

	UFUNCTION(BlueprintCallable)
	void PlayerThrowEnd(AP_Character* Character, int32 ShotResult);

	UFUNCTION(BlueprintCallable)
	void PlayerMagicCastEnd(AP_Character* Character, int32 CastResult);

	UFUNCTION(BlueprintCallable)
	void PlayerRadialMagicCastEnd(AP_Character* Character, int32 CastResult);	

	UFUNCTION(BlueprintCallable)
	void PlayerSectorMagicCastEnd(AP_Character* Character, int32 CastResult);

	UFUNCTION(BlueprintCallable)
	void PlayerGroupMagicCastEnd(const TArray<ACHEnemyCharacter*>& Targets, AP_Character* Character, int32 Result);

	UFUNCTION(BlueprintCallable)
	void PlayerAllEnemiesMagicCastEnd(const TArray<ACHEnemyCharacter*>& Targets, AP_Character* Character, int32 Result);

	UFUNCTION(BlueprintCallable)
	void PlayerSyngleAllyMagicCastEnd(AP_Character* Character, int32 CastResult);

	UFUNCTION(BlueprintCallable)
	void PlayerGroupAllyMagicCastEnd(AP_Character* Character, int32 CastResult);

	UFUNCTION(BlueprintCallable)
	void PlayerAllAllyMagicCastEnd(AP_Character* Character, int32 CastResult);

	int32 PlayerShotCalculate(ACHEnemyCharacter* Enemy, AP_Character* Character);

	int32 PlayerThrowCalculate(ACHEnemyCharacter* Enemy, AP_Character* Character);

};
