// Magventures Game by Bolshakov Sergey.  All RightsReserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MyGameTypes.h"
#include "PartyBuffComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class MAGVENTURES_API UPartyBuffComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UPartyBuffComponent();

	 UPROPERTY(BlueprintReadOnly, Category = "Party Buffs")
	TArray<FPartyBuff> ActivePartyBuffs;

	// Добавить или обновить бафф отряда
	UFUNCTION(BlueprintCallable, Category = "Party Buffs")
	void AddPartyBuff(EPartyBuffType Type, int32 Rounds, float Power);

	// Проверить наличие баффа и получить его силу (возвращает 0, если баффа нет)
	UFUNCTION(BlueprintPure, Category = "Party Buffs")
	float GetPartyBuffPower(EPartyBuffType Type) const;

	// Уменьшить длительность на 1 раунд (вызывается в конце раунда боя или по таймеру в мире)
	UFUNCTION(BlueprintCallable, Category = "Party Buffs")
	void TickPartyBuffs();
		
};
