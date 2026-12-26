// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
#include "Core/GAHealthComponent.h"
#include "Physics/GAImpactLibrary.h"

UGAHealthComponent::UGAHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.25f;   // 4 Hz is plenty for bleed/injury timers
}

void UGAHealthComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (bDead) { return; }

	if (bBleeding)
	{
		BleedTimeLeft -= DeltaTime;
		const float Drain = FMath::Min(BleedDamagePerSecond * DeltaTime, Health);
		Health -= Drain;
		OnHealthChanged.Broadcast(Health, -Drain);
		if (BleedTimeLeft <= 0.f || Health <= 0.f)
		{
			SetBleeding(false);
		}
	}

	// Timed injuries self-heal (persistent ones stay until bandage/splint).
	for (int32 i = Injuries.Num() - 1; i >= 0; --i)
	{
		if (Injuries[i].TimeRemaining > 0.f)
		{
			Injuries[i].TimeRemaining -= DeltaTime;
			if (Injuries[i].TimeRemaining <= 0.f)
			{
				const EInjuryType Cleared = Injuries[i].Type;
				Injuries.RemoveAt(i);
				OnInjuryCleared.Broadcast(Cleared);
			}
		}
	}

	if (Health <= 0.f && !bDead)
	{
		bDead = true;
		OnDied.Broadcast(0.f, NAME_None);
	}
}

float UGAHealthComponent::ApplyDamage(float Amount, FName HitBone)
{
	if (bDead || Amount <= 0.f) { return 0.f; }

	const float Actual = FMath::Min(Amount, Health);
	Health -= Actual;
	OnHealthChanged.Broadcast(Health, -Actual);

	if (Amount >= BleedDamageThreshold && !bBleeding)
	{
		SetBleeding(true);
	}

	if (Health <= 0.f)
	{
		bDead = true;
		OnDied.Broadcast(Amount, HitBone);
	}
	return Actual;
}

float UGAHealthComponent::ApplyFallDamage(float FallSpeedCmS)
{
	const float Damage = UGAImpactLibrary::FallDamageFromSpeed(FallSpeedCmS);
	if (Damage <= 0.f) { return 0.f; }

	const float Actual = ApplyDamage(Damage, TEXT("spine_02"));

	const EInjuryType Injury = UGAImpactLibrary::InjuryFromFallSpeed(FallSpeedCmS);
	if (Injury != EInjuryType::None && !HasInjury(Injury))
	{
		FInjuryState NewInjury;
		NewInjury.Type = Injury;
		// Untreated sprains self-heal in 90 s; fractures persist until splinted.
		NewInjury.TimeRemaining = (Injury == EInjuryType::Sprain) ? 90.f : 0.f;
		Injuries.Add(NewInjury);
		OnInjuryAdded.Broadcast(Injury, TEXT("spine_02"));
	}
	return Actual;
}

void UGAHealthComponent::Heal(float Amount)
{
	if (bDead || Amount <= 0.f) { return; }
	const float Delta = FMath::Min(Amount, MaxHealth - Health);
	Health += Delta;
	OnHealthChanged.Broadcast(Health, Delta);
}

void UGAHealthComponent::ClearInjury(EInjuryType Type)
{
	for (int32 i = Injuries.Num() - 1; i >= 0; --i)
	{
		if (Injuries[i].Type == Type)
		{
			Injuries.RemoveAt(i);
			OnInjuryCleared.Broadcast(Type);
			return;
		}
	}
}

void UGAHealthComponent::Revive(float HealthPercent)
{
	bDead = false;
	SetBleeding(false);
	Health = FMath::Clamp(MaxHealth * HealthPercent, 1.f, MaxHealth);
	OnHealthChanged.Broadcast(Health, Health);
}

bool UGAHealthComponent::HasInjury(EInjuryType Type) const
{
	for (const FInjuryState& Injury : Injuries)
	{
		if (Injury.Type == Type) { return true; }
	}
	return false;
}

void UGAHealthComponent::RestoreState(float NewHealth, const TArray<FInjuryState>& NewInjuries)
{
	const float Old = Health;
	bDead = false;
	Health = FMath::Clamp(NewHealth, 1.f, MaxHealth);
	Injuries = NewInjuries;
	OnHealthChanged.Broadcast(Health, Health - Old);
}

void UGAHealthComponent::SetBleeding(bool bNew)
{
	if (bBleeding == bNew) { return; }
	bBleeding = bNew;
	BleedTimeLeft = bNew ? BleedDuration : 0.f;
	OnBleedingChanged.Broadcast(bNew);
}
