// Magventures Game by Bolshakov Sergey.  All RightsReserved.


#include "PartyBuffComponent.h"

// Sets default values for this component's properties
UPartyBuffComponent::UPartyBuffComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = false;

	// ...
}

void UPartyBuffComponent::AddPartyBuff(EPartyBuffType Type, int32 Rounds, float Power)
{
	// 1. Проверяем, не висит ли уже такой бафф на отряде (чтобы обновить его, а не дублировать)
	for (FPartyBuff& Buff : ActivePartyBuffs)
	{
		if (Buff.BuffType == Type)
		{
			Buff.RemainingRounds = FMath::Max(Buff.RemainingRounds, Rounds);
			Buff.Power = FMath::Max(Buff.Power, Power);
			return;
		}
	}

	// 2. Если баффа еще нет — добавляем новый
	FPartyBuff NewBuff;
	NewBuff.BuffType = Type;
	NewBuff.RemainingRounds = Rounds;
	NewBuff.Power = Power;
	ActivePartyBuffs.Add(NewBuff);
}

float UPartyBuffComponent::GetPartyBuffPower(EPartyBuffType Type) const
{
	for (const FPartyBuff& Buff : ActivePartyBuffs)
	{
		if (Buff.BuffType == Type)
		{
			return Buff.Power;
		}
	}
	return 0.0f;
}

void UPartyBuffComponent::TickPartyBuffs()
{
	// Идем с конца массива в начало, чтобы безопасно удалять истекшие баффы
	if (int32 i = ActivePartyBuffs.Num() < 1)
		return;

	for (int32 i = ActivePartyBuffs.Num() - 1; i >= 0; --i)
	{
		ActivePartyBuffs[i].RemainingRounds--;

		if (ActivePartyBuffs[i].RemainingRounds <= 0)
		{
			ActivePartyBuffs.RemoveAt(i);
		}
	}
}


