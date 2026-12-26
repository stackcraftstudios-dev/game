// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
#include "Physics/GAImpactLibrary.h"

float UGAImpactLibrary::FallDamageFromSpeed(float SpeedCmS)
{
	const float S = FMath::Abs(SpeedCmS);
	if (S < FallSpeed_NoDamage) { return 0.f; }
	if (S < FallSpeed_Sprain)   { return 12.f; }   // 4-6 m: sprain territory
	if (S < FallSpeed_Fracture) { return 25.f; }   // 6-10 m: fracture
	// >10 m: linear ramp from 25 dmg at 14 m/s up to 120 dmg (heavy ragdoll, likely lethal)
	return FMath::Clamp(25.f + (S - FallSpeed_Fracture) * 0.12f, 25.f, 120.f);
}

EInjuryType UGAImpactLibrary::InjuryFromFallSpeed(float SpeedCmS)
{
	const float S = FMath::Abs(SpeedCmS);
	if (S < FallSpeed_Sprain)   { return EInjuryType::None; }
	if (S < FallSpeed_Fracture) { return EInjuryType::Sprain; }
	return EInjuryType::Fracture;
}
