// Magventures Game by Bolshakov Sergey.  All RightsReserved.


#include "BattleSystem.h"
#include "CHEnemyCharacter.h"
#include "P_Character.h"
#include "CombatCharacterWrapper.h"
#include "MyGameTypes.h"
#include "PartyBuffComponent.h"
#include "Magventure_HUD.h"

UBattleSystem::UBattleSystem()
{
	// Инициализация переменных
	BattleGoing = false;	
}

// Функция для начала боя
void UBattleSystem::StartBattle(TArray<AP_Character*> PC_Arr)
{
	if (!BattleGoing)
	{
		BattleGoing = true;
		FString tempStr = TEXT(" инициатива: ");

		HUD = Cast<AMagventure_HUD>(GetWorld()->GetFirstPlayerController()->GetHUD());

		Fighters.Empty();
		CharactersPawns.Empty();

		// Логика начала боя
		UE_LOG(LogTemp, Warning, TEXT("Battle has started!"));
		FindEnemiesInRange(3500.0f);

		

		for (const auto& elem : FoundEnemies)
		{
			if (elem)
			{
				UCombatCharacterWrapper* WEnemy = NewObject<UCombatCharacterWrapper>(UCombatCharacterWrapper::StaticClass());
				WEnemy->EnemyCharacter = elem;
				WEnemy->PlayerPawn = nullptr;
				WEnemy->WType = 'E';
				WEnemy->Name = elem->Name;
				WEnemy->WInic = elem->CurrentInitiative;
				Fighters.Add(WEnemy);
			}
		}

		for (const auto& elem : PC_Arr)
		{
			if (elem) // Проверка на nullptr
			{
				UCombatCharacterWrapper* WPC = NewObject<UCombatCharacterWrapper>(UCombatCharacterWrapper::StaticClass());
				WPC->EnemyCharacter = nullptr;
				WPC->PlayerPawn = elem;
				WPC->WType = 'P';
				WPC->Name = elem->GetName();
				WPC->WInic = elem->GetCurrentInitiative();
				Fighters.Add(WPC);
				CharactersPawns.Add(WPC);
			}
		}
		Fighters.Sort([&](const UCombatCharacterWrapper& A, const UCombatCharacterWrapper& B) -> bool { return A.WInic > B.WInic; });

		for (const auto& elem : Fighters)
		{

			if (elem->WType == 'E')
			{
				elem->EnemyCharacter->MyTurn = true;
				while (elem->EnemyCharacter->MyTurn)
				{
				}
				elem->EnemyCharacter->MyTurn = false;
			}
			else if (elem->WType == 'P')
			{
			}
			

			FString WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *elem->Name);
			FString WrappedString2 = FString::Printf(TEXT("<Green>%s</>"), *elem->Name);

			if (elem->WType == 'E')
				HUD->BtLog(WrappedString1 + tempStr + FString::FromInt(elem->WInic));
			else
				HUD->BtLog(WrappedString2 + tempStr + FString::FromInt(elem->WInic));

			
		}
	}
}

// Функция для завершения боя
void UBattleSystem::EndBattle()
{
	if (BattleGoing)
	{
		FoundEnemies.Empty();
		Fighters.Empty();
		CharactersPawns.Empty();
		BattleGoing = false;

		// Логика завершения боя
	}
}

void UBattleSystem::FindEnemiesInRange(float Radius)
{
	// Получаем указатель на игрока
	AActor* Player = UGameplayStatics::GetPlayerPawn(GetWorld(), 0); // 0 - индекс игрока

	if (!Player)
		return;

	// Получаем всех врагов на уровне
	TArray<AActor*> AllEnemies;
	UGameplayStatics::GetAllActorsOfClass(Player->GetWorld(), ACHEnemyCharacter::StaticClass(), AllEnemies);

	// Очищаем предыдущий массив найденных врагов
	FoundEnemies.Empty();

	for (AActor* Enemy : AllEnemies)
	{
		if (Enemy)
		{
			// Проверяем расстояние до врага
			float Distance = FVector::Dist(Player->GetActorLocation(), Enemy->GetActorLocation());
			if (Distance <= Radius)
			{
				// Добавляем врага в массив
				FoundEnemies.Add(Cast<ACHEnemyCharacter>(Enemy));
			}
		}
	}

	// Логируем найденных врагов
	UE_LOG(LogTemp, Warning, TEXT("Found %d enemies in range!"), FoundEnemies.Num());
}

void UBattleSystem::SavePlayerDirection(FRotator NewRotation)
{
	// Сохраняем только Yaw (поворот влево-вправо)
	SavedPlayerRotation = FRotator(0.0f, NewRotation.Yaw, 0.0f);

	// Если нужно сохранить направление целиком (включая наклон):
	// SavedPlayerRotation = NewRotation;
}

bool UBattleSystem::IsInEnemyBackSemicircle(const ACHEnemyCharacter* Enemy)
{
	if (!Enemy)
		return false;

	// 1. Получаем вектор взгляда врага (куда он смотрит)
	FVector EnemyForward = Enemy->GetActorForwardVector();

	// 2. Получаем вектор направления от Врага к Игроку
	// Предполагаем, что BattleSystem знает о позиции игрока (через камеру или Pawn)
	AActor* PlayerPawn = GetWorld()->GetFirstPlayerController()->GetPawn();
	if (!PlayerPawn)
		return false;

	FVector DirToPlayer = PlayerPawn->GetActorLocation() - Enemy->GetActorLocation();

	DirToPlayer.Z = 0.0f; 
	DirToPlayer.Normalize(); // Приводим к длине 1 для корректных расчетов

	// 3. Считаем скалярное произведение (Dot Product)
	// Результат > 0: Игрок впереди врага (угол < 90)
	// Результат < 0: Игрок позади врага (угол > 90)
	float DotResult = FVector::DotProduct(EnemyForward, DirToPlayer);

	// Если DotResult меньше нуля, значит игрок в задней полусфере
	return DotResult < 0.0f;
}

EFormationSide UBattleSystem::GetEnemyRelativePosition(const ACHEnemyCharacter* Enemy)
{
	if (!Enemy)
		return EFormationSide::Front;

	// 1. Находим вектор направления ОТ игрока (сохраненная позиция) К врагу
	FVector DirToEnemy = Enemy->GetActorLocation() - GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation();
	;
	DirToEnemy.Z = 0.0f; // Убираем влияние высоты
	DirToEnemy.Normalize();

	// 2. Получаем векторы ориентации отряда (на основе сохраненного поворота)
	FVector SquadForward = SavedPlayerRotation.Vector();
	FVector SquadRight = FRotationMatrix(SavedPlayerRotation).GetUnitAxis(EAxis::Y);

	// 3. Вычисляем скалярные произведения для осей
	float ForwardDot = FVector::DotProduct(SquadForward, DirToEnemy);
	float RightDot = FVector::DotProduct(SquadRight, DirToEnemy);

	// 4. Логика определения сектора (45-градусные отсечки)
	// Если ForwardDot > 0.707, значит враг в конусе 90 градусов спереди
	// Но для простоты 4 секторов проверим, какая проекция больше:

	if (FMath::Abs(ForwardDot) > FMath::Abs(RightDot))
	{
		// Враг либо спереди, либо сзади
		return (ForwardDot > 0.0f) ? EFormationSide::Front : EFormationSide::Back;
	}
	else
	{
		// Враг на флангах
		return (RightDot > 0.0f) ? EFormationSide::Right : EFormationSide::Left;
	}
}

void UBattleSystem::SetFormation() {
	for (const auto& elem : Fighters)
	{
		if (elem->WType == 'P')
		{
			if (elem->PlayerPawn->Formation == 1 && elem->PlayerPawn->Live)
				FormationCentre = true;
			if (elem->PlayerPawn->Formation == 2 && elem->PlayerPawn->Live)
				FormationFront = true;
			if (elem->PlayerPawn->Formation == 3 && elem->PlayerPawn->Live)
				FormationLeft = true;
			if (elem->PlayerPawn->Formation == 4 && elem->PlayerPawn->Live)
				FormationRight = true;
			if (elem->PlayerPawn->Formation == 5 && elem->PlayerPawn->Live)
				FormationRear = true;
		}
		
	}
}

void UBattleSystem::ResetFormation()
{
	FormationCentre = false;
	FormationFront = false;
	FormationLeft = false;
	FormationRight = false;
	FormationRear = false;
}

void UBattleSystem::StartTurn() {

	TurnNowOn = true;
	EndBattleTurn = false;

	++RoundNumber;

	Fighters.Sort([&](const UCombatCharacterWrapper& A, const UCombatCharacterWrapper& B) -> bool { return A.WInic > B.WInic; });
	ResetFormation();
	SetFormation();

	ExecuteNextFighterTurn();
}

void UBattleSystem::EnemyTurn(ACHEnemyCharacter* Enemy) {

	if (Enemy->Unconscious || !Enemy->CanAct)
	{
		NextFighterTurn();
		return;
	}
		

	float Distance = FVector::Dist(Enemy->GetActorLocation(), GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());

	if (Enemy->MageClass && Enemy->CanCast)
	{
		if (!Enemy->CanSeeTarget(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)))
		{
			Enemy->NeedMove = true;
			Enemy->MoveEnd = false;
			return;
		}

		TArray<int32> AffordableSpellIndices;		

		bool NowCast = false;

		// 2. Циклом пробегаемся по книге магии врага
		for (int32 Index = 0; Index < Enemy->KnownSpells.Num(); ++Index)
		{
			USpellDataAsset* CurrentSpell = Enemy->KnownSpells[Index];

			// Проверка на нулевой указатель (если в массиве вдруг оказался пустой слот)
			if (CurrentSpell)
			{
				int32 PowerLevel = Enemy->CalculateSpellPower(CurrentSpell->SpellData.SpellLevel);
				// Рассчитываем итоговую стоимость маны для этого заклинания на выбранном уровне силы				
				float RequiredMana = CurrentSpell->SpellData.ManaCost * PowerLevel;

				// Проверяем, хватает ли у вражеского мага текущей маны на этот каст
				if (Enemy->CurrentMana >= RequiredMana)
				{
					if (CurrentSpell->SpellData.MaxCastDistance >= Distance)
					{
						AffordableSpellIndices.Add(Index);
						NowCast = true;
					}
					
				}
			}
		}

		if (!NowCast)
		{
			Enemy->NeedMove = true;
			Enemy->MoveEnd = false;
			return;
		}

		// 3. Анализируем результат для выбора действия ИИ
		if (AffordableSpellIndices.Num() > 0)
		{			
			NowCast = false;
			int32 SafetyСrutch = AffordableSpellIndices.Num() * 5;

			while (!NowCast)
			{
				int32 RandomListPosition = FMath::RandRange(0, AffordableSpellIndices.Num() - 1);
				int32 ChosenSpellIndex = AffordableSpellIndices[RandomListPosition];

				// Достаем само заклинание, которое ИИ решил применить:
				USpellDataAsset* AICheosenSpell = Enemy->KnownSpells[ChosenSpellIndex];

				if (AICheosenSpell->SpellData.TargetType == ESpellTargetType::SingleAlly ||
					AICheosenSpell->SpellData.TargetType == ESpellTargetType::GroupAllies ||
					AICheosenSpell->SpellData.TargetType == ESpellTargetType::AllAllies)
				{
					if (AICheosenSpell->SpellData.PositiveEffect == EAllySpellEffectType::Healing)
					{
						for (const auto& elem : Fighters)
						{
							if (elem->WType == 'E' && elem->EnemyCharacter->Live)
							{
								const float MaxDistanceSquared = FMath::Square(AICheosenSpell->SpellData.MaxCastDistance);
								const float DistSq =
									FVector::DistSquared(Enemy->GetActorLocation(), elem->EnemyCharacter->GetActorLocation());
								if (MaxDistanceSquared >= DistSq)
								{
									if (elem->EnemyCharacter->Health < elem->EnemyCharacter->MaxHealth)
									{
										Enemy->ChosenAlly = elem->EnemyCharacter;
										NowCast = true;
										MagicCombat(Enemy, ChosenSpellIndex);
										return;
									}
								}
							}
						}
					}

					if (AICheosenSpell->SpellData.PositiveEffect == EAllySpellEffectType::Rest)
					{
						for (const auto& elem : Fighters)
						{
							if (elem->WType == 'E' && elem->EnemyCharacter->Live)
							{
								const float MaxDistanceSquared = FMath::Square(AICheosenSpell->SpellData.MaxCastDistance);
								const float DistSq =
									FVector::DistSquared(Enemy->GetActorLocation(), elem->EnemyCharacter->GetActorLocation());
								if (MaxDistanceSquared >= DistSq)
								{
									if (elem->EnemyCharacter->CurrentStamina < elem->EnemyCharacter->MaxStamina / 2)
									{
										Enemy->ChosenAlly = elem->EnemyCharacter;
										NowCast = true;
										MagicCombat(Enemy, ChosenSpellIndex);
										return;
									}
								}
							}
						}
					}

					if (AICheosenSpell->SpellData.PositiveEffect == EAllySpellEffectType::ManaRegen)
					{
						for (const auto& elem : Fighters)
						{
							if (elem->WType == 'E' && elem->EnemyCharacter->Live)
							{
								const float MaxDistanceSquared = FMath::Square(AICheosenSpell->SpellData.MaxCastDistance);
								const float DistSq =
									FVector::DistSquared(Enemy->GetActorLocation(), elem->EnemyCharacter->GetActorLocation());
								if (MaxDistanceSquared >= DistSq)
								{
									if (elem->EnemyCharacter->CurrentMana < elem->EnemyCharacter->MaxMana / 2)
									{
										Enemy->ChosenAlly = elem->EnemyCharacter;
										NowCast = true;
										MagicCombat(Enemy, ChosenSpellIndex);
										return;
									}
								}
							}
						}
					}

					if (AICheosenSpell->SpellData.PositiveEffect == EAllySpellEffectType::CureParalysis)
					{
						for (const auto& elem : Fighters)
						{
							if (elem->WType == 'E' && elem->EnemyCharacter->Live)
							{
								const float MaxDistanceSquared = FMath::Square(AICheosenSpell->SpellData.MaxCastDistance);
								const float DistSq =
									FVector::DistSquared(Enemy->GetActorLocation(), elem->EnemyCharacter->GetActorLocation());
								if (MaxDistanceSquared >= DistSq)
								{
									if (elem->EnemyCharacter->ActiveStatusEffects.Num() > 0)
									{
										for (const auto& Eff : elem->EnemyCharacter->ActiveStatusEffects)
											if (Eff.EffectType == EStatusEffectType::Paralysis)
											{
												Enemy->ChosenAlly = elem->EnemyCharacter;
												NowCast = true;
												MagicCombat(Enemy, ChosenSpellIndex);
												return;
											}
									}
								}
							}
						}
					}

					if (AICheosenSpell->SpellData.PositiveEffect == EAllySpellEffectType::Antidote)
					{
						for (const auto& elem : Fighters)
						{
							if (elem->WType == 'E' && elem->EnemyCharacter->Live)
							{
								const float MaxDistanceSquared = FMath::Square(AICheosenSpell->SpellData.MaxCastDistance);
								const float DistSq =
									FVector::DistSquared(Enemy->GetActorLocation(), elem->EnemyCharacter->GetActorLocation());
								if (MaxDistanceSquared >= DistSq)
								{
									if (elem->EnemyCharacter->ActiveStatusEffects.Num() > 0)
									{
										for (const auto& Eff : elem->EnemyCharacter->ActiveStatusEffects)
											if (Eff.EffectType == EStatusEffectType::Poison)
											{
												Enemy->ChosenAlly = elem->EnemyCharacter;
												NowCast = true;
												MagicCombat(Enemy, ChosenSpellIndex);
												return;
											}
									}
								}
							}
						}
					}

					if (AICheosenSpell->SpellData.PositiveEffect == EAllySpellEffectType::CureNegative)
					{
						for (const auto& elem : Fighters)
						{
							if (elem->WType == 'E' && elem->EnemyCharacter->Live)
							{
								const float MaxDistanceSquared = FMath::Square(AICheosenSpell->SpellData.MaxCastDistance);
								const float DistSq =
									FVector::DistSquared(Enemy->GetActorLocation(), elem->EnemyCharacter->GetActorLocation());
								if (MaxDistanceSquared >= DistSq)
								{
									if (elem->EnemyCharacter->ActiveStatusEffects.Num() > 0)
									{
										for (const auto& Eff : elem->EnemyCharacter->ActiveStatusEffects)
											if (Eff.EffectType == EStatusEffectType::Bleed ||
												Eff.EffectType == EStatusEffectType::Malaise || Eff.EffectType == EStatusEffectType::Irritation)
											{
												Enemy->ChosenAlly = elem->EnemyCharacter;
												NowCast = true;
												MagicCombat(Enemy, ChosenSpellIndex);
												return;
											}
									}
								}
							}
						}
					}

					if (AICheosenSpell->SpellData.PositiveEffect == EAllySpellEffectType::BringToConsciousness)
					{
						for (const auto& elem : Fighters)
						{
							if (elem->WType == 'E' && elem->EnemyCharacter->Live)
							{
								const float MaxDistanceSquared = FMath::Square(AICheosenSpell->SpellData.MaxCastDistance);
								const float DistSq =
									FVector::DistSquared(Enemy->GetActorLocation(), elem->EnemyCharacter->GetActorLocation());
								if (MaxDistanceSquared >= DistSq)
								{
									if (elem->EnemyCharacter->ActiveStatusEffects.Num() > 0)
									{
										for (const auto& Eff : elem->EnemyCharacter->ActiveStatusEffects)
											if (Eff.EffectType == EStatusEffectType::Stun ||
												Eff.EffectType == EStatusEffectType::Sleep )
											{
												Enemy->ChosenAlly = elem->EnemyCharacter;
												NowCast = true;
												MagicCombat(Enemy, ChosenSpellIndex);
												return;
											}
									}
								}
							}
						}
					}

					--SafetyСrutch;
					if (SafetyСrutch < 1)
						break;

				}else
				{
					if (AICheosenSpell->SpellData.MaxCastDistance >= Distance)
					{
						NowCast = true;

						Enemy->PlannedRadialCenter = GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation();

						APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);

						FVector Direction = PlayerPawn->GetActorLocation() - Enemy->GetActorLocation();
						Enemy->PlannedSectorDirection = Direction.Rotation();
						Enemy->PlannedSectorDirection.Pitch = 0.0f;
						Enemy->PlannedSectorDirection.Roll = 0.0f;

						MagicCombat(Enemy, ChosenSpellIndex);
						return;
					}
				}
				
			}
			
		}
		else
		{
			// МАНЫ НЕТ: Все заклинания этой силы слишком дорогие для текущего запаса маны врага.
			// ИИ врага должен принять альтернативное решение:
			// 1. Попробовать снизить CastingSpellLevel до 1 и проверить массив заново?
			// 2. Или пойти в обычную физическую атаку (Melee/Ranged), если магия недоступна?
		}
	}

	if (Distance > AttackRange)
	{
		if (Enemy->ArcherClass)
		{
			if (Enemy->CanSeeTarget(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)))
			{
				RangedCombat(Enemy);
				Enemy->NeedShoot = true;
			}else 
			{
				Enemy->NeedMove = true;
				Enemy->MoveEnd = false;
			}
			
		}
		else
		{
			Enemy->NeedMove = true;
			Enemy->MoveEnd = false;
		}
		
	}
	else
		CloseCombat(Enemy);
}

void UBattleSystem::EnemyAttack(ACHEnemyCharacter* Enemy, TArray<UCombatCharacterWrapper*> CharactersAtEnemy, int32& CountCharatersAtEnemy)
{
	int32 TargetLock = GetRandomCombatValue(CountCharatersAtEnemy) - 1;
	Dice = GetRandomCombatValue(10);
	int32 EA = Enemy->CurrentAttack * Dice;
	Dice = GetRandomCombatValue(10);
	int32 PD = CharactersAtEnemy[TargetLock]->PlayerPawn->CurrentDefence * Dice;

	FString tempStr = TEXT(" атакует героя по имени ");
	FString AttackResMiss = TEXT(" и промахивается.");
	FString AttackResHit = TEXT(" и наносит ");
	FString AttackResDammage = TEXT(" урона.");

	FString WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *Enemy->Name);
	FString WrappedString2 = FormatLogName(CharactersAtEnemy[TargetLock]->PlayerPawn->Name, CharactersAtEnemy[TargetLock]->PlayerPawn->Position);

	Enemy->ChangeStamina(-AttackStaminaCost);

	if (EA <= PD)
	{
		CharactersAtEnemy[TargetLock]->PlayerPawn->ChangeStamina(-DodgeStaminaCost);
		HUD->BtLog(WrappedString1 + tempStr + WrappedString2 + AttackResMiss);
	}
	else
	{
		float Damage = Enemy->CalculateRandomizedDamage(Enemy->CurrentDamage) * Enemy->DamageModifier;
		CharactersAtEnemy[TargetLock]->PlayerPawn->ChangeHealth(-Damage);
		CharactersAtEnemy[TargetLock]->PlayerPawn->ChangeStamina(-ReciveAttackStaminaCost);
		HUD->BtLog(WrappedString1 + tempStr + WrappedString2 + AttackResHit + FString::FromInt(Damage) + AttackResDammage);
	}
}


void UBattleSystem::PlayerTurn(AP_Character* Character) {

	Fighters.RemoveAll(
		[](UCombatCharacterWrapper* Wrapper)
		{			
			if (!Wrapper)
				return true;
			
			return (Wrapper->WType == 'E' && Wrapper->EnemyCharacter == nullptr);
		});
	

	if (Character->PlayerActionTypeInd == 1 || Character->PlayerActionTypeInd == 0)
	{
		if (!Character->ChosenEnemy)
		{
			for (const auto& elem : Fighters){
				if (elem->WType == 'E'){
					float Distance = FVector::Dist(elem->EnemyCharacter->GetActorLocation(), GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());
					if (Distance <= 300 && CheckPlayerTarget(elem->EnemyCharacter, Character))
					{						
						Character->ChosenEnemy = elem->EnemyCharacter;
						break;
					}									
				}
			}
		}		
		
		if (Character->ChosenEnemy){
			float Distance = FVector::Dist(Character->ChosenEnemy->GetActorLocation(), GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());
			if (Distance <= 300)
			{
				bool CanAttackNow = CheckPlayerTarget(Character->ChosenEnemy, Character);
				
				if (CanAttackNow){
					CharacterActionChanged.Broadcast();
					CharacterTargetChanged.Broadcast();
					HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
					OnPlayerAttack.Broadcast(Character->Position, Character->ChosenEnemy);
					return;
				}
				else
				{
					for (const auto& elem : Fighters)
					{
						if (elem->WType == 'E')
						{
							float Dist = FVector::Dist(elem->EnemyCharacter->GetActorLocation(),
								GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());
							if (Dist <= 300)
							{
								Character->ChosenEnemy = elem->EnemyCharacter;
							}
						}
						if (Character->ChosenEnemy)
						{
							CanAttackNow = CheckPlayerTarget(Character->ChosenEnemy, Character);

							if (CanAttackNow)
							{								
								CharacterActionChanged.Broadcast();
								CharacterTargetChanged.Broadcast();
								HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
								OnPlayerAttack.Broadcast(Character->Position, Character->ChosenEnemy);
								return;
							}
							else{

								if (Character->CheckCanThrow())
								{
									Distance = FVector::Dist(Character->ChosenEnemy->GetActorLocation(), GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());
									if (Distance <= ThrowingMaxDistance)
									{
										if (Character->ChosenEnemy->CanSeeTarget(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)))
										{
											Character->PlayerActionTypeInd = 4;
											CharacterActionChanged.Broadcast();
											CharacterTargetChanged.Broadcast();
											HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
											OnPlayerThrow.Broadcast(PlayerThrowCalculate(Character->ChosenEnemy, Character), Character);
											return;
										}
									}
								}

								if (Character->CheckCanShoot()){
									if (Character->ChosenEnemy->CanSeeTarget(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)))
									{	
										Character->PlayerActionTypeInd = 2;
										CharacterActionChanged.Broadcast();
										CharacterTargetChanged.Broadcast();
										HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
										OnPlayerShoot.Broadcast(PlayerShotCalculate(Character->ChosenEnemy, Character), Character);
										return;
									}
								}
							}
						}
					}
				}

			}
			else
			{
				if (Character->CheckCanShoot() || Character->CheckCanThrow())
				{
					if (Character->ChosenEnemy->CanSeeTarget(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)))
					{
						if (Character->CheckCanThrow()){
							Distance = FVector::Dist(Character->ChosenEnemy->GetActorLocation(),
								GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());
							if (Distance <= ThrowingMaxDistance)
							{
								Character->PlayerActionTypeInd = 4;
								CharacterActionChanged.Broadcast();
								HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
								OnPlayerThrow.Broadcast(PlayerThrowCalculate(Character->ChosenEnemy, Character), Character);
								return;
							}
						}

						if (Character->CheckCanShoot())
						{
							Character->PlayerActionTypeInd = 2;
							CharacterActionChanged.Broadcast();
							HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
							OnPlayerShoot.Broadcast(PlayerShotCalculate(Character->ChosenEnemy, Character), Character);
							return;
						}
						
					}
					else
					{
						bool TargetFind = false;
						for (const auto& elem : Fighters)
						{
							if (elem->WType == 'E'){
								if (!CheckPlayerTarget(elem->EnemyCharacter, Character)){
									if (elem->EnemyCharacter->CanSeeTarget(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)))
									{
										if (Character->CheckCanThrow())
										{
											Distance = FVector::Dist(Character->ChosenEnemy->GetActorLocation(),
												GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());
											if (Distance <= ThrowingMaxDistance)
											{
												Character->PlayerActionTypeInd = 4;
												CharacterActionChanged.Broadcast();
												CharacterTargetChanged.Broadcast();
												HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
												OnPlayerThrow.Broadcast(PlayerThrowCalculate(Character->ChosenEnemy, Character), Character);
												return;
											}
										}
										else if (Character->CheckCanShoot())
										{
											Character->ChosenEnemy = elem->EnemyCharacter;
											Character->PlayerActionTypeInd = 2;
											CharacterActionChanged.Broadcast();
											CharacterTargetChanged.Broadcast();
											HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
											OnPlayerShoot.Broadcast(PlayerShotCalculate(Character->ChosenEnemy, Character), Character);
											return;
										}

 									}
								}
							}
						}

						if (!TargetFind)
						{
							for (const auto& elem : Fighters)
							{
								if (elem->WType == 'E')
								{
									float Dist = FVector::Dist(elem->EnemyCharacter->GetActorLocation(),
										GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());
									if (Dist <= 300)
									{
										Character->ChosenEnemy = elem->EnemyCharacter;
									}
								}
								if (Character->ChosenEnemy)
								{
									float Dist = FVector::Dist(Character->ChosenEnemy->GetActorLocation(),
										GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());

									if (Dist <= 300){

										bool CanAttackNow = CheckPlayerTarget(Character->ChosenEnemy, Character);

										if (CanAttackNow)
										{
											CharacterActionChanged.Broadcast();
											CharacterTargetChanged.Broadcast();
											HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
											OnPlayerAttack.Broadcast(Character->Position, Character->ChosenEnemy);
											return;
										}
									}
									
								}
							}
						}
					}

					
				}
				else
				{
					for (const auto& elem : Fighters)
					{
						if (elem->WType == 'E')
						{
							float Dist = FVector::Dist(elem->EnemyCharacter->GetActorLocation(),
								GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());
							if (Dist <= 300)
							{
								Character->ChosenEnemy = elem->EnemyCharacter;
							}
						}
						if (Character->ChosenEnemy)
						{

							float Dist = FVector::Dist(Character->ChosenEnemy->GetActorLocation(),
								GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());

							if (Dist <= 300)
							{
								bool CanAttackNow = CheckPlayerTarget(Character->ChosenEnemy, Character);

								if (CanAttackNow)
								{
									CharacterActionChanged.Broadcast();
									CharacterTargetChanged.Broadcast();
									HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
									OnPlayerAttack.Broadcast(Character->Position, Character->ChosenEnemy);
									return;
								}
							}							
						}
					}
				}
								
			}
		}
		else
		{
		
			for (const auto& elem : Fighters)
			{
				if (elem->WType == 'E')
				{
					if (!CheckPlayerTarget(elem->EnemyCharacter, Character))
					{
						if (elem->EnemyCharacter->CanSeeTarget(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)))
						{
							Character->ChosenEnemy = elem->EnemyCharacter;

							if (Character->CheckCanThrow())
							{
								float Distance = FVector::Dist(Character->ChosenEnemy->GetActorLocation(),
									GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());
								if (Distance <= ThrowingMaxDistance)
								{
									Character->PlayerActionTypeInd = 4;
									CharacterActionChanged.Broadcast();
									CharacterTargetChanged.Broadcast();
									HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
									OnPlayerThrow.Broadcast(PlayerThrowCalculate(Character->ChosenEnemy, Character), Character);
									return;
								}
							}
							else if (Character->CheckCanShoot())
							{
								Character->ChosenEnemy = elem->EnemyCharacter;
								Character->PlayerActionTypeInd = 2;
								CharacterActionChanged.Broadcast();
								CharacterTargetChanged.Broadcast();
								HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
								OnPlayerShoot.Broadcast(PlayerShotCalculate(Character->ChosenEnemy, Character), Character);
								return;
							}
						}
					}
				}
			}

		}
	}

	if (Character->PlayerActionTypeInd == 2)
	{

		if (!Character->ChosenEnemy)
		{
			for (const auto& elem : Fighters)
			{
				if (elem->WType == 'E')
				{
					float Distance = FVector::Dist(
						elem->EnemyCharacter->GetActorLocation(), GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());
					if (Distance > 300 && elem->EnemyCharacter->CanSeeTarget(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)))
					{
						Character->ChosenEnemy = elem->EnemyCharacter;
						break;
					}
				}
			}
		}


		if (Character->CheckCanShoot()){
			float Distance = FVector::Dist(
				Character->ChosenEnemy->GetActorLocation(), GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());

			if (Distance > 300){

				if (Character->ChosenEnemy->CanSeeTarget(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)))
				{
					Character->PlayerActionTypeInd = 2;
					CharacterActionChanged.Broadcast();
					CharacterTargetChanged.Broadcast();
					HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
					OnPlayerShoot.Broadcast(PlayerShotCalculate(Character->ChosenEnemy, Character), Character);
					return;
				}else
				{
					for (const auto& elem : Fighters)
					{
						if (elem->WType == 'E')
						{
							 Distance = FVector::Dist(elem->EnemyCharacter->GetActorLocation(),
								GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());

							if (!CheckPlayerTarget(elem->EnemyCharacter, Character) || Distance > 300)
							{
								if (elem->EnemyCharacter->CanSeeTarget(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)))
								{
									Character->ChosenEnemy = elem->EnemyCharacter;
									Character->PlayerActionTypeInd = 2;
									CharacterActionChanged.Broadcast();
									CharacterTargetChanged.Broadcast();
									HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
									OnPlayerShoot.Broadcast(PlayerShotCalculate(Character->ChosenEnemy, Character), Character);
									return;
								}
							}
						}
					}

					for (const auto& elem : Fighters)
					{
						if (elem->WType == 'E')
						{
							float Dist = FVector::Dist(elem->EnemyCharacter->GetActorLocation(),
								GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());
							if (Dist <= 300)
							{
								Character->ChosenEnemy = elem->EnemyCharacter;
							}
						}
						if (Character->ChosenEnemy)
						{							

							float Dist = FVector::Dist(Character->ChosenEnemy->GetActorLocation(),
								GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());

							if (Dist <= 300)
							{
								bool CanAttackNow = CheckPlayerTarget(Character->ChosenEnemy, Character);

								if (CanAttackNow)
								{
									Character->PlayerActionTypeInd = 1;
									CharacterActionChanged.Broadcast();
									CharacterTargetChanged.Broadcast();
									HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
									OnPlayerAttack.Broadcast(Character->Position, Character->ChosenEnemy);
									return;
								}
							}							
						}
					}

				}

			}else
			{
				if (!CheckPlayerTarget(Character->ChosenEnemy, Character))
				{
					if (Character->CheckCanThrow() && Character->ChosenEnemy->CanSeeTarget(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)))
					{						
						Character->PlayerActionTypeInd = 4;
						CharacterActionChanged.Broadcast();
						CharacterTargetChanged.Broadcast();
						HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
						OnPlayerThrow.Broadcast(PlayerThrowCalculate(Character->ChosenEnemy, Character), Character);
						return;
					}

					if (Character->CheckCanShoot() && Character->ChosenEnemy->CanSeeTarget(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)))
					{
						Character->PlayerActionTypeInd = 2;
						CharacterActionChanged.Broadcast();
						CharacterTargetChanged.Broadcast();
						HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
						OnPlayerShoot.Broadcast(PlayerShotCalculate(Character->ChosenEnemy, Character), Character);
						return;
					}
					
				}
				else
				{
					Character->PlayerActionTypeInd = 1;
					CharacterActionChanged.Broadcast();
					CharacterTargetChanged.Broadcast();
					HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
					OnPlayerAttack.Broadcast(Character->Position, Character->ChosenEnemy);
					return;
				}
			}

		}
	}

	if (Character->PlayerActionTypeInd == 3)
	{

		bool bCanCast = Character->CanAct && Character->PlannedSpellPowerLevel > 0 &&
						Character->PlannedSpellData.ManaCost * Character->PlannedSpellPowerLevel <= Character->GetCurrentMana();
				
		if (bCanCast)
		{
			if (Character->PlannedSpellData.TargetType == ESpellTargetType::SingleEnemy && Character->ChosenEnemy)
			{
				if (Character->ChosenEnemy->CanSeeTarget(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)))
				{
					float Dist = FVector::Dist(
						Character->ChosenEnemy->GetActorLocation(), GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());

					if (Dist <= Character->PlannedSpellData.MaxCastDistance)
					{
						HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
						OnPlayerMagicAttack.Broadcast(Character->Position, Character->ChosenEnemy);
						return;
					}
				}
			}
			else if (Character->PlannedSpellData.TargetType == ESpellTargetType::RadialSplash)
			{
				float Dist = FVector::Dist(
					Character->PlannedRadialCenter, GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());

				if (Dist <= Character->PlannedSpellData.MaxCastDistance)
				{
					HUD->BP_RotateCameraToLocation(Character->PlannedRadialCenter);
					OnPlayerRadialMagicAttack.Broadcast(Character);
					return;
				}				
			}
			else if (Character->PlannedSpellData.TargetType == ESpellTargetType::ConeSector)
			{
				HUD->BP_RotateCameraToDirection(Character->PlannedSectorDirection);
				OnPlayerConeSectorlMagicAttack.Broadcast(Character);
				return;
			}
			else if (Character->PlannedSpellData.TargetType == ESpellTargetType::EnemyGroup)
			{
				bool InSpellRange = false;
				TArray<ACHEnemyCharacter*> TargetGroup;
				for (const auto& elem : Fighters)
				{
					if (elem->WType == 'E')
					{
						if (elem->EnemyCharacter->Live && elem->EnemyCharacter->EnemyGroupID == Character->ChosenGroup) 
						{
							float Dist = FVector::Dist(elem->EnemyCharacter->GetActorLocation(),
								GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());
							if (Dist <= Character->PlannedSpellData.MaxCastDistance)
								InSpellRange = true;
							
							TargetGroup.Add(elem->EnemyCharacter);
						}
					}
						
				}

				if (InSpellRange)
				{
					HUD->BP_RotateCameraToActor(TargetGroup[0]);
					OnGroupMagicAttack.Broadcast(TargetGroup, Character);
					return;
				}
				
			}
			else if (Character->PlannedSpellData.TargetType == ESpellTargetType::AllEnemies)
			{
				bool InSpellRange = false;
				TArray<ACHEnemyCharacter*> TargetGroup;
				for (const auto& elem : Fighters)
				{
					if (elem->WType == 'E')
					{
						if (elem->EnemyCharacter->Live)
						{
							float Dist = FVector::Dist(elem->EnemyCharacter->GetActorLocation(),
								GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());
							if (Dist <= Character->PlannedSpellData.MaxCastDistance)
							{
								InSpellRange = true;
								TargetGroup.Add(elem->EnemyCharacter);
							}										
						}
					}
				}

				if (InSpellRange)
				{
					HUD->BP_RotateCameraToActor(TargetGroup[0]);
					OnAllEnemiesMagicAttack.Broadcast(TargetGroup, Character);
					return;
				}
			}
			else if (Character->PlannedSpellData.TargetType == ESpellTargetType::SingleAlly)
			{

				if (!Character->ChosenAlly){
					NextFighterTurn();
					return;
				}
				if (!Character->ChosenAlly->Live)
				{
					NextFighterTurn();
					return;
				}

				OnPlayerSingleAllyMagic.Broadcast(Character);
				return;
			}
			else if (Character->PlannedSpellData.TargetType == ESpellTargetType::AllAllies)
			{
				OnPlayerAllAllyMagic.Broadcast(Character);
				return;
			}
		}
		
		
		Character->PlayerActionTypeInd = 0;
		CharacterActionChanged.Broadcast();
		CharacterTargetChanged.Broadcast();
		NextFighterTurn();
	}

	if (Character->PlayerActionTypeInd == 4)
	{

		if (!Character->ChosenEnemy)
		{
			for (const auto& elem : Fighters)
			{
				if (elem->WType == 'E')
				{
					float Distance = FVector::Dist(
						elem->EnemyCharacter->GetActorLocation(), GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());
					if (Distance > 300 && elem->EnemyCharacter->CanSeeTarget(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)))
					{
						Character->ChosenEnemy = elem->EnemyCharacter;
						break;
					}
				}
			}
		}


		if (Character->CheckCanThrow())
		{
			float Distance = FVector::Dist(
				Character->ChosenEnemy->GetActorLocation(), GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());

			if (Distance > 300)
			{	
				if (Character->ChosenEnemy->CanSeeTarget(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)))
				{
					if (Distance <= ThrowingMaxDistance)
					{
						Character->PlayerActionTypeInd = 4;
						CharacterActionChanged.Broadcast();
						CharacterTargetChanged.Broadcast();
						HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
						OnPlayerThrow.Broadcast(PlayerThrowCalculate(Character->ChosenEnemy, Character), Character);
						return;
					}
					if (Character->CheckCanShoot())
					{
						Character->PlayerActionTypeInd = 2;
						CharacterActionChanged.Broadcast();
						CharacterTargetChanged.Broadcast();
						HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
						OnPlayerShoot.Broadcast(PlayerShotCalculate(Character->ChosenEnemy, Character), Character);
						return;
					}					
				}
				else
				{
					for (const auto& elem : Fighters)
					{
						if (elem->WType == 'E')
						{
							if (!CheckPlayerTarget(elem->EnemyCharacter, Character))
							{
								if (elem->EnemyCharacter->CanSeeTarget(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)))
								{
									Distance = FVector::Dist(elem->EnemyCharacter->GetActorLocation(),
										GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());
									if (Distance <= ThrowingMaxDistance)
									{
										Character->PlayerActionTypeInd = 4;
										CharacterActionChanged.Broadcast();
										CharacterTargetChanged.Broadcast();
										HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
										OnPlayerThrow.Broadcast(PlayerThrowCalculate(Character->ChosenEnemy, Character), Character);
										return;
									}
									if (Character->CheckCanShoot()){
										Character->ChosenEnemy = elem->EnemyCharacter;
										Character->PlayerActionTypeInd = 2;
										CharacterActionChanged.Broadcast();
										CharacterTargetChanged.Broadcast();
										HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
										OnPlayerShoot.Broadcast(PlayerShotCalculate(Character->ChosenEnemy, Character), Character);
										return;
									}
									
								}
							}
						}
					}

					for (const auto& elem : Fighters)
					{
						if (elem->WType == 'E')
						{
							float Dist = FVector::Dist(elem->EnemyCharacter->GetActorLocation(),
								GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());
							if (Dist <= 300)
							{
								Character->ChosenEnemy = elem->EnemyCharacter;
							}
						}
						if (Character->ChosenEnemy)
						{						

							float Dist = FVector::Dist(Character->ChosenEnemy->GetActorLocation(),
								GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());

							if (Dist <= 300)
							{
								bool CanAttackNow = CheckPlayerTarget(Character->ChosenEnemy, Character);

								if (CanAttackNow)
								{
									Character->PlayerActionTypeInd = 1;
									CharacterActionChanged.Broadcast();
									CharacterTargetChanged.Broadcast();
									HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
									OnPlayerAttack.Broadcast(Character->Position, Character->ChosenEnemy);
									return;
								}
							}							
						}
					}
				}
			}
			else
			{
				if (!CheckPlayerTarget(Character->ChosenEnemy, Character) && Character->ChosenEnemy->CanSeeTarget(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)))
				{
					if (Distance <= ThrowingMaxDistance)
					{
						Character->PlayerActionTypeInd = 4;
						CharacterActionChanged.Broadcast();
						CharacterTargetChanged.Broadcast();
						HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
						OnPlayerThrow.Broadcast(PlayerThrowCalculate(Character->ChosenEnemy, Character), Character);
						return;
					}
					if (Character->CheckCanShoot()){
						Character->PlayerActionTypeInd = 2;
						CharacterActionChanged.Broadcast();
						CharacterTargetChanged.Broadcast();
						HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
						OnPlayerShoot.Broadcast(PlayerShotCalculate(Character->ChosenEnemy, Character), Character);
						return;
					}
					
				}
				else
				{
					Character->PlayerActionTypeInd = 1;
					CharacterActionChanged.Broadcast();
					CharacterTargetChanged.Broadcast();
					HUD->BP_RotateCameraToActor(Character->ChosenEnemy);
					OnPlayerAttack.Broadcast(Character->Position, Character->ChosenEnemy);					
					return;
				}
			}
		}
	}

	if (Character->PlayerActionTypeInd == 5){
		OnActionRequested.Broadcast(Character->PlayerMenuChoiceInd, Character->Position);
		Character->PlayerActionTypeInd = 0;

		FString WrappedString2 = FormatLogName(Character->Name, Character->Position);
		FString ItemStr = TEXT(" пьёт ") + ActionItemName.ToString();
		HUD->BtLog(WrappedString2 + ItemStr); 

		return;
	}

	Character->PlayerActionTypeInd = 0;
	CharacterActionChanged.Broadcast();
	CharacterTargetChanged.Broadcast();
	NextFighterTurn();
}


int32 UBattleSystem::GetRandomCombatValue(int32 MaxValue) {
	// Защита от некорректного ввода (если MaxValue меньше 1)
    if (MaxValue < 1) return 1;

    // FMath::RandRange(Min, Max) включает обе границы
    return FMath::RandRange(1, MaxValue);
}


FString UBattleSystem::FormatLogName(FString CharName, int32 TypeIndex)
{
	// TypeIndex — это число от 1 до 8.
	// Мы используем его как название стиля в RichText.

	FString StyledName = FString::Printf(TEXT("<%d>%s</>"), TypeIndex, *CharName);
	

	return StyledName;
}


void UBattleSystem::NextFighterTurn()
{
	Fighters.Sort([&](const UCombatCharacterWrapper& A, const UCombatCharacterWrapper& B) -> bool { return A.WInic > B.WInic; });

	ExecuteNextFighterTurn();
}


void UBattleSystem::ExecuteNextFighterTurn()
{

	if (EndBattleTurn) return;

	bool AllFightersMoves = true;

	for (const auto& elem : Fighters)
	{
		if (elem != nullptr)
		{
			if (!elem->AlMov)
			{
				if (elem->WType == 'E')
				{
					elem->EnemyCharacter->AlreadyMove = true;
					elem->AlMov = true;
					if (elem->EnemyCharacter->CanAct)					{
						elem->EnemyCharacter->UpdateCombatQualities();						
						HUD->BP_RotateCameraToActor(elem->EnemyCharacter);
						EnemyTurn(elem->EnemyCharacter);
						break;
					}					
					
				}

				if (elem->WType == 'P')
				{
					elem->PlayerPawn->UpdateCombatQualities();
					elem->PlayerPawn->AlreadyMove = true;
					elem->AlMov = true;
					PlayerTurn(elem->PlayerPawn);
					break;
				}				
				
			}
		}
	}
		
	for (const auto& elem : Fighters)
	{
		if (!elem->AlMov)
			AllFightersMoves = false;		
	}
	
	if (AllFightersMoves)
	{
		EndBattleTurn = true;
		EndTurn();
	}
	
}


void UBattleSystem::EndTurn() {

	Fighters.RemoveAll([](UCombatCharacterWrapper* Wrapper) {
		// 1. Проверка на валидность самой обёртки (на всякий случай)
		if (!Wrapper)
			return true;

		// 2. Условие: Тип 'E' (Enemy) И пустой указатель на персонажа
			return (Wrapper->WType == 'E' && Wrapper->EnemyCharacter == nullptr);
	});

	if (PartyBuffs)
	{
		PartyBuffs->TickPartyBuffs();
	}

	for (const auto& elem : Fighters)
	{
		if (elem != nullptr)
		{
			
				if (elem->WType == 'E')
				{
					float StRegen = elem->EnemyCharacter->MaxStamina / 10;
					elem->EnemyCharacter->ChangeStamina(StRegen);
					elem->EnemyCharacter->TickStatusEffects();
					elem->EnemyCharacter->CheckStatus();
					elem->EnemyCharacter->CurrentMovementPoints = elem->EnemyCharacter->MaxMovementPoints;
					if (elem->EnemyCharacter->CanAct)
					{
						elem->EnemyCharacter->AlreadyMove = false;
						elem->AlMov = false;
						elem->EnemyCharacter->CanAttack = true;				
						
					}
				}

				if (elem->WType == 'P')
				{
					float StRegen = elem->PlayerPawn->MaxStamina / 10;
					elem->PlayerPawn->ChangeStamina(StRegen);
					elem->PlayerPawn->TickStatusEffects();
					elem->PlayerPawn->AlreadyMove = false;
					elem->AlMov = false;
				}								
			
		}
	}
	FString RoundEndStartStr = TEXT("Боевой ход, номер ");
	RoundEndStartStr += FString::FromInt(RoundNumber);
	FString RoundEndEndStr = TEXT(" закончен.");
	HUD->BtLog(RoundEndStartStr + RoundEndEndStr);
	TurnNowOn = false;
}


void UBattleSystem::CloseCombat(ACHEnemyCharacter* Enemy)
{
	TArray<UCombatCharacterWrapper*> CharactersAtEnemy;
	int32 CountCharatersAtEnemy = 0;
	EFormationSide EnemyPosition = GetEnemyRelativePosition(Enemy);

	if (EnemyPosition == EFormationSide::Front)
	{
		if (FormationFront)
		{
			for (const auto& elem : CharactersPawns)
			{
				if (elem->PlayerPawn->Formation == 2 && elem->PlayerPawn->Live)
				{
					CharactersAtEnemy.Add(elem);
					CountCharatersAtEnemy++;
				}

				if (Enemy->HaveLongWeapon)
				{
					if (elem->PlayerPawn->Formation == 3 && elem->PlayerPawn->Live)
					{
						CharactersAtEnemy.Add(elem);
						CountCharatersAtEnemy++;
					}

					if (elem->PlayerPawn->Formation == 1 && elem->PlayerPawn->Live)
					{
						CharactersAtEnemy.Add(elem);
						CountCharatersAtEnemy++;
					}

					if (elem->PlayerPawn->Formation == 4 && elem->PlayerPawn->Live)
					{
						CharactersAtEnemy.Add(elem);
						CountCharatersAtEnemy++;
					}
				}
			}
		}
		else
		{
			for (const auto& elem : CharactersPawns)
			{
				if (elem->PlayerPawn->Formation == 3 && elem->PlayerPawn->Live)
				{
					CharactersAtEnemy.Add(elem);
					CountCharatersAtEnemy++;
				}

				if (elem->PlayerPawn->Formation == 1 && elem->PlayerPawn->Live)
				{
					CharactersAtEnemy.Add(elem);
					CountCharatersAtEnemy++;
				}

				if (elem->PlayerPawn->Formation == 4 && elem->PlayerPawn->Live)
				{
					CharactersAtEnemy.Add(elem);
					CountCharatersAtEnemy++;
				}

				if (Enemy->HaveLongWeapon){
					if (elem->PlayerPawn->Formation == 5 && elem->PlayerPawn->Live)
					{
						CharactersAtEnemy.Add(elem);
						CountCharatersAtEnemy++;
					}
				}
			}
		}
		if (CharactersPawns.IsEmpty())
		{
			for (const auto& elem : CharactersPawns)
			{
				if (elem->PlayerPawn->Formation == 5 && elem->PlayerPawn->Live)
				{
					CharactersAtEnemy.Add(elem);
					CountCharatersAtEnemy++;
				}
			}
		}

		if (!CharactersPawns.IsEmpty())
		{
			EnemyAttack(Enemy, CharactersAtEnemy, CountCharatersAtEnemy);
		}
	}

	if (EnemyPosition == EFormationSide::Left)
	{
		if (FormationLeft)
		{
			for (const auto& elem : CharactersPawns)
			{
				if (elem->PlayerPawn->Formation == 3 && elem->PlayerPawn->Live)
				{
					CharactersAtEnemy.Add(elem);
					CountCharatersAtEnemy++;
				}

				if (Enemy->HaveLongWeapon)
				{
					if (elem->PlayerPawn->Formation == 1 && elem->PlayerPawn->Live)
					{
						CharactersAtEnemy.Add(elem);
						CountCharatersAtEnemy++;
					}

					if (elem->PlayerPawn->Formation == 2 && elem->PlayerPawn->Live)
					{
						CharactersAtEnemy.Add(elem);
						CountCharatersAtEnemy++;
					}

					if (elem->PlayerPawn->Formation == 5 && elem->PlayerPawn->Live)
					{
						CharactersAtEnemy.Add(elem);
						CountCharatersAtEnemy++;
					}
				}
			}
		}
		else
		{
			for (const auto& elem : CharactersPawns)
			{
				if (elem->PlayerPawn->Formation == 1 && elem->PlayerPawn->Live)
				{
					CharactersAtEnemy.Add(elem);
					CountCharatersAtEnemy++;
				}

				if (elem->PlayerPawn->Formation == 2 && elem->PlayerPawn->Live)
				{
					CharactersAtEnemy.Add(elem);
					CountCharatersAtEnemy++;
				}

				if (elem->PlayerPawn->Formation == 5 && elem->PlayerPawn->Live)
				{
					CharactersAtEnemy.Add(elem);
					CountCharatersAtEnemy++;
				}

				if (Enemy->HaveLongWeapon){

					if (elem->PlayerPawn->Formation == 4 && elem->PlayerPawn->Live)
					{
						CharactersAtEnemy.Add(elem);
						CountCharatersAtEnemy++;
					}
				}
			}
		}
		if (CharactersPawns.IsEmpty())
		{
			for (const auto& elem : CharactersPawns)
			{
				if (elem->PlayerPawn->Formation == 4 && elem->PlayerPawn->Live)
				{
					CharactersAtEnemy.Add(elem);
					CountCharatersAtEnemy++;
				}
			}
		}

		if (!CharactersPawns.IsEmpty())
		{
			EnemyAttack(Enemy, CharactersAtEnemy, CountCharatersAtEnemy);
		}
	}

	if (EnemyPosition == EFormationSide::Right)
	{
		if (FormationRight)
		{
			for (const auto& elem : CharactersPawns)
			{
				if (elem->PlayerPawn->Formation == 4 && elem->PlayerPawn->Live)
				{
					CharactersAtEnemy.Add(elem);
					CountCharatersAtEnemy++;
				}

				if (Enemy->HaveLongWeapon){

					if (elem->PlayerPawn->Formation == 1 && elem->PlayerPawn->Live)
					{
						CharactersAtEnemy.Add(elem);
						CountCharatersAtEnemy++;
					}

					if (elem->PlayerPawn->Formation == 2 && elem->PlayerPawn->Live)
					{
						CharactersAtEnemy.Add(elem);
						CountCharatersAtEnemy++;
					}

					if (elem->PlayerPawn->Formation == 5 && elem->PlayerPawn->Live)
					{
						CharactersAtEnemy.Add(elem);
						CountCharatersAtEnemy++;
					}
				}
			}
		}
		else
		{
			for (const auto& elem : CharactersPawns)
			{
				if (elem->PlayerPawn->Formation == 1 && elem->PlayerPawn->Live)
				{
					CharactersAtEnemy.Add(elem);
					CountCharatersAtEnemy++;
				}

				if (elem->PlayerPawn->Formation == 2 && elem->PlayerPawn->Live)
				{
					CharactersAtEnemy.Add(elem);
					CountCharatersAtEnemy++;
				}

				if (elem->PlayerPawn->Formation == 5 && elem->PlayerPawn->Live)
				{
					CharactersAtEnemy.Add(elem);
					CountCharatersAtEnemy++;
				}

				if (Enemy->HaveLongWeapon){

					if (elem->PlayerPawn->Formation == 3 && elem->PlayerPawn->Live)
					{
						CharactersAtEnemy.Add(elem);
						CountCharatersAtEnemy++;
					}
				}

			}
		}
		if (CharactersPawns.IsEmpty())
		{
			for (const auto& elem : CharactersPawns)
			{
				if (elem->PlayerPawn->Formation == 3 && elem->PlayerPawn->Live)
				{
					CharactersAtEnemy.Add(elem);
					CountCharatersAtEnemy++;
				}
			}
		}

		if (!CharactersPawns.IsEmpty())
		{
			EnemyAttack(Enemy, CharactersAtEnemy, CountCharatersAtEnemy);
		}
	}

	if (EnemyPosition == EFormationSide::Back)
	{
		if (FormationRear)
		{
			for (const auto& elem : CharactersPawns)
			{
				if (elem->PlayerPawn->Formation == 5 && elem->PlayerPawn->Live)
				{
					CharactersAtEnemy.Add(elem);
					CountCharatersAtEnemy++;
				}

				if (Enemy->HaveLongWeapon)
				{
					if (elem->PlayerPawn->Formation == 1 && elem->PlayerPawn->Live)
					{
						CharactersAtEnemy.Add(elem);
						CountCharatersAtEnemy++;
					}

					if (elem->PlayerPawn->Formation == 3 && elem->PlayerPawn->Live)
					{
						CharactersAtEnemy.Add(elem);
						CountCharatersAtEnemy++;
					}

					if (elem->PlayerPawn->Formation == 4 && elem->PlayerPawn->Live)
					{
						CharactersAtEnemy.Add(elem);
						CountCharatersAtEnemy++;
					}
				}

			}
		}
		else
		{
			for (const auto& elem : CharactersPawns)
			{
				if (elem->PlayerPawn->Formation == 1 && elem->PlayerPawn->Live)
				{
					CharactersAtEnemy.Add(elem);
					CountCharatersAtEnemy++;
				}

				if (elem->PlayerPawn->Formation == 3 && elem->PlayerPawn->Live)
				{
					CharactersAtEnemy.Add(elem);
					CountCharatersAtEnemy++;
				}

				if (elem->PlayerPawn->Formation == 4 && elem->PlayerPawn->Live)
				{
					CharactersAtEnemy.Add(elem);
					CountCharatersAtEnemy++;
				}

				if (Enemy->HaveLongWeapon)
				{
					if (elem->PlayerPawn->Formation == 2 && elem->PlayerPawn->Live)
					{
						CharactersAtEnemy.Add(elem);
						CountCharatersAtEnemy++;
					}
				}
			}
		}
		if (CharactersPawns.IsEmpty())
		{
			for (const auto& elem : CharactersPawns)
			{
				if (elem->PlayerPawn->Formation == 2 && elem->PlayerPawn->Live)
				{
					CharactersAtEnemy.Add(elem);
					CountCharatersAtEnemy++;
				}
			}
		}

		if (!CharactersPawns.IsEmpty())
		{
			EnemyAttack(Enemy, CharactersAtEnemy, CountCharatersAtEnemy);
		}
	}
	

	NextFighterTurn();
}


void UBattleSystem::RangedCombat(ACHEnemyCharacter* Enemy)
{
	TArray<UCombatCharacterWrapper*> CharactersAtRange;
	int32 CountCharatersAtRange = 0;

	for (const auto& elem : CharactersPawns)
	{
		if (elem->PlayerPawn->Live)
		{
			++CountCharatersAtRange;
			CharactersAtRange.Add(elem);
		}
	}

	int32 TargetLock = GetRandomCombatValue(CountCharatersAtRange) - 1;
	Dice = GetRandomCombatValue(10);
	int32 EA = Enemy->CurrentRangeAttack * Dice;
	Enemy->CurrentTarget = CharactersAtRange[TargetLock]->PlayerPawn;
	Dice = GetRandomCombatValue(10);
	int32 PD = CharactersAtRange[TargetLock]->PlayerPawn->CurrentDefence * Dice;

	if (EA <= PD){
		if (EA > (PD / 2)){
			Enemy->ShotResult = 1;
		}
		else
			Enemy->ShotResult = 2;
	}
	else
		Enemy->ShotResult = 0;
}

void UBattleSystem::MagicCombat(ACHEnemyCharacter* Enemy, int32 SpellIndx) 
{
	Enemy->CastingSpellIndx = SpellIndx;
	if (Enemy->KnownSpells[SpellIndx]->SpellData.TargetType == ESpellTargetType::SingleEnemy)
	{
		TArray<UCombatCharacterWrapper*> CharactersAtRange;
		int32 CountCharatersAtRange = 0;

		for (const auto& elem : CharactersPawns)
		{
			if (elem->PlayerPawn->Live)
			{
				++CountCharatersAtRange;
				CharactersAtRange.Add(elem);
			}
		}

		int32 TargetLock = GetRandomCombatValue(CountCharatersAtRange) - 1;
		Enemy->CurrentTarget = CharactersAtRange[TargetLock]->PlayerPawn;
	}

	Enemy->NeedCastAttackSpell = true;
}


void UBattleSystem::EnemyShoot(ACHEnemyCharacter* Enemy, int32 ShotResult)
{
	if (!Enemy->CurrentTarget)
		return;

	FString tempStr = TEXT(" стреляет в героя по имени ");
	FString AttackResMiss = TEXT(" и промахивается.");
	FString AttackResHit = TEXT(" и наносит ");
	FString AttackResDammage = TEXT(" урона.");

	FString WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *Enemy->Name);
	FString WrappedString2 = FormatLogName(Enemy->CurrentTarget->Name, Enemy->CurrentTarget->Position);

	if (ShotResult > 0)
	{
		Enemy->CurrentTarget->ChangeStamina(-DodgeStaminaCost);
		HUD->BtLog(WrappedString1 + tempStr + WrappedString2 + AttackResMiss);
	}
	else
	{
		if (PartyBuffs->GetPartyBuffPower(EPartyBuffType::MissileShield) > 0)
		{
			Dice = GetRandomCombatValue(10);
			if (Dice > 5)
			{
				FString FullLog = FString::Printf(TEXT("%s стреляет в %s"), *WrappedString1, *WrappedString2);

				HUD->BtLog(FullLog);

				FullLog = FString::Printf(TEXT("Отражено защитой от снарядов!"));
				HUD->BtLog(FullLog);
				NextFighterTurn();
				return;
			}
			
		}
		float RangeDamage = Enemy->CalculateRandomizedDamage(Enemy->CurrentRangeDamage) * Enemy->RangeDamageModifier;
		Enemy->CurrentTarget->ChangeHealth(-RangeDamage);
		Enemy->CurrentTarget->ChangeStamina(-ReciveAttackStaminaCost);
		HUD->BtLog(WrappedString1 + tempStr + WrappedString2 + AttackResHit + FString::FromInt(RangeDamage) + AttackResDammage);
	}
	NextFighterTurn();
}

void UBattleSystem::EnemyAttackMagicEnd(ACHEnemyCharacter* Enemy, int32 CastResult)
{
	USpellDataAsset* CurrentSpell = Enemy->KnownSpells[Enemy->CastingSpellIndx];
	FString WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *Enemy->Name);

	Enemy->CastingSpellLevel = Enemy->CalculateSpellPower(CurrentSpell->SpellData.SpellLevel);
	float RequiredMana = CurrentSpell->SpellData.ManaCost * Enemy->CastingSpellLevel;
	Enemy->ChangeMana(-RequiredMana);

	if (CastResult == 0)
	{
		if (CurrentSpell->SpellData.TargetType == ESpellTargetType::SingleEnemy)
		{
			int32 MinMagicDamage = CurrentSpell->SpellData.MinPower * Enemy->CastingSpellLevel;
			int32 MaxMagicDamage = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;
			int32 CurrentMagicDamage = FMath ::RandRange(MinMagicDamage, MaxMagicDamage);
			CurrentMagicDamage *= 0.5;

			if (CurrentMagicDamage > 0)
			{
				CurrentMagicDamage = Enemy->TakeDamage(CurrentMagicDamage, CurrentSpell->SpellData.SpellDamageType, nullptr);

				FString FullLog = FString::Printf(TEXT("%s плетёт %s, но ошибается и заклинание бьёт по нему и наносит %d урона"),
					*WrappedString1, *CurrentSpell->SpellData.SpellName.ToString(), CurrentMagicDamage);
				HUD->BtLog(FullLog);
			}

			if (CurrentSpell->SpellData.StatusEffectsToApply.Num() > 0)
			{
				FString FullLog = FString::Printf(TEXT("%s ошибается в плетении заклинания, и оно бьёт по нему."), *WrappedString1);
				HUD->BtLog(FullLog);
				TryApplySpellEffectsToEnemy(CurrentSpell->SpellData, Enemy->CastingSpellLevel, Enemy, nullptr);
				Enemy->UpdateCombatQualities();
			}
		}

		if (CurrentSpell->SpellData.TargetType == ESpellTargetType::RadialSplash)
		{
			FVector BlastEpicenter = Enemy->GetActorLocation();
			float ExplosionRadius = CurrentSpell->SpellData.EffectRadius;
			FString FullLog = FString::Printf(TEXT("%s ошибается в плетении заклинания, и оно бьёт по нему."), *WrappedString1);
			HUD->BtLog(FullLog);

			for (const auto& elem : Fighters)
			{
				if (elem->WType == 'E' && elem->EnemyCharacter)
				{
					float Distance = FVector::Dist(BlastEpicenter, elem->EnemyCharacter->GetActorLocation());
					if (Distance <= ExplosionRadius)
					{
						int32 MinMagicDamage = CurrentSpell->SpellData.MinPower * Enemy->CastingSpellLevel;
						int32 MaxMagicDamage = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;
						int32 CurrentMagicDamage = FMath ::RandRange(MinMagicDamage, MaxMagicDamage);
						CurrentMagicDamage *= 0.5;

						if (CurrentMagicDamage > 0)
						{
							CurrentMagicDamage = elem->EnemyCharacter->TakeDamage(CurrentMagicDamage, CurrentSpell->SpellData.SpellDamageType, nullptr);
							elem->EnemyCharacter->ChangeStamina(-ReciveAttackStaminaCost);

							FString WrappedString2 = FString::Printf(TEXT("<Red>%s</>"), *elem->EnemyCharacter->Name);
							FullLog = FString::Printf(TEXT("%s получает %d урона."), *WrappedString2, CurrentMagicDamage);
							HUD->BtLog(FullLog);
						}

						if (CurrentSpell->SpellData.StatusEffectsToApply.Num() > 0)
						{
							TryApplySpellEffectsToEnemy(CurrentSpell->SpellData, Enemy->CastingSpellLevel, elem->EnemyCharacter, nullptr);
						}
					}
				}
			}
		}

		if (CurrentSpell->SpellData.TargetType == ESpellTargetType::ConeSector)
		{
			FString FullLog = FString::Printf(TEXT("%s ошибается в плетении заклинания, и оно бьёт куда попало, цепляя своих."), *WrappedString1);
			HUD->BtLog(FullLog);

			FVector ConeDirection = Enemy->PlannedSectorDirection.Vector();
			FVector CasterPos = Enemy->GetActorLocation();

			float MaxConeDistance = 2000.0f; // Заданная дальность для секторных заклинаний
			float MaxConeAngle = 35.0f;		 // Заданный угол отклонения от центра

			for (const auto& elem : Fighters)
			{
				if (elem->WType == 'E' && elem->EnemyCharacter)
				{
					FVector EnemyPos = elem->EnemyCharacter->GetActorLocation();

					float Distance = FVector::Dist(CasterPos, EnemyPos);

					if (Distance <= MaxConeDistance)
					{
						FVector DirToEnemy = (EnemyPos - CasterPos).GetSafeNormal();

						// Шаг В. Математика конуса: Скалярное произведение векторов (Dot Product)
						float DotProduct = FVector::DotProduct(ConeDirection, DirToEnemy);

						// Превращаем косинус в обычные человеческие градусы через арккосинус
						float Angle = FMath::RadiansToDegrees(FMath::Acos(DotProduct));

						if (Angle <= MaxConeAngle)
						{
							int32 MinMagicDamage = CurrentSpell->SpellData.MinPower * Enemy->CastingSpellLevel;
							int32 MaxMagicDamage = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;
							int32 CurrentMagicDamage = FMath ::RandRange(MinMagicDamage, MaxMagicDamage);

							if (CurrentMagicDamage > 0)
							{
								CurrentMagicDamage = elem->EnemyCharacter->TakeDamage(
									CurrentMagicDamage, CurrentSpell->SpellData.SpellDamageType, nullptr);
								elem->EnemyCharacter->ChangeStamina(-ReciveAttackStaminaCost);

								WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *elem->EnemyCharacter->Name);
								FullLog = FString::Printf(TEXT("%s получает %d урона."), *WrappedString1, CurrentMagicDamage);
								HUD->BtLog(FullLog);
							}

							if (CurrentSpell->SpellData.StatusEffectsToApply.Num() > 0)
							{
								TryApplySpellEffectsToEnemy(
									CurrentSpell->SpellData, Enemy->CastingSpellLevel, elem->EnemyCharacter, nullptr);
							}
						}
					}
				}
			}
		}

		if (CurrentSpell->SpellData.TargetType == ESpellTargetType::EnemyGroup)
		{
			FString FullLog = FString::Printf(TEXT("%s ошибается в плетении заклинания, и оно бьёт по своим."), *WrappedString1);
			HUD->BtLog(FullLog);

			int32 GroupId = Enemy->EnemyGroupID;

			for (const auto& elem : Fighters)
			{
				if (elem->WType == 'E' && elem->EnemyCharacter)
				{
					if (elem->EnemyCharacter->EnemyGroupID == GroupId)
					{
						int32 MinMagicDamage = CurrentSpell->SpellData.MinPower * Enemy->CastingSpellLevel;
						int32 MaxMagicDamage = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;
						int32 CurrentMagicDamage = FMath ::RandRange(MinMagicDamage, MaxMagicDamage);

						if (CurrentMagicDamage > 0)
						{
							CurrentMagicDamage =
								elem->EnemyCharacter->TakeDamage(CurrentMagicDamage, CurrentSpell->SpellData.SpellDamageType, nullptr);
							elem->EnemyCharacter->ChangeStamina(-ReciveAttackStaminaCost);

							WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *elem->EnemyCharacter->Name);
							FullLog = FString::Printf(TEXT("%s получает %d урона."), *WrappedString1, CurrentMagicDamage);
							HUD->BtLog(FullLog);
						}

						if (CurrentSpell->SpellData.StatusEffectsToApply.Num() > 0)
						{
							TryApplySpellEffectsToEnemy(CurrentSpell->SpellData, Enemy->CastingSpellLevel, elem->EnemyCharacter, nullptr);
						}
					}
				}
			}
		}

		if (CurrentSpell->SpellData.TargetType == ESpellTargetType::AllEnemies)
		{
			FString FullLog = FString::Printf(TEXT("%s ошибается в плетении заклинания, и оно бьёт по своим."), *WrappedString1);
			HUD->BtLog(FullLog);

			const FVector CasterLocation = Enemy->GetActorLocation();
			// Возводим радиус в квадрат один раз до цикла для оптимизации
			const float MaxDistanceSquared = FMath::Square(CurrentSpell->SpellData.MaxCastDistance);

			for (const auto& elem : Fighters)
			{
				if (elem->WType == 'E' && elem->EnemyCharacter)
				{
					const float DistSq = FVector::DistSquared(CasterLocation, elem->EnemyCharacter->GetActorLocation());
					if (DistSq <= MaxDistanceSquared)
					{
						int32 MinMagicDamage = CurrentSpell->SpellData.MinPower * Enemy->CastingSpellLevel;
						int32 MaxMagicDamage = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;
						int32 CurrentMagicDamage = FMath ::RandRange(MinMagicDamage, MaxMagicDamage);

						if (CurrentMagicDamage > 0)
						{
							CurrentMagicDamage =
								elem->EnemyCharacter->TakeDamage(CurrentMagicDamage, CurrentSpell->SpellData.SpellDamageType, nullptr);
							elem->EnemyCharacter->ChangeStamina(-ReciveAttackStaminaCost);

							WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *elem->EnemyCharacter->Name);
							FullLog = FString::Printf(TEXT("%s получает %d урона."), *WrappedString1, CurrentMagicDamage);
							HUD->BtLog(FullLog);
						}

						if (CurrentSpell->SpellData.StatusEffectsToApply.Num() > 0)
						{
							TryApplySpellEffectsToEnemy(CurrentSpell->SpellData, Enemy->CastingSpellLevel, elem->EnemyCharacter, nullptr);
						}
					}
				}
			}
		}

		if (CurrentSpell->SpellData.TargetType == ESpellTargetType::SingleAlly ||
			CurrentSpell->SpellData.TargetType == ESpellTargetType::GroupAllies ||
			CurrentSpell->SpellData.TargetType == ESpellTargetType::AllAllies)
		{
			FString Fulllog = FString::Printf(TEXT("%s плетёт %s, но ошибается."), *WrappedString1, *CurrentSpell->SpellData.SpellName.ToString());
			HUD->BtLog(Fulllog);	
		}
	}

	if (CastResult == 1)
	{
		FString Fulllog = FString::Printf(TEXT("%s плетёт %s, но ошибается."), *WrappedString1, *CurrentSpell->SpellData.SpellName.ToString());
		HUD->BtLog(Fulllog);		
	}

	if (CastResult == 2)
	{
		if (CurrentSpell->SpellData.TargetType == ESpellTargetType::SingleEnemy)
		{
			if (!Enemy->CurrentTarget)
				return;

			FString WrappedString2 = FormatLogName(Enemy->CurrentTarget->Name, Enemy->CurrentTarget->Position);

			int32 MinMagicDamage = CurrentSpell->SpellData.MinPower * Enemy->CastingSpellLevel;
			int32 MaxMagicDamage = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;
			int32 CurrentMagicDamage = FMath ::RandRange(MinMagicDamage, MaxMagicDamage);

			FString FullLog = FString::Printf(TEXT("%s плетёт %s."), *WrappedString1, *CurrentSpell->SpellData.SpellName.ToString());
			HUD->BtLog(FullLog);

			if (CurrentMagicDamage > 0)
			{
				CurrentMagicDamage = Enemy->CurrentTarget->TakeDamage(CurrentMagicDamage, CurrentSpell->SpellData.SpellDamageType, Enemy);

				FullLog = FString::Printf(TEXT("%s получает %d урона"), *WrappedString2, CurrentMagicDamage);
				HUD->BtLog(FullLog);
			}

			if (CurrentSpell->SpellData.StatusEffectsToApply.Num() > 0)
			{				
				TryApplySpellEffectsToPlayer(CurrentSpell->SpellData, Enemy->CastingSpellLevel, Enemy->CurrentTarget, Enemy);
			}
		}

		if (CurrentSpell->SpellData.TargetType == ESpellTargetType::RadialSplash)
		{

			FString FullLog = FString::Printf(TEXT("%s плетёт %s."), *WrappedString1, *CurrentSpell->SpellData.SpellName.ToString());
			HUD->BtLog(FullLog);

			FVector BlastEpicenter = Enemy->PlannedRadialCenter;
			float ExplosionRadius = CurrentSpell->SpellData.EffectRadius;
			float Distance = FVector::Dist(BlastEpicenter, GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation());

			if (Distance <= ExplosionRadius)
			{
				for (const auto& elem : CharactersPawns)
				{
					if (elem->PlayerPawn->Char_Exist && elem->PlayerPawn->Live)
					{
						int32 MinMagicDamage = CurrentSpell->SpellData.MinPower * Enemy->CastingSpellLevel;
						int32 MaxMagicDamage = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;
						int32 CurrentMagicDamage = FMath ::RandRange(MinMagicDamage, MaxMagicDamage);
						CurrentMagicDamage *= 0.5;

						if (CurrentMagicDamage > 0)
						{
							elem->PlayerPawn->TakeDamage(CurrentMagicDamage, CurrentSpell->SpellData.SpellDamageType, Enemy);

							WrappedString1 = FormatLogName(elem->PlayerPawn->Name, elem->PlayerPawn->Position);
							FullLog = FString::Printf(TEXT("%s получает %d урона."), *WrappedString1, CurrentMagicDamage);
							HUD->BtLog(FullLog);
						}

						if (CurrentSpell->SpellData.StatusEffectsToApply.Num() > 0)
						{
							TryApplySpellEffectsToPlayer(CurrentSpell->SpellData, Enemy->CastingSpellLevel, elem->PlayerPawn, Enemy);
						}
					}
				}
			}
			
		}

		if (CurrentSpell->SpellData.TargetType == ESpellTargetType::ConeSector)
		{

			FString FullLog = FString::Printf(TEXT("%s плетёт %s."), *WrappedString1, *CurrentSpell->SpellData.SpellName.ToString());
			HUD->BtLog(FullLog);			

			for (const auto& elem : CharactersPawns)
			{
				if (elem->PlayerPawn->Char_Exist && elem->PlayerPawn->Live)
				{
					int32 MinMagicDamage = CurrentSpell->SpellData.MinPower * Enemy->CastingSpellLevel;
					int32 MaxMagicDamage = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;
					int32 CurrentMagicDamage = FMath ::RandRange(MinMagicDamage, MaxMagicDamage);
					CurrentMagicDamage *= 0.5;

					if (CurrentMagicDamage > 0)
					{
						elem->PlayerPawn->TakeDamage(CurrentMagicDamage, CurrentSpell->SpellData.SpellDamageType, Enemy);

						WrappedString1 = FormatLogName(elem->PlayerPawn->Name, elem->PlayerPawn->Position);
						FullLog = FString::Printf(TEXT("%s получает %d урона."), *WrappedString1, CurrentMagicDamage);
						HUD->BtLog(FullLog);
					}

					if (CurrentSpell->SpellData.StatusEffectsToApply.Num() > 0)
					{
						TryApplySpellEffectsToPlayer(CurrentSpell->SpellData, Enemy->CastingSpellLevel, elem->PlayerPawn, Enemy);
					}
				}
			}

		}

		if (CurrentSpell->SpellData.TargetType == ESpellTargetType::EnemyGroup ||
			CurrentSpell->SpellData.TargetType == ESpellTargetType::AllEnemies)
		{
			FString FullLog = FString::Printf(TEXT("%s плетёт %s."), *WrappedString1, *CurrentSpell->SpellData.SpellName.ToString());
			HUD->BtLog(FullLog);

			for (const auto& elem : CharactersPawns)
			{
				if (elem->PlayerPawn->Char_Exist && elem->PlayerPawn->Live)
				{
					int32 MinMagicDamage = CurrentSpell->SpellData.MinPower * Enemy->CastingSpellLevel;
					int32 MaxMagicDamage = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;
					int32 CurrentMagicDamage = FMath ::RandRange(MinMagicDamage, MaxMagicDamage);
					CurrentMagicDamage *= 0.5;

					if (CurrentMagicDamage > 0)
					{
						elem->PlayerPawn->TakeDamage(CurrentMagicDamage, CurrentSpell->SpellData.SpellDamageType, Enemy);

						WrappedString1 = FormatLogName(elem->PlayerPawn->Name, elem->PlayerPawn->Position);
						FullLog = FString::Printf(TEXT("%s получает %d урона."), *WrappedString1, CurrentMagicDamage);
						HUD->BtLog(FullLog);
					}

					if (CurrentSpell->SpellData.StatusEffectsToApply.Num() > 0)
					{
						TryApplySpellEffectsToPlayer(CurrentSpell->SpellData, Enemy->CastingSpellLevel, elem->PlayerPawn, Enemy);
					}
				}
			}
		}

		if (CurrentSpell->SpellData.TargetType == ESpellTargetType::SingleAlly)
		{

			FString SFullLog = FString::Printf(TEXT("%s плетёт %s."), *WrappedString1, *CurrentSpell->SpellData.SpellName.ToString());
			HUD->BtLog(SFullLog);

			if (CurrentSpell->SpellData.PositiveEffect == EAllySpellEffectType::Healing)
			{
				int32 MinMagicHealing = CurrentSpell->SpellData.MinPower * Enemy->CastingSpellLevel;
				int32 MaxMagicHealing = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;
				int32 CurrentMagicHealing = FMath ::RandRange(MinMagicHealing, MaxMagicHealing);

				Enemy->ChosenAlly->ChangeHealth(CurrentMagicHealing);

				WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *Enemy->ChosenAlly->Name);
				FString FullLog = FString::Printf(TEXT("%s восстанавливает %d здоровья."), *WrappedString1, CurrentMagicHealing);
				HUD->BtLog(FullLog);
			}

			if (CurrentSpell->SpellData.PositiveEffect == EAllySpellEffectType::Rest)
			{
				int32 MinMagicRest = CurrentSpell->SpellData.MinPower * Enemy->CastingSpellLevel;
				int32 MaxMagicRest = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;
				int32 CurrentMagicRest = FMath ::RandRange(MinMagicRest, MaxMagicRest);

				Enemy->ChosenAlly->ChangeStamina(CurrentMagicRest);

				WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *Enemy->ChosenAlly->Name);
				FString FullLog = FString::Printf(TEXT("%s востанавливает %d выносливости."), *WrappedString1, CurrentMagicRest);
				HUD->BtLog(FullLog);
			}

			if (CurrentSpell->SpellData.PositiveEffect == EAllySpellEffectType::ManaRegen)
			{
				int32 MinMagicManaRegen = CurrentSpell->SpellData.MinPower * Enemy->CastingSpellLevel;
				int32 MaxMagicManaRegen = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;
				int32 CurrentMagicManaRegen = FMath ::RandRange(MinMagicManaRegen, MaxMagicManaRegen);

				Enemy->ChosenAlly->ChangeMana(CurrentMagicManaRegen);

				WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *Enemy->ChosenAlly->Name);
				FString FullLog = FString::Printf(TEXT("%s востанавливает %d магической энергии."), *WrappedString1, CurrentMagicManaRegen);
				HUD->BtLog(FullLog);
			}

			if (CurrentSpell->SpellData.PositiveEffect == EAllySpellEffectType::CureNegative)
			{				
				int32 CurrentMagicCurePower = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;

				WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *Enemy->ChosenAlly->Name);

				Enemy->ChosenAlly->CureStatusEffect(EStatusEffectType::Bleed, CurrentMagicCurePower, WrappedString1);
				Enemy->ChosenAlly->CureStatusEffect(EStatusEffectType::Irritation, CurrentMagicCurePower, WrappedString1);
				Enemy->ChosenAlly->CureStatusEffect(EStatusEffectType::Malaise, CurrentMagicCurePower, WrappedString1);				
			}

			if (CurrentSpell->SpellData.PositiveEffect == EAllySpellEffectType::BringToConsciousness)
			{
				int32 CurrentMagicCurePower = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;

				WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *Enemy->ChosenAlly->Name);
				Enemy->ChosenAlly->ChangeStamina(25);

				Enemy->ChosenAlly->CureStatusEffect(EStatusEffectType::Stun, CurrentMagicCurePower, WrappedString1);
				Enemy->ChosenAlly->CureStatusEffect(EStatusEffectType::Sleep, CurrentMagicCurePower, WrappedString1);
			}

			if (CurrentSpell->SpellData.PositiveEffect == EAllySpellEffectType::CureParalysis)
			{
				int32 CurrentMagicCurePower = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;

				WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *Enemy->ChosenAlly->Name);

				Enemy->ChosenAlly->CureStatusEffect(EStatusEffectType::Paralysis, CurrentMagicCurePower, WrappedString1);
			}

			if (CurrentSpell->SpellData.PositiveEffect == EAllySpellEffectType::Antidote)
			{
				int32 CurrentMagicCurePower = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;

				WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *Enemy->ChosenAlly->Name);

				Enemy->ChosenAlly->CureStatusEffect(EStatusEffectType::Poison, CurrentMagicCurePower, WrappedString1);
			}

			if (CurrentSpell->SpellData.PositiveEffect == EAllySpellEffectType::CureBlindness)
			{
				int32 CurrentMagicCurePower = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;

				WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *Enemy->ChosenAlly->Name);

				Enemy->ChosenAlly->CureStatusEffect(EStatusEffectType::Blind, CurrentMagicCurePower, WrappedString1);
			}
		}

		if (CurrentSpell->SpellData.TargetType == ESpellTargetType::GroupAllies)
		{
			FString FullLog = FString::Printf(TEXT("%s плетёт %s"), *WrappedString1, *CurrentSpell->SpellData.SpellName.ToString());
			HUD->BtLog(FullLog);

			int32 GroupId = Enemy->EnemyGroupID;

			for (const auto& elem : Fighters)
			{
				if (elem->WType == 'E' && elem->EnemyCharacter)
				{
					if (elem->EnemyCharacter->EnemyGroupID == GroupId)
					{
						if (CurrentSpell->SpellData.PositiveEffect == EAllySpellEffectType::Healing)
						{
							int32 MinMagicHealing = CurrentSpell->SpellData.MinPower * Enemy->CastingSpellLevel;
							int32 MaxMagicHealing = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;
							int32 CurrentMagicHealing = FMath ::RandRange(MinMagicHealing, MaxMagicHealing);

							elem->EnemyCharacter->ChangeHealth(CurrentMagicHealing);

							WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *elem->EnemyCharacter->Name);
							FullLog = FString::Printf(TEXT("%s восстанавливает %d здоровья."), *WrappedString1, CurrentMagicHealing);
							HUD->BtLog(FullLog);
						}

						if (CurrentSpell->SpellData.PositiveEffect == EAllySpellEffectType::Rest)
						{
							int32 MinMagicRest = CurrentSpell->SpellData.MinPower * Enemy->CastingSpellLevel;
							int32 MaxMagicRest = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;
							int32 CurrentMagicRest = FMath ::RandRange(MinMagicRest, MaxMagicRest);

							elem->EnemyCharacter->ChangeStamina(CurrentMagicRest);

							WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *elem->EnemyCharacter->Name);
							FullLog = FString::Printf(TEXT("%s востанавливает %d выносливости."), *WrappedString1, CurrentMagicRest);
							HUD->BtLog(FullLog);
						}

						if (CurrentSpell->SpellData.PositiveEffect == EAllySpellEffectType::ManaRegen)
						{
							int32 MinMagicManaRegen = CurrentSpell->SpellData.MinPower * Enemy->CastingSpellLevel;
							int32 MaxMagicManaRegen = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;
							int32 CurrentMagicManaRegen = FMath ::RandRange(MinMagicManaRegen, MaxMagicManaRegen);

							elem->EnemyCharacter->ChangeMana(CurrentMagicManaRegen);

							WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *elem->EnemyCharacter->Name);
							FullLog = FString::Printf(TEXT("%s востанавливает %d магической энергии."), *WrappedString1, CurrentMagicManaRegen);
							HUD->BtLog(FullLog);
						}

						if (CurrentSpell->SpellData.PositiveEffect == EAllySpellEffectType::CureNegative)
						{
							int32 CurrentMagicCurePower = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;

							WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *elem->EnemyCharacter->Name);

							elem->EnemyCharacter->CureStatusEffect(EStatusEffectType::Bleed, CurrentMagicCurePower, WrappedString1);
							elem->EnemyCharacter->CureStatusEffect(EStatusEffectType::Irritation, CurrentMagicCurePower, WrappedString1);
							elem->EnemyCharacter->CureStatusEffect(EStatusEffectType::Malaise, CurrentMagicCurePower, WrappedString1);
						}

						if (CurrentSpell->SpellData.PositiveEffect == EAllySpellEffectType::BringToConsciousness)
						{
							int32 CurrentMagicCurePower = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;

							WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *elem->EnemyCharacter->Name);
							elem->EnemyCharacter->ChangeStamina(25);

							elem->EnemyCharacter->CureStatusEffect(EStatusEffectType::Stun, CurrentMagicCurePower, WrappedString1);
							elem->EnemyCharacter->CureStatusEffect(EStatusEffectType::Sleep, CurrentMagicCurePower, WrappedString1);
						}

						if (CurrentSpell->SpellData.PositiveEffect == EAllySpellEffectType::CureParalysis)
						{
							int32 CurrentMagicCurePower = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;

							WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *elem->EnemyCharacter->Name);

							elem->EnemyCharacter->CureStatusEffect(EStatusEffectType::Paralysis, CurrentMagicCurePower, WrappedString1);
						}

						if (CurrentSpell->SpellData.PositiveEffect == EAllySpellEffectType::Antidote)
						{
							int32 CurrentMagicCurePower = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;

							WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *elem->EnemyCharacter->Name);

							elem->EnemyCharacter->CureStatusEffect(EStatusEffectType::Poison, CurrentMagicCurePower, WrappedString1);
						}

						if (CurrentSpell->SpellData.PositiveEffect == EAllySpellEffectType::CureBlindness)
						{
							int32 CurrentMagicCurePower = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;

							WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *elem->EnemyCharacter->Name);

							elem->EnemyCharacter->CureStatusEffect(EStatusEffectType::Blind, CurrentMagicCurePower, WrappedString1);
						}
					}
				}
			}
		}

		if (CurrentSpell->SpellData.TargetType == ESpellTargetType::AllAllies)
		{
			FString FullLog = FString::Printf(TEXT("%s плетёт %s"), *WrappedString1, *CurrentSpell->SpellData.SpellName.ToString());
			HUD->BtLog(FullLog);

			for (const auto& elem : Fighters)
			{
				if (elem->WType == 'E')
				{
					
					if (CurrentSpell->SpellData.PositiveEffect == EAllySpellEffectType::Healing)
					{
						int32 MinMagicHealing = CurrentSpell->SpellData.MinPower * Enemy->CastingSpellLevel;
						int32 MaxMagicHealing = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;
						int32 CurrentMagicHealing = FMath ::RandRange(MinMagicHealing, MaxMagicHealing);

						elem->EnemyCharacter->ChangeHealth(CurrentMagicHealing);

						WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *elem->EnemyCharacter->Name);
						FullLog = FString::Printf(TEXT("%s восстанавливает %d здоровья."), *WrappedString1, CurrentMagicHealing);
						HUD->BtLog(FullLog);
					}

					if (CurrentSpell->SpellData.PositiveEffect == EAllySpellEffectType::Rest)
					{
						int32 MinMagicRest = CurrentSpell->SpellData.MinPower * Enemy->CastingSpellLevel;
						int32 MaxMagicRest = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;
						int32 CurrentMagicRest = FMath ::RandRange(MinMagicRest, MaxMagicRest);

						elem->EnemyCharacter->ChangeStamina(CurrentMagicRest);

						WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *elem->EnemyCharacter->Name);
						FullLog = FString::Printf(TEXT("%s востанавливает %d выносливости."), *WrappedString1, CurrentMagicRest);
						HUD->BtLog(FullLog);
					}

					if (CurrentSpell->SpellData.PositiveEffect == EAllySpellEffectType::ManaRegen)
					{
						int32 MinMagicManaRegen = CurrentSpell->SpellData.MinPower * Enemy->CastingSpellLevel;
						int32 MaxMagicManaRegen = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;
						int32 CurrentMagicManaRegen = FMath ::RandRange(MinMagicManaRegen, MaxMagicManaRegen);

						elem->EnemyCharacter->ChangeMana(CurrentMagicManaRegen);

						WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *elem->EnemyCharacter->Name);
						FullLog = FString::Printf(TEXT("%s востанавливает %d магической энергии."), *WrappedString1, CurrentMagicManaRegen);
						HUD->BtLog(FullLog);
					}

					if (CurrentSpell->SpellData.PositiveEffect == EAllySpellEffectType::CureNegative)
					{
						int32 CurrentMagicCurePower = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;

						WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *elem->EnemyCharacter->Name);

						elem->EnemyCharacter->CureStatusEffect(EStatusEffectType::Bleed, CurrentMagicCurePower, WrappedString1);
						elem->EnemyCharacter->CureStatusEffect(EStatusEffectType::Irritation, CurrentMagicCurePower, WrappedString1);
						elem->EnemyCharacter->CureStatusEffect(EStatusEffectType::Malaise, CurrentMagicCurePower, WrappedString1);
					}

					if (CurrentSpell->SpellData.PositiveEffect == EAllySpellEffectType::BringToConsciousness)
					{
						int32 CurrentMagicCurePower = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;

						WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *elem->EnemyCharacter->Name);
						elem->EnemyCharacter->ChangeStamina(25);

						elem->EnemyCharacter->CureStatusEffect(EStatusEffectType::Stun, CurrentMagicCurePower, WrappedString1);
						elem->EnemyCharacter->CureStatusEffect(EStatusEffectType::Sleep, CurrentMagicCurePower, WrappedString1);
					}

					if (CurrentSpell->SpellData.PositiveEffect == EAllySpellEffectType::CureParalysis)
					{
						int32 CurrentMagicCurePower = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;

						WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *elem->EnemyCharacter->Name);

						elem->EnemyCharacter->CureStatusEffect(EStatusEffectType::Paralysis, CurrentMagicCurePower, WrappedString1);
					}

					if (CurrentSpell->SpellData.PositiveEffect == EAllySpellEffectType::Antidote)
					{
						int32 CurrentMagicCurePower = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;

						WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *elem->EnemyCharacter->Name);

						elem->EnemyCharacter->CureStatusEffect(EStatusEffectType::Poison, CurrentMagicCurePower, WrappedString1);
					}

					if (CurrentSpell->SpellData.PositiveEffect == EAllySpellEffectType::CureBlindness)
					{
						int32 CurrentMagicCurePower = CurrentSpell->SpellData.MaxPower * Enemy->CastingSpellLevel;

						WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *elem->EnemyCharacter->Name);

						elem->EnemyCharacter->CureStatusEffect(EStatusEffectType::Blind, CurrentMagicCurePower, WrappedString1);
					}					
				}
			}
		}

	}
	NextFighterTurn();
}


void UBattleSystem::EnemyUnconsciousMessage(const ACHEnemyCharacter* Enemy) 
{
	FString TempStr = TEXT(" теряет сознание от усталости.");

	FString WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *Enemy->Name);
	HUD->BtLog(WrappedString1 + TempStr);
}


bool UBattleSystem::CheckPlayerTarget(ACHEnemyCharacter* Enemy, AP_Character* Character)
{
	if (!Enemy || !Character)
		return false;
	
	ResetFormation();
	SetFormation();

	EFormationSide EnemyPosition = GetEnemyRelativePosition(Character->ChosenEnemy);

	if (EnemyPosition == EFormationSide::Front)
	{
		if (Character->Formation == 2)
			return true;

		if (Character->Formation == 1 || Character->Formation == 3 || Character->Formation == 4)
		{
			if (!FormationFront || Character->PlayerMeleeRangeType == 2)
				return true;			
		}
		else
		{
			if (!FormationCentre && !FormationLeft && !FormationRight)
				return true;
			else if (!FormationFront && Character->PlayerMeleeRangeType == 2)
				return true;
			else
				return false;
		}
	}

	if (EnemyPosition == EFormationSide::Left)
	{
		if (Character->Formation == 3)
			return true;

		if (Character->Formation == 1 || Character->Formation == 2 || Character->Formation == 5)
		{
			if (!FormationLeft || Character->PlayerMeleeRangeType == 2)
				return true;
		}
		else
		{
			if (!FormationCentre && !FormationRear && !FormationFront)
				return true;
			else if (!FormationLeft && Character->PlayerMeleeRangeType == 2)
				return true;
			else
				return false;
		}
	}

	if (EnemyPosition == EFormationSide::Right)
	{
		if (Character->Formation == 4)
			return true;

		if (Character->Formation == 1 || Character->Formation == 2 || Character->Formation == 5)
		{
			if (!FormationRight || Character->PlayerMeleeRangeType == 2)
				return true;
		}
		else
		{
			if (!FormationCentre && !FormationLeft && !FormationRight)
				return true;
			else if (!FormationRight && Character->PlayerMeleeRangeType == 2)
				return true;
			else
				return false;
		}
	}

	if (EnemyPosition == EFormationSide::Back)
	{
		if (Character->Formation == 5)
			return true;

		if (Character->Formation == 1 || Character->Formation == 3 || Character->Formation == 4)
		{
			if (!FormationRear || Character->PlayerMeleeRangeType == 2)
				return true;
		}
		else
		{
			if (!FormationCentre && !FormationLeft && !FormationRight)
				return true;
			else if (!FormationRear && Character->PlayerMeleeRangeType == 2)
				return true;
			else
				return false;
		}
	}
	return false;
}

void UBattleSystem::PlayerAttack(ACHEnemyCharacter* Enemy, AP_Character* Character) {

	if (!Character || !Character->ChosenEnemy)
	{
		NextFighterTurn();
		return;
	}

	Dice = GetRandomCombatValue(10);
	int32 PA = Character->CurrentAttack * Dice;
	Dice = GetRandomCombatValue(10);
	int32 ED = Enemy->CurrentDefence * Dice;

	FString tempStr = TEXT(" атакует врага, по имени ");
	FString AttackResMiss = TEXT(" и промахивается.");
	FString AttackResHit = TEXT(" и наносит ");
	FString AttackResDammage = TEXT(" урона.");

	FString WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *Enemy->Name);
	FString WrappedString2 =
		FormatLogName(Character->Name, Character->Position);

	Character->ChangeStamina(-AttackStaminaCost);

	if (PA <= ED)
	{
		Enemy->ChangeStamina(-DodgeStaminaCost);
		HUD->BtLog(WrappedString2 + tempStr + WrappedString1 + AttackResMiss);
	}
	else
	{
		int32 CurrentDamage = FMath::RandRange(Character->CurrentMinDamage, Character->CurrentMaxDamage);
		CurrentDamage = Enemy->TakeDamage(CurrentDamage, EDamageType::Physical, Character);
		Enemy->ChangeStamina(-ReciveAttackStaminaCost);
		HUD->BtLog(WrappedString2 + tempStr + WrappedString1 + AttackResHit + FString::FromInt(CurrentDamage) + AttackResDammage);
	}

	if (Character->SecondMeleeWeapon && Character->ChosenEnemy)
	{
		OnPlayerSecondWeaponAttack.Broadcast(Character->Position, Character->ChosenEnemy);
	}
	else
		NextFighterTurn();
	
}

void UBattleSystem::PlayerSecondWeaponAttack(ACHEnemyCharacter* Enemy, AP_Character* Character)
{

	if (!Character || !Character->ChosenEnemy)
	{
		NextFighterTurn();
		return;
	}

	Dice = GetRandomCombatValue(10);
	int32 PA = Character->CurrentAttack * Dice;
	Dice = GetRandomCombatValue(10);
	int32 ED = Enemy->CurrentDefence * Dice;

	FString tempStr = TEXT(" атакует врага, по имени ");
	FString AttackResMiss = TEXT(" и промахивается.");
	FString AttackResHit = TEXT(" и наносит ");
	FString AttackResDammage = TEXT(" урона.");

	FString WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *Enemy->Name);
	FString WrappedString2 = FormatLogName(Character->Name, Character->Position);

	Character->ChangeStamina(-AttackStaminaCost);

	if (PA <= ED)
	{
		Enemy->ChangeStamina(-DodgeStaminaCost);
		HUD->BtLog(WrappedString2 + tempStr + WrappedString1 + AttackResMiss);
	}
	else
	{
		int32 CurrentDamage = FMath::RandRange(Character->CurrentMinSWDamage, Character->CurrentMaxSWDamage);
		CurrentDamage = Enemy->TakeDamage(CurrentDamage, EDamageType::Physical, Character);
		Enemy->ChangeStamina(-ReciveAttackStaminaCost);
		HUD->BtLog(WrappedString2 + tempStr + WrappedString1 + AttackResHit + FString::FromInt(CurrentDamage) + AttackResDammage);
	}

	NextFighterTurn();

}

int32 UBattleSystem::PlayerShotCalculate(ACHEnemyCharacter* Enemy, AP_Character* Character) {
	int32 ShotResult = 2;
	Dice = GetRandomCombatValue(10);
	int32 PA = Character->CurrentRangeAttack * Dice;
	Dice = GetRandomCombatValue(10);
	int32 ED = Character->ChosenEnemy->CurrentDefence * Dice;

	Character->ChangeStamina(-AttackStaminaCost + 2);

	if (PA <= ED)
	{
		if (PA > (ED / 2))
		{
			ShotResult = 1;
		}
		else
			ShotResult = 2;
	}
	else
		ShotResult = 0;

	return ShotResult;
}

int32 UBattleSystem::PlayerThrowCalculate(ACHEnemyCharacter* Enemy, AP_Character* Character)
{
	int32 ShotResult = 2;
	Dice = GetRandomCombatValue(10);
	int32 PA = Character->CurrentThrowAttack * Dice;
	Dice = GetRandomCombatValue(10);
	int32 ED = Character->ChosenEnemy->CurrentDefence * Dice;

	Character->ChangeStamina(-AttackStaminaCost + 1);

	if (PA <= ED)
	{
		if (PA > (ED / 2))
		{
			ShotResult = 1;
		}
		else
			ShotResult = 2;
	}
	else
		ShotResult = 0;

	return ShotResult;
}

void UBattleSystem::PlayerShotEnd(AP_Character* Character, int32 ShotResult) {

	if (!Character || !Character->ChosenEnemy){		
		NextFighterTurn();
		return;
	}		

	FString tempStr = TEXT(" стреляет во врага по имени ");
	FString AttackResMiss = TEXT(" и промахивается.");
	FString AttackResHit = TEXT(" и наносит ");
	FString AttackResDammage = TEXT(" урона.");

	FString WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *Character->ChosenEnemy->Name);
	FString WrappedString2 = FormatLogName(Character->Name, Character->Position);

	if (ShotResult > 0)
	{
		Character->ChosenEnemy->ChangeStamina(-DodgeStaminaCost);
		HUD->BtLog(WrappedString2 + tempStr + WrappedString1 + AttackResMiss);
	}
	else
	{
		int32 CurrentRangeDamage = FMath ::RandRange(Character->CurrentMinRangeDamage, Character->CurrentMaxRangeDamage);
		CurrentRangeDamage = Character->ChosenEnemy->TakeDamage(CurrentRangeDamage, EDamageType::Physical, Character);
		Character->ChosenEnemy->ChangeStamina(-ReciveAttackStaminaCost);
		HUD->BtLog(
			WrappedString2 + tempStr + WrappedString1 + AttackResHit + FString::FromInt(CurrentRangeDamage) + AttackResDammage);
	}

	Character->SubtractAmmunition();
	if (Character->AmmunitionCount < 1){
		FString QuiverEmptyStr = TEXT(" обнаруживает, что боекомплект исчерпан.");
		HUD->BtLog(WrappedString2 + QuiverEmptyStr);
	}

	NextFighterTurn();

}

void UBattleSystem::PlayerThrowEnd(AP_Character* Character, int32 ShotResult)
{

	if (!Character || !Character->ChosenEnemy)
	{
		NextFighterTurn();
		return;
	}

	FString tempStr = TEXT(" метает ");	
	FString tempStr2 = TEXT("  во врага по имени ");
	FString WeaponName = Character->ThrowingWeapon->ItemName.ToString();

	FString WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *Character->ChosenEnemy->Name);
	FString WrappedString2 = FormatLogName(Character->Name, Character->Position);

	if (ShotResult > 0)
	{
		Character->ChosenEnemy->ChangeStamina(-DodgeStaminaCost);

		FString FullLog =
			FString::Printf(TEXT("%s метает %s во врага по имени %s и промахивается."), *WrappedString2, *WeaponName, *WrappedString1);
		HUD->BtLog(FullLog);
	}
	else
	{
		int32 CurrentThrowDamage = FMath ::RandRange(Character->CurrentMinThrowDamage, Character->CurrentMaxThrowDamage);
		CurrentThrowDamage = Character->ChosenEnemy->TakeDamage(CurrentThrowDamage, EDamageType::Physical, Character);
		Character->ChosenEnemy->ChangeStamina(-ReciveAttackStaminaCost);

        FString FullLog = FString::Printf(TEXT("%s метает %s во врага по имени %s и наносит %d урона."), *WrappedString2, *WeaponName, *WrappedString1, CurrentThrowDamage);

		HUD->BtLog(FullLog);
	}

	Character->SubtractThrowingWeapon();
	if (Character->ThrowingWeaponCount < 1)
	{
		FString QuiverEmptyStr = TEXT(" обнаруживает, что метать больше нечего.");
		HUD->BtLog(WrappedString2 + QuiverEmptyStr);
	}

	NextFighterTurn();
}

void UBattleSystem::PlayerMagicCastEnd(AP_Character* Character, int32 CastResult)
{

	if (!Character || !Character->ChosenEnemy)
	{
		NextFighterTurn();
		return;
	}

	FString tempStr = TEXT(" сплетает ");
	FString tempStr2 = TEXT("  во врага по имени ");
	FString CastName = Character->PlannedSpellData.SpellName.ToString();

	FString WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *Character->ChosenEnemy->Name);
	FString WrappedString2 = FormatLogName(Character->Name, Character->Position);

	float ManaCost = Character->PlannedSpellData.ManaCost * Character->PlannedSpellPowerLevel;
	Character->ChangeMana(-ManaCost);

	if (CastResult == 0)
	{

		if (Character->PlannedSpellData.TargetType == ESpellTargetType::SingleEnemy)
		{
			int32 MinMagicDamage = Character->PlannedSpellData.MinPower * Character->PlannedSpellPowerLevel;
			int32 MaxMagicDamage = Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel;
			int32 CurrentMagicDamage = FMath ::RandRange(MinMagicDamage, MaxMagicDamage);

			// 1. Создаем локальный массив для хранения индексов живых персонажей
			TArray<int32> ValidTargetIndices;

			// 2. Проходимся по вашему главному массиву персонажей отряда
			for (int32 i = 0; i < CharactersPawns.Num(); ++i)
			{
				// Проверяем, что указатель на персонажа вообще существует в памяти
				if (CharactersPawns[i] != nullptr)
				{
					// Проверяем ваши публичные поля: персонаж существует в мире и он жив
					if (CharactersPawns[i]->PlayerPawn->Char_Exist && CharactersPawns[i]->PlayerPawn->Live)
					{
						// Сохраняем ИНДЕКС этого персонажа во вспомогательный массив
						ValidTargetIndices.Add(i);
					}
				}
			}

			// 3. Проверяем величину получившегося массива (есть ли вообще в отряде живые?)
			int32 ValidTargetsCount = ValidTargetIndices.Num();

			if (ValidTargetsCount > 0)
			{
				// 4. Случайно выбираем индекс ИЗ НАШЕГО ДИАПАЗОНА (от 0 до КоличествоЖивых - 1)
				int32 RandomListIndex = FMath::RandRange(0, ValidTargetsCount - 1);

				// Достаем РЕАЛЬНЫЙ индекс персонажа из главного массива
				int32 TargetCharacterIndex = ValidTargetIndices[RandomListIndex];

				// Получаем указатель на бедолагу, в которого прилетит отдача магии
				AP_Character* DamagedCharacter = CharactersPawns[TargetCharacterIndex]->PlayerPawn;
				CurrentMagicDamage *= 0.5;
				DamagedCharacter->ChangeHealth(-CurrentMagicDamage);

				WrappedString1 = FormatLogName(DamagedCharacter->Name, DamagedCharacter->Position);

				FString FullLog = FString::Printf(TEXT("%s плетёт %s , но ошибается, и заклинание бьёт в члена отряда, по имени %s и наносит %d урона."), *WrappedString2, *CastName,
					*WrappedString1, CurrentMagicDamage);

				HUD->BtLog(FullLog);
			}
		}
	}
	else if (CastResult == 1)
	{
		FString FullLog =
			FString::Printf(TEXT("%s терпит неудачу в плетении заклинания."), *WrappedString2);
		HUD->BtLog(FullLog);
	}
	else if (CastResult == 2)
	{

		if (Character->PlannedSpellData.TargetType == ESpellTargetType::SingleEnemy)
		{
			int32 MinMagicDamage = Character->PlannedSpellData.MinPower * Character->PlannedSpellPowerLevel;
			int32 MaxMagicDamage = Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel;
			int32 CurrentMagicDamage = FMath ::RandRange(MinMagicDamage, MaxMagicDamage);

			if (CurrentMagicDamage > 0)
			{
				CurrentMagicDamage =
					Character->ChosenEnemy->TakeDamage(CurrentMagicDamage, Character->PlannedSpellData.SpellDamageType, Character);
				Character->ChosenEnemy->ChangeStamina(-ReciveAttackStaminaCost);

				FString FullLog = FString::Printf(TEXT("%s плетёт %s во врага по имени %s и наносит %d урона."), *WrappedString2, *CastName,
					*WrappedString1, CurrentMagicDamage);

				HUD->BtLog(FullLog);
			}

			if (Character->PlannedSpellData.StatusEffectsToApply.Num() > 0)
			{
				TryApplySpellEffectsToEnemy(Character->PlannedSpellData, Character->PlannedSpellPowerLevel, Character->ChosenEnemy, Character);
			}
			
		}
		
	}

	NextFighterTurn();
}

void UBattleSystem::PlayerRadialMagicCastEnd(AP_Character* Character, int32 CastResult)
{

	if (!Character)
	{
		NextFighterTurn();
		return;
	}
	
	FString CastName = Character->PlannedSpellData.SpellName.ToString();
	FString WrappedString2 = FormatLogName(Character->Name, Character->Position);

	float ManaCost = Character->PlannedSpellData.ManaCost * Character->PlannedSpellPowerLevel;
	Character->ChangeMana(-ManaCost);

	if (CastResult == 0)
	{
		FString FullLog =
			FString::Printf(TEXT("%s плетёт %s , но ошибается и заклинание бьёт по отряду."),
				*WrappedString2, *CastName);
		HUD->BtLog(FullLog);

		for (const auto& elem : CharactersPawns)
		{
			if (elem->PlayerPawn->Char_Exist && elem->PlayerPawn->Live)
			{
				int32 MinMagicDamage = Character->PlannedSpellData.MinPower * Character->PlannedSpellPowerLevel;
				int32 MaxMagicDamage = Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel;
				int32 CurrentMagicDamage = FMath ::RandRange(MinMagicDamage, MaxMagicDamage);
				CurrentMagicDamage *= 0.5;
				elem->PlayerPawn->ChangeHealth(-CurrentMagicDamage);

				FString WrappedString1 = FormatLogName(elem->PlayerPawn->Name, elem->PlayerPawn->Position);

				FullLog = FString::Printf(TEXT("%s получает %d урона."),
						 *WrappedString1, CurrentMagicDamage);
				HUD->BtLog(FullLog);

			}
		}
		
	}
	else if (CastResult == 1)
	{
		FString FullLog = FString::Printf(TEXT("%s терпит неудачу в плетении заклинания."), *WrappedString2);
		HUD->BtLog(FullLog);
	}
	else if (CastResult == 2)
	{

		FString FullLog = FString::Printf(TEXT("%s плетёт %s, в результате:"), *WrappedString2, *CastName);
		HUD->BtLog(FullLog);

		FVector BlastEpicenter = Character->PlannedRadialCenter;
		float ExplosionRadius = Character->PlannedSpellData.EffectRadius;

		for (const auto& elem : Fighters)
		{
			if (elem->WType == 'E' && elem->EnemyCharacter)
			{
				float Distance = FVector::Dist(BlastEpicenter, elem->EnemyCharacter->GetActorLocation());
				if (Distance <= ExplosionRadius)
				{
					int32 MinMagicDamage = Character->PlannedSpellData.MinPower * Character->PlannedSpellPowerLevel;
					int32 MaxMagicDamage = Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel;
					int32 CurrentMagicDamage = FMath ::RandRange(MinMagicDamage, MaxMagicDamage);

					if (CurrentMagicDamage > 0)
					{
						CurrentMagicDamage =
							elem->EnemyCharacter->TakeDamage(CurrentMagicDamage, Character->PlannedSpellData.SpellDamageType, Character);
						elem->EnemyCharacter->ChangeStamina(-ReciveAttackStaminaCost);

						FString WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *elem->EnemyCharacter->Name);
						FullLog = FString::Printf(TEXT("%s получает %d урона."), *WrappedString1, CurrentMagicDamage);
						HUD->BtLog(FullLog);
					}								

					if (Character->PlannedSpellData.StatusEffectsToApply.Num() > 0)
					{
						TryApplySpellEffectsToEnemy(
							Character->PlannedSpellData, Character->PlannedSpellPowerLevel, elem->EnemyCharacter, Character);
					}
				}
			}
		}
	}

	NextFighterTurn();
}

void UBattleSystem::PlayerSectorMagicCastEnd(AP_Character* Character, int32 CastResult)
{

	if (!Character)
	{
		NextFighterTurn();
		return;
	}
		

	FString CastName = Character->PlannedSpellData.SpellName.ToString();
	FString WrappedString2 = FormatLogName(Character->Name, Character->Position);

	float ManaCost = Character->PlannedSpellData.ManaCost * Character->PlannedSpellPowerLevel;
	Character->ChangeMana(-ManaCost);

	if (CastResult == 0)
	{
		FString FullLog = FString::Printf(TEXT("%s плетёт %s , но ошибается и заклинание бьёт по отряду."), *WrappedString2, *CastName);
		HUD->BtLog(FullLog);

		for (const auto& elem : CharactersPawns)
		{
			if (elem->PlayerPawn->Char_Exist && elem->PlayerPawn->Live)
			{
				int32 MinMagicDamage = Character->PlannedSpellData.MinPower * Character->PlannedSpellPowerLevel;
				int32 MaxMagicDamage = Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel;
				int32 CurrentMagicDamage = FMath ::RandRange(MinMagicDamage, MaxMagicDamage);
				CurrentMagicDamage *= 0.5;
				elem->PlayerPawn->ChangeHealth(-CurrentMagicDamage);

				FString WrappedString1 = FormatLogName(elem->PlayerPawn->Name, elem->PlayerPawn->Position);

				FullLog = FString::Printf(TEXT("%s получает %d урона."), *WrappedString1, CurrentMagicDamage);
				HUD->BtLog(FullLog);
			}
		}
	}
	else if (CastResult == 1)
	{
		FString FullLog = FString::Printf(TEXT("%s терпит неудачу в плетении заклинания."), *WrappedString2);
		HUD->BtLog(FullLog);
	}
	else if (CastResult == 2)
	{

		FString FullLog = FString::Printf(TEXT("%s плетёт %s, в результате:"), *WrappedString2, *CastName);
		HUD->BtLog(FullLog);

		FVector ConeDirection = Character->PlannedSectorDirection.Vector();

		// Получаем позицию нашего отряда (кастер физически находится в точке камеры отряда)
		FVector CasterPos = GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation();
				
		float MaxConeDistance = 2000.0f; // Заданная дальность для секторных заклинаний
		float MaxConeAngle = 35.0f;		 // Заданный угол отклонения от центра

		for (const auto& elem : Fighters)
		{
			if (elem->WType == 'E' && elem->EnemyCharacter)
			{				
				FVector EnemyPos = elem->EnemyCharacter->GetActorLocation();

				float Distance = FVector::Dist(CasterPos, EnemyPos);

				if (Distance <= MaxConeDistance)
				{
					FVector DirToEnemy = (EnemyPos - CasterPos).GetSafeNormal();

					// Шаг В. Математика конуса: Скалярное произведение векторов (Dot Product)
					float DotProduct = FVector::DotProduct(ConeDirection, DirToEnemy);

					// Превращаем косинус в обычные человеческие градусы через арккосинус
					float Angle = FMath::RadiansToDegrees(FMath::Acos(DotProduct));

					if (Angle <= MaxConeAngle)
					{
						int32 MinMagicDamage = Character->PlannedSpellData.MinPower * Character->PlannedSpellPowerLevel;
						int32 MaxMagicDamage = Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel;
						int32 CurrentMagicDamage = FMath ::RandRange(MinMagicDamage, MaxMagicDamage);

						if (CurrentMagicDamage > 0)
						{
							CurrentMagicDamage = elem->EnemyCharacter->TakeDamage(
								CurrentMagicDamage, Character->PlannedSpellData.SpellDamageType, Character);
							elem->EnemyCharacter->ChangeStamina(-ReciveAttackStaminaCost);

							FString WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *elem->EnemyCharacter->Name);
							FullLog = FString::Printf(TEXT("%s получает %d урона."), *WrappedString1, CurrentMagicDamage);
							HUD->BtLog(FullLog);
						}						

						if (Character->PlannedSpellData.StatusEffectsToApply.Num() > 0)
						{
							TryApplySpellEffectsToEnemy(
								Character->PlannedSpellData, Character->PlannedSpellPowerLevel, elem->EnemyCharacter, Character);
						}
					}					
				}
			}
		}
	}

	NextFighterTurn();
}

void UBattleSystem::PlayerGroupMagicCastEnd(const TArray<ACHEnemyCharacter*>& Targets, AP_Character* Character, int32 Result)
{

	if (Targets.Num() == 0 || !Character)
	{
		NextFighterTurn(); // Если целей нет, просто передаем ход
		return;
	}

	FString CastName = Character->PlannedSpellData.SpellName.ToString();
	FString WrappedString2 = FormatLogName(Character->Name, Character->Position);

	float ManaCost = Character->PlannedSpellData.ManaCost * Character->PlannedSpellPowerLevel;
	Character->ChangeMana(-ManaCost);

	if (Result == 0)
	{
		FString FullLog = FString::Printf(TEXT("%s плетёт %s , но ошибается и заклиние бьёт по отряду."), *WrappedString2, *CastName);
		HUD->BtLog(FullLog);

		for (const auto& elem : CharactersPawns)
		{
			if (elem->PlayerPawn->Char_Exist && elem->PlayerPawn->Live)
			{
				int32 MinMagicDamage = Character->PlannedSpellData.MinPower * Character->PlannedSpellPowerLevel;
				int32 MaxMagicDamage = Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel;
				int32 CurrentMagicDamage = FMath ::RandRange(MinMagicDamage, MaxMagicDamage);
				CurrentMagicDamage *= 0.5;
				elem->PlayerPawn->ChangeHealth(-CurrentMagicDamage);

				FString WrappedString1 = FormatLogName(elem->PlayerPawn->Name, elem->PlayerPawn->Position);

				FullLog = FString::Printf(TEXT("%s получает %d урона."), *WrappedString1, CurrentMagicDamage);
				HUD->BtLog(FullLog);
			}
		}
	}
	else if (Result == 1)
	{
		FString FullLog = FString::Printf(TEXT("%s терпит неудачу в плетении заклинания."), *WrappedString2);
		HUD->BtLog(FullLog);
	}
	else if (Result == 2)
	{

		FString FullLog = FString::Printf(TEXT("%s плетёт %s, в результате:"), *WrappedString2, *CastName);
		HUD->BtLog(FullLog);		
		

		for (const auto& elem : Targets)
		{
			int32 MinMagicDamage = Character->PlannedSpellData.MinPower * Character->PlannedSpellPowerLevel;
			int32 MaxMagicDamage = Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel;
			int32 CurrentMagicDamage = FMath ::RandRange(MinMagicDamage, MaxMagicDamage);

			if (CurrentMagicDamage > 0)
			{
				CurrentMagicDamage = elem->TakeDamage(CurrentMagicDamage, Character->PlannedSpellData.SpellDamageType, Character);
				elem->ChangeStamina(-ReciveAttackStaminaCost);

				FString WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *elem->Name);
				FullLog = FString::Printf(TEXT("%s получает %d урона."), *WrappedString1, CurrentMagicDamage);
				HUD->BtLog(FullLog);
			}			

			if (Character->PlannedSpellData.StatusEffectsToApply.Num() > 0)
			{
				TryApplySpellEffectsToEnemy(
					Character->PlannedSpellData, Character->PlannedSpellPowerLevel, elem, Character);
			}
		}
	}

	NextFighterTurn();
}

void UBattleSystem::PlayerAllEnemiesMagicCastEnd(const TArray<ACHEnemyCharacter*>& Targets, AP_Character* Character, int32 Result)
{

	if (Targets.Num() == 0 || !Character)
	{
		NextFighterTurn(); // Если целей нет, просто передаем ход
		return;
	}

	FString CastName = Character->PlannedSpellData.SpellName.ToString();
	FString WrappedString2 = FormatLogName(Character->Name, Character->Position);

	float ManaCost = Character->PlannedSpellData.ManaCost * Character->PlannedSpellPowerLevel;
	Character->ChangeMana(-ManaCost);

	if (Result == 0)
	{
		FString FullLog = FString::Printf(TEXT("%s плетёт %s , но ошибается и заклиние бьёт по отряду."), *WrappedString2, *CastName);
		HUD->BtLog(FullLog);

		for (const auto& elem : CharactersPawns)
		{
			if (elem->PlayerPawn->Char_Exist && elem->PlayerPawn->Live)
			{
				int32 MinMagicDamage = Character->PlannedSpellData.MinPower * Character->PlannedSpellPowerLevel;
				int32 MaxMagicDamage = Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel;
				int32 CurrentMagicDamage = FMath ::RandRange(MinMagicDamage, MaxMagicDamage);
				CurrentMagicDamage *= 0.5;
				elem->PlayerPawn->ChangeHealth(-CurrentMagicDamage);

				FString WrappedString1 = FormatLogName(elem->PlayerPawn->Name, elem->PlayerPawn->Position);

				FullLog = FString::Printf(TEXT("%s получает %d урона."), *WrappedString1, CurrentMagicDamage);
				HUD->BtLog(FullLog);
			}
		}
	}
	else if (Result == 1)
	{
		FString FullLog = FString::Printf(TEXT("%s терпит неудачу в плетении заклинания."), *WrappedString2);
		HUD->BtLog(FullLog);
	}
	else if (Result == 2)
	{

		FString FullLog = FString::Printf(TEXT("%s плетёт %s, в результате:"), *WrappedString2, *CastName);
		HUD->BtLog(FullLog);

		for (const auto& elem : Targets)
		{
			int32 MinMagicDamage = Character->PlannedSpellData.MinPower * Character->PlannedSpellPowerLevel;
			int32 MaxMagicDamage = Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel;
			int32 CurrentMagicDamage = FMath ::RandRange(MinMagicDamage, MaxMagicDamage);

			if (CurrentMagicDamage > 0)
			{
				CurrentMagicDamage = elem->TakeDamage(CurrentMagicDamage, Character->PlannedSpellData.SpellDamageType, Character);
				elem->ChangeStamina(-ReciveAttackStaminaCost);

				FString WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *elem->Name);
				FullLog = FString::Printf(TEXT("%s получает %d урона."), *WrappedString1, CurrentMagicDamage);
				HUD->BtLog(FullLog);
			}
			

			if (Character->PlannedSpellData.StatusEffectsToApply.Num() > 0)
			{
				TryApplySpellEffectsToEnemy(Character->PlannedSpellData, Character->PlannedSpellPowerLevel, elem, Character);
			}
		}
	}

	NextFighterTurn();
}

void UBattleSystem::PlayerSyngleAllyMagicCastEnd(AP_Character* Character, int32 CastResult)
{

	if (!Character || !Character->ChosenAlly)
	{
		NextFighterTurn();
		return;
	}
		
	if (!Character->ChosenAlly->Live)
	{
		NextFighterTurn();
		return;
	}

	FString CastName = Character->PlannedSpellData.SpellName.ToString();
	FString WrappedString2 = FormatLogName(Character->Name, Character->Position);

	float ManaCost = Character->PlannedSpellData.ManaCost * Character->PlannedSpellPowerLevel;
	Character->ChangeMana(-ManaCost);
	
	if (CastResult < 2)
	{
		FString FullLog = FString::Printf(TEXT("%s терпит неудачу в плетении заклинания."), *WrappedString2);
		HUD->BtLog(FullLog);
	}
	else if (CastResult == 2)
	{

		FString FullLog = FString::Printf(TEXT("%s плетёт %s, в результате:"), *WrappedString2, *CastName);
		HUD->BtLog(FullLog);

		if (Character->PlannedSpellData.PositiveEffect == EAllySpellEffectType::Healing)
		{
			int32 MinMagicHeal = Character->PlannedSpellData.MinPower * Character->PlannedSpellPowerLevel;
			int32 MaxMagicHeal = Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel;
			int32 CurrentMagicHeal = FMath ::RandRange(MinMagicHeal, MaxMagicHeal);

			Character->ChosenAlly->ChangeHealth(CurrentMagicHeal);

			FString WrappedString1 = FormatLogName(Character->ChosenAlly->Name, Character->ChosenAllyIndx);
			FullLog = FString::Printf(TEXT("%s восстанавливает %d здоровья."), *WrappedString1, CurrentMagicHeal);
			HUD->BtLog(FullLog);
		}

		if (Character->PlannedSpellData.PositiveEffect == EAllySpellEffectType::CureNegative)
		{
			FString WrappedString1 = FormatLogName(Character->ChosenAlly->Name, Character->ChosenAllyIndx);

			Character->ChosenAlly->CureStatusEffect(
				EStatusEffectType::Bleed, Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel, WrappedString1);
			Character->ChosenAlly->CureStatusEffect(
				EStatusEffectType::Malaise, Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel, WrappedString1);
			Character->ChosenAlly->CureStatusEffect(
				EStatusEffectType::Irritation, Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel, WrappedString1);
		}

		if (Character->PlannedSpellData.PositiveEffect == EAllySpellEffectType::BringToConsciousness)
		{
			FString WrappedString1 = FormatLogName(Character->ChosenAlly->Name, Character->ChosenAllyIndx);

			Character->ChosenAlly->CureStatusEffect(
				EStatusEffectType::Stun, Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel, WrappedString1);
		}

		if (Character->PlannedSpellData.PositiveEffect == EAllySpellEffectType::CureParalysis)
		{
			FString WrappedString1 = FormatLogName(Character->ChosenAlly->Name, Character->ChosenAllyIndx);

			Character->ChosenAlly->CureStatusEffect(
				EStatusEffectType::Paralysis, Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel, WrappedString1);
		}

	}

	NextFighterTurn();
}

void UBattleSystem::PlayerGroupAllyMagicCastEnd(AP_Character* Character, int32 CastResult)
{

	if (!Character)
	{
		NextFighterTurn();
		return;
	}

	FString CastName = Character->PlannedSpellData.SpellName.ToString();
	FString WrappedString2 = FormatLogName(Character->Name, Character->Position);

	float ManaCost = Character->PlannedSpellData.ManaCost * Character->PlannedSpellPowerLevel;
	Character->ChangeMana(-ManaCost);

	if (CastResult < 2)
	{
		FString FullLog = FString::Printf(TEXT("%s терпит неудачу в плетении заклинания."), *WrappedString2);
		HUD->BtLog(FullLog);
	}
	else if (CastResult == 2)
	{

		FString FullLog = FString::Printf(TEXT("%s плетёт %s, в результате:"), *WrappedString2, *CastName);
		HUD->BtLog(FullLog);

		for (const auto& elem : CharactersPawns)
		{
			if (elem->PlayerPawn)
			{
				if (Character->PlannedSpellData.PositiveEffect == EAllySpellEffectType::Healing)
				{
					int32 MinMagicHeal = Character->PlannedSpellData.MinPower * Character->PlannedSpellPowerLevel;
					int32 MaxMagicHeal = Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel;
					int32 CurrentMagicHeal = FMath ::RandRange(MinMagicHeal, MaxMagicHeal);

					elem->PlayerPawn->ChangeHealth(CurrentMagicHeal);

					FString WrappedString1 = FormatLogName(elem->PlayerPawn->Name, elem->PlayerPawn->Position);
					FullLog = FString::Printf(TEXT("%s восстанавливает %d здоровья."), *WrappedString1, CurrentMagicHeal);
					HUD->BtLog(FullLog);
				}

				if (Character->PlannedSpellData.PositiveEffect == EAllySpellEffectType::CureNegative)
				{
					FString WrappedString1 = FormatLogName(Character->ChosenAlly->Name, Character->ChosenAllyIndx);

					elem->PlayerPawn->CureStatusEffect(
						EStatusEffectType::Bleed, Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel, WrappedString1);
					elem->PlayerPawn->CureStatusEffect(EStatusEffectType::Malaise,
						Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel, WrappedString1);
					elem->PlayerPawn->CureStatusEffect(EStatusEffectType::Irritation,
						Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel, WrappedString1);
				}

				if (Character->PlannedSpellData.PositiveEffect == EAllySpellEffectType::BringToConsciousness)
				{
					FString WrappedString1 = FormatLogName(Character->ChosenAlly->Name, Character->ChosenAllyIndx);

					elem->PlayerPawn->CureStatusEffect(
						EStatusEffectType::Stun, Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel, WrappedString1);
				}

				if (Character->PlannedSpellData.PositiveEffect == EAllySpellEffectType::CureParalysis)
				{
					FString WrappedString1 = FormatLogName(Character->ChosenAlly->Name, Character->ChosenAllyIndx);

					elem->PlayerPawn->CureStatusEffect(EStatusEffectType::Paralysis,
						Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel, WrappedString1);
				}
			}
		}

		if (Character->PlannedSpellData.PositiveEffect == EAllySpellEffectType::OverallBaff)
		{			
			if (Character->PlannedSpellData.PartyBuffToApply.Num() > 0)
			{				
				for (const auto& elem : Character->PlannedSpellData.PartyBuffToApply)
				{					
					if (elem.BuffType == EPartyBuffType::MagicScreen)
					{
						FullLog = FString::Printf(TEXT("Сопротивления магии, всего отряда усилены!"));
						HUD->BtLog(FullLog);
					}
				}
			}
		}
	}

	NextFighterTurn();
}

void UBattleSystem::PlayerAllAllyMagicCastEnd(AP_Character* Character, int32 CastResult)
{

	if (!Character)
	{
		NextFighterTurn();
		return;
	}

	FString CastName = Character->PlannedSpellData.SpellName.ToString();
	FString WrappedString2 = FormatLogName(Character->Name, Character->Position);

	float ManaCost = Character->PlannedSpellData.ManaCost * Character->PlannedSpellPowerLevel;
	Character->ChangeMana(-ManaCost);

	if (CastResult < 2)
	{
		FString FullLog = FString::Printf(TEXT("%s терпит неудачу в плетении заклинания."), *WrappedString2);
		HUD->BtLog(FullLog);
	}
	else if (CastResult == 2)
	{

		FString FullLog = FString::Printf(TEXT("%s плетёт %s, в результате:"), *WrappedString2, *CastName);
		HUD->BtLog(FullLog);

		for (const auto& elem : CharactersPawns)
		{
			if (elem->PlayerPawn)
			{
				if (Character->PlannedSpellData.PositiveEffect == EAllySpellEffectType::Healing)
				{
					int32 MinMagicHeal = Character->PlannedSpellData.MinPower * Character->PlannedSpellPowerLevel;
					int32 MaxMagicHeal = Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel;
					int32 CurrentMagicHeal = FMath ::RandRange(MinMagicHeal, MaxMagicHeal);

					elem->PlayerPawn->ChangeHealth(CurrentMagicHeal);

					FString WrappedString1 = FormatLogName(elem->PlayerPawn->Name, elem->PlayerPawn->Position);
					FullLog = FString::Printf(TEXT("%s восстанавливает %d здоровья."), *WrappedString1, CurrentMagicHeal);
					HUD->BtLog(FullLog);
				}

				if (Character->PlannedSpellData.PositiveEffect == EAllySpellEffectType::CureNegative)
				{
					FString WrappedString1 = FormatLogName(Character->ChosenAlly->Name, Character->ChosenAllyIndx);

					elem->PlayerPawn->CureStatusEffect(
						EStatusEffectType::Bleed, Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel, WrappedString1);
					elem->PlayerPawn->CureStatusEffect(EStatusEffectType::Malaise,
						Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel, WrappedString1);
					elem->PlayerPawn->CureStatusEffect(EStatusEffectType::Irritation,
						Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel, WrappedString1);
				}

				if (Character->PlannedSpellData.PositiveEffect == EAllySpellEffectType::BringToConsciousness)
				{
					FString WrappedString1 = FormatLogName(Character->ChosenAlly->Name, Character->ChosenAllyIndx);

					elem->PlayerPawn->CureStatusEffect(
						EStatusEffectType::Stun, Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel, WrappedString1);
				}

				if (Character->PlannedSpellData.PositiveEffect == EAllySpellEffectType::CureParalysis)
				{
					FString WrappedString1 = FormatLogName(Character->ChosenAlly->Name, Character->ChosenAllyIndx);

					elem->PlayerPawn->CureStatusEffect(EStatusEffectType::Paralysis,
						Character->PlannedSpellData.MaxPower * Character->PlannedSpellPowerLevel, WrappedString1);
				}

			}
		}
		
		if (Character->PlannedSpellData.PositiveEffect == EAllySpellEffectType::OverallBaff)
		{
			if (Character->PlannedSpellData.PartyBuffToApply.Num() > 0)
			{
				for (const auto& elem : Character->PlannedSpellData.PartyBuffToApply)
				{
					if (elem.BuffType == EPartyBuffType::MagicScreen)
					{
						FullLog = FString::Printf(TEXT("Сопротивления магии, всего отряда усилены!"));
						HUD->BtLog(FullLog);
					}

					if (elem.BuffType == EPartyBuffType::Blessing)
					{
						FullLog = FString::Printf(TEXT("Шансы, всего отряда, в бою, немного выросли."));
						HUD->BtLog(FullLog);
					}

					if (elem.BuffType == EPartyBuffType::MissileShield)
					{
						FullLog = FString::Printf(TEXT("Отряд, теперь, прикрыт защитой от снарядов!"));
						HUD->BtLog(FullLog);
					}

					if (elem.BuffType == EPartyBuffType::ForceShield)
					{
						FullLog = FString::Printf(TEXT("Защита отряда повышена!"));
						HUD->BtLog(FullLog);
					}

					if (elem.BuffType == EPartyBuffType::Haste)
					{
						FullLog = FString::Printf(TEXT("Отряд ускорен!"));
						HUD->BtLog(FullLog);
					}

					if (elem.BuffType == EPartyBuffType::CombatHarmonization)
					{
						FullLog = FString::Printf(TEXT("Отряд, теперь, действует как единое целое!"));
						HUD->BtLog(FullLog);
					}

					if (elem.BuffType == EPartyBuffType::Camouflage)
					{
						FullLog = FString::Printf(TEXT("Отряд, теперь, лучше скрывает своё присутствие."));
						HUD->BtLog(FullLog);
					}
				}
			}
		}

	}

	NextFighterTurn();
}

void UBattleSystem::TryApplySpellEffectsToEnemy(
	const FSpellData& SpellData, int32 PowerLevel, ACHEnemyCharacter* TargetEnemy, AP_Character* Caster)
{
	if (!TargetEnemy || !TargetEnemy->Live)
		return;
	if (SpellData.StatusEffectsToApply.Num() == 0)
		return;

	float ElementResistance = 0.0f;
	float MagicResistance = TargetEnemy->CurrentResistances.Magic;

	switch (SpellData.SpellDamageType)
	{
	case EDamageType::Physical:
		ElementResistance = TargetEnemy->CurrentResistances.Physical;
		break;
	case EDamageType::Fire:
		ElementResistance = TargetEnemy->CurrentResistances.Fire;
		break;
	case EDamageType::Cold:
		ElementResistance = TargetEnemy->CurrentResistances.Cold;
		break;
	case EDamageType::Electricity:
		ElementResistance = TargetEnemy->CurrentResistances.Electricity;
		break;
	case EDamageType::Light:
		ElementResistance = TargetEnemy->CurrentResistances.Light;
		break;
	case EDamageType::Poison:
		ElementResistance = TargetEnemy->CurrentResistances.Poison;
		break;
	case EDamageType::Chemical:
		ElementResistance = TargetEnemy->CurrentResistances.Chemical;
		break;
	case EDamageType::Mental:
		ElementResistance = TargetEnemy->CurrentResistances.Mental;
		break;
	case EDamageType::Magic:
		ElementResistance = MagicResistance;
		break;
	case EDamageType::Death:
		ElementResistance = TargetEnemy->CurrentResistances.Death;
		break;
	}

	for (const FSpellStatusEffectChance& EffectChance : SpellData.StatusEffectsToApply)
	{

		bool bIsImmune = false;

		switch (EffectChance.EffectType)
		{
		case EStatusEffectType::Poison:
			bIsImmune = TargetEnemy->StatusImmunity.Poison;
			break;
		case EStatusEffectType::Stun:
			bIsImmune = TargetEnemy->StatusImmunity.Stun;
			break;
		case EStatusEffectType::Blind:
			bIsImmune = TargetEnemy->StatusImmunity.Blind;
			break;
		case EStatusEffectType::Bleed:
			bIsImmune = TargetEnemy->StatusImmunity.Bleed;
			break;
		case EStatusEffectType::MagicBlocking:
			bIsImmune = TargetEnemy->StatusImmunity.MagicBlocking;
			break;
		case EStatusEffectType::Malaise:
			bIsImmune = TargetEnemy->StatusImmunity.Malaise;
			break;
		case EStatusEffectType::Irritation:
			bIsImmune = TargetEnemy->StatusImmunity.Irritation;
			break;
		case EStatusEffectType::Paralysis:
			bIsImmune = TargetEnemy->StatusImmunity.Paralysis;
			break;
		case EStatusEffectType::Slowdown:
			bIsImmune = TargetEnemy->StatusImmunity.Slowdown;
			break;
		case EStatusEffectType::Fatigue:
			bIsImmune = TargetEnemy->StatusImmunity.Fatigue;
			break;
		case EStatusEffectType::Sleep:
			bIsImmune = TargetEnemy->StatusImmunity.Sleep;
			break;
		}

		// Если у цели есть иммунитет к этому эффекту — мгновенно прерываем текущую итерацию
		// и переходим к следующему эффекту в заклинании, полностью игнорируя кубики и резисты!
		if (bIsImmune)
		{
			// Здесь при необходимости можно вывести в лог сообщение: "У врага иммунитет!"
			continue;
		}

		float ModifiedChance = (EffectChance.ApplicationChance * PowerLevel);
		ModifiedChance -= ElementResistance;
		ModifiedChance -= MagicResistance;

		float FinalChance = FMath::Max(1.0f, ModifiedChance);

		if (FMath::RandRange(0.0f, 100.0f) <= FinalChance)
		{
			// Рассчитываем параметры нового потенциального эффекта
			int32 NewPower = EffectChance.BasePower * PowerLevel;
			int32 NewDuration = EffectChance.BaseDuration;

			// Флаг, нашли ли мы уже существующий такой дебафф на враге
			bool bEffectFound = false;

			// 1. Проверяем массив активных эффектов цели на наличие дубликата
			for (FActiveStatusEffect& ExistingEffect : TargetEnemy->ActiveStatusEffects)
			{
				if (ExistingEffect.EffectType == EffectChance.EffectType)
				{
					bEffectFound = true;

					// Если НОВЫЙ эффект мощнее текущего — перезаписываем его силу и длительность
					if (NewPower > ExistingEffect.Power)
					{
						ExistingEffect.Power = NewPower;
						ExistingEffect.RemainingDuration = NewDuration;
						ExistingEffect.Caster = Caster; // Меняем хозяина эффекта на более сильного мага						
					}
					else
					{
						// Если новый эффект СЛАБЕЕ или равен текущему — мы просто его игнорируем,
						// оставляя старый сильный дебафф тикать дальше без изменений
						// HUD->AddLogMessage("Более слабый эффект проигнорирован.");
					}

					break; // Нашли дубликат, выходим из внутреннего цикла проверки
				}
			}

			// 2. Если такого эффекта на враге еще нет — спокойно добавляем его как новый
			if (!bEffectFound)
			{
				FActiveStatusEffect NewEffect;
				NewEffect.EffectType = EffectChance.EffectType;
				NewEffect.Caster = Caster;
				NewEffect.RemainingDuration = NewDuration;
				NewEffect.Power = NewPower;

				TargetEnemy->ActiveStatusEffects.Add(NewEffect);

				FString WrappedString1 = FString::Printf(TEXT("<Red>%s</>"), *TargetEnemy->Name);

				if (NewEffect.EffectType == EStatusEffectType::Poison)
				{					
					FString FullLog = FString::Printf(TEXT("%s отравлен(а)!"), *WrappedString1);
					HUD->BtLog(FullLog);
				}

				if (NewEffect.EffectType == EStatusEffectType::Stun)
				{					
					FString FullLog = FString::Printf(TEXT("Противник %s оглушён(а)!"), *WrappedString1);
					HUD->BtLog(FullLog);
				}

				if (NewEffect.EffectType == EStatusEffectType::Bleed)
				{
					FString FullLog = FString::Printf(TEXT("%s ничего не видит!"), *WrappedString1);
					HUD->BtLog(FullLog);
				}

				if (NewEffect.EffectType == EStatusEffectType::Bleed)
				{
					FString FullLog = FString::Printf(TEXT("%s истекает кровью!"), *WrappedString1);
					HUD->BtLog(FullLog);
				}

				if (NewEffect.EffectType == EStatusEffectType::MagicBlocking)
				{
					FString FullLog = FString::Printf(TEXT("Магия у противника %s заблокирована!"), *WrappedString1);
					HUD->BtLog(FullLog);
				}

				if (NewEffect.EffectType == EStatusEffectType::Malaise)
				{
					FString FullLog = FString::Printf(TEXT("%s чувствует сильное недомогание!"), *WrappedString1);
					HUD->BtLog(FullLog);
				}

				if (NewEffect.EffectType == EStatusEffectType::Irritation)
				{
					FString FullLog = FString::Printf(TEXT("%s чувствует сильное раздражение на коже!"), *WrappedString1);
					HUD->BtLog(FullLog);
				}

				if (NewEffect.EffectType == EStatusEffectType::Paralysis)
				{
					FString FullLog = FString::Printf(TEXT("%s парализован(а)!"), *WrappedString1);
					HUD->BtLog(FullLog);
				}

				if (NewEffect.EffectType == EStatusEffectType::Slowdown)
				{
					FString FullLog = FString::Printf(TEXT("%s замедлен(а)!"), *WrappedString1);
					HUD->BtLog(FullLog);
				}

				if (NewEffect.EffectType == EStatusEffectType::Sleep)
				{
					FString FullLog = FString::Printf(TEXT("%s спит!"), *WrappedString1);
					HUD->BtLog(FullLog);
				}
				
			}

			// После любых манипуляций с дебаффами принудительно пересчитываем боевые характеристики
			TargetEnemy->UpdateCombatQualities();
		}
	}
}

void UBattleSystem::TryApplySpellEffectsToPlayer(
	const FSpellData& SpellData, int32 PowerLevel, AP_Character* TargetPlayer, ACHEnemyCharacter* Caster)
{
	if (!TargetPlayer || !TargetPlayer->Live)
		return;
	if (SpellData.StatusEffectsToApply.Num() == 0)
		return;

	float ElementResistance = 0.0f;
	float MagicResistance = TargetPlayer->CurrentResistances.Magic;

	switch (SpellData.SpellDamageType)
	{
	case EDamageType::Physical:
		ElementResistance = TargetPlayer->CurrentResistances.Physical;
		break;
	case EDamageType::Fire:
		ElementResistance = TargetPlayer->CurrentResistances.Fire;
		break;
	case EDamageType::Cold:
		ElementResistance = TargetPlayer->CurrentResistances.Cold;
		break;
	case EDamageType::Electricity:
		ElementResistance = TargetPlayer->CurrentResistances.Electricity;
		break;
	case EDamageType::Light:
		ElementResistance = TargetPlayer->CurrentResistances.Light;
		break;
	case EDamageType::Poison:
		ElementResistance = TargetPlayer->CurrentResistances.Poison;
		break;
	case EDamageType::Chemical:
		ElementResistance = TargetPlayer->CurrentResistances.Chemical;
		break;
	case EDamageType::Mental:
		ElementResistance = TargetPlayer->CurrentResistances.Mental;
		break;
	case EDamageType::Magic:
		ElementResistance = MagicResistance;
		break;
	case EDamageType::Death:
		ElementResistance = TargetPlayer->CurrentResistances.Death;
		break;
	}

	for (const FSpellStatusEffectChance& EffectChance : SpellData.StatusEffectsToApply)
	{

		bool bIsImmune = false;

		switch (EffectChance.EffectType)
		{
		case EStatusEffectType::Poison:
			bIsImmune = TargetPlayer->StatusImmunity.Poison;
			break;
		case EStatusEffectType::Stun:
			bIsImmune = TargetPlayer->StatusImmunity.Stun;
			break;
		case EStatusEffectType::Blind:
			bIsImmune = TargetPlayer->StatusImmunity.Blind;
			break;
		case EStatusEffectType::Bleed:
			bIsImmune = TargetPlayer->StatusImmunity.Bleed;
			break;
		case EStatusEffectType::MagicBlocking:
			bIsImmune = TargetPlayer->StatusImmunity.MagicBlocking;
			break;
		case EStatusEffectType::Malaise:
			bIsImmune = TargetPlayer->StatusImmunity.Malaise;
			break;
		case EStatusEffectType::Irritation:
			bIsImmune = TargetPlayer->StatusImmunity.Irritation;
			break;
		case EStatusEffectType::Paralysis:
			bIsImmune = TargetPlayer->StatusImmunity.Paralysis;
			break;
		case EStatusEffectType::Slowdown:
			bIsImmune = TargetPlayer->StatusImmunity.Slowdown;
			break;
		case EStatusEffectType::Fatigue:
			bIsImmune = TargetPlayer->StatusImmunity.Fatigue;
			break;
		case EStatusEffectType::Sleep:
			bIsImmune = TargetPlayer->StatusImmunity.Sleep;
			break;
		}
		
		if (bIsImmune)
		{			
			continue;
		}

		float ModifiedChance = (EffectChance.ApplicationChance * PowerLevel);
		ModifiedChance -= ElementResistance;
		ModifiedChance -= MagicResistance;

		float FinalChance = FMath::Max(1.0f, ModifiedChance);

		if (FMath::RandRange(0.0f, 100.0f) <= FinalChance)
		{			
			int32 NewPower = EffectChance.BasePower * PowerLevel;
			int32 NewDuration = EffectChance.BaseDuration;
			
			bool bEffectFound = false;

			
			for (FActiveStatusEffect& ExistingEffect : TargetPlayer->ActiveStatusEffects)
			{
				if (ExistingEffect.EffectType == EffectChance.EffectType)
				{
					bEffectFound = true;
					
					if (NewPower > ExistingEffect.Power)
					{
						ExistingEffect.Power = NewPower;
						ExistingEffect.RemainingDuration = NewDuration;
						ExistingEffect.Caster = Caster; 
					}
					else
					{

					}

					break;
				}
			}
			
			if (!bEffectFound)
			{
				FActiveStatusEffect NewEffect;
				NewEffect.EffectType = EffectChance.EffectType;
				NewEffect.Caster = Caster;
				NewEffect.RemainingDuration = NewDuration;
				NewEffect.Power = NewPower;

				TargetPlayer->ActiveStatusEffects.Add(NewEffect);

				FString WrappedString1 = FormatLogName(TargetPlayer->Name, TargetPlayer->Position);

				if (NewEffect.EffectType == EStatusEffectType::Poison)
				{
					FString FullLog = FString::Printf(TEXT("%s отравлен(а)!"), *WrappedString1);
					HUD->BtLog(FullLog);
				}

				if (NewEffect.EffectType == EStatusEffectType::Stun)
				{
					FString FullLog = FString::Printf(TEXT("Противник %s оглушён(а)!"), *WrappedString1);
					HUD->BtLog(FullLog);
				}

				if (NewEffect.EffectType == EStatusEffectType::Bleed)
				{
					
					FString FullLog = FString::Printf(TEXT("%s ничего не видит!"), *WrappedString1);
					HUD->BtLog(FullLog);
				}

				if (NewEffect.EffectType == EStatusEffectType::Bleed)
				{					
					FString FullLog = FString::Printf(TEXT("%s истекает кровью!"), *WrappedString1);
					HUD->BtLog(FullLog);
				}

				if (NewEffect.EffectType == EStatusEffectType::MagicBlocking)
				{
					FString FullLog = FString::Printf(TEXT("%s чувствует что её магические центры заблокированы!"), *WrappedString1);
					HUD->BtLog(FullLog);
				}

				if (NewEffect.EffectType == EStatusEffectType::Malaise)
				{
					FString FullLog = FString::Printf(TEXT("%s чувствует сильное недомогание!"), *WrappedString1);
					HUD->BtLog(FullLog);
				}

				if (NewEffect.EffectType == EStatusEffectType::Irritation)
				{
					FString FullLog = FString::Printf(TEXT("%s чувствует сильное раздражение на коже!"), *WrappedString1);
					HUD->BtLog(FullLog);
				}

				if (NewEffect.EffectType == EStatusEffectType::Paralysis)
				{
					FString FullLog = FString::Printf(TEXT("%s парализован(а)!"), *WrappedString1);
					HUD->BtLog(FullLog);
				}

				if (NewEffect.EffectType == EStatusEffectType::Slowdown)
				{
					FString FullLog = FString::Printf(TEXT("%s замедлен(а)!"), *WrappedString1);
					HUD->BtLog(FullLog);
				}

				if (NewEffect.EffectType == EStatusEffectType::Sleep)
				{
					FString FullLog = FString::Printf(TEXT("%s спит!"), *WrappedString1);
					HUD->BtLog(FullLog);
				}
			}

			TargetPlayer->UpdateCombatQualities();
		}
	}
}
	