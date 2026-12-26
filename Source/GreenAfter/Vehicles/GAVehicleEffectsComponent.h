// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// Vehicle feel + damage: per-surface tire grip (GDD 4.3), weather wetness friction,
// 5-zone impact damage with deformation thresholds, detached-wheel spawning,
// surface dust/skid Niagara. See docs/06 for the tire-config asset table.
#pragma once

#include "Components/ActorComponent.h"
#include "GATypes.h"
#include "GAVehicleEffectsComponent.generated.h"

class UTireConfig;
class UNiagaraSystem;
class AGAWeatherManager;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnVehicleDamaged, EDamageZone, Zone, float, Amount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnZoneFailed, EDamageZone, Zone);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSurfaceChanged, FName, SurfaceName);

UCLASS(ClassGroup = (GA), meta = (BlueprintSpawnableComponent))
class GREENAFTER_API UGAVehicleEffectsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGAVehicleEffectsComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(BlueprintAssignable, Category = "GA|Vehicle") FOnVehicleDamaged OnVehicleDamaged;
	UPROPERTY(BlueprintAssignable, Category = "GA|Vehicle") FOnZoneFailed OnZoneFailed;
	UPROPERTY(BlueprintAssignable, Category = "GA|Vehicle") FOnSurfaceChanged OnSurfaceChanged;

protected:
	void DetectSurface();
	void ApplyGrip(float WetMultiplier);
	UFUNCTION()
	void OnBodyHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		FVector NormalImpulse, const FHitResult& Hit);
	void RegisterImpact(const FVector& WorldImpactPoint, float DeltaSpeedCmS);
	UFUNCTION()
	void OnWeatherChanged(EWeatherState NewState);

	/** TireConfig assets, one per wheel, same order as the movement component's WheelSetups. */
	UPROPERTY(EditDefaultsOnly, Category = "GA|Vehicle")
	TArray<TObjectPtr<UTireConfig>> TireConfigs;

	/** Wheel bone names for surface traces (match the physics-asset wheel bodies). */
	UPROPERTY(EditDefaultsOnly, Category = "GA|Vehicle")
	TArray<FName> WheelBoneNames = { TEXT("wheel_fl"), TEXT("wheel_fr"), TEXT("wheel_rl"), TEXT("wheel_rr") };

	/** Absolute friction per surface physical material (GDD 4.3 table). */
	UPROPERTY(EditDefaultsOnly, Category = "GA|Vehicle")
	TMap<TObjectPtr<UPhysicalMaterial>, float> SurfaceFriction;

	/** Friction multiplier while wet (weather Wetness > 0.5). */
	UPROPERTY(EditDefaultsOnly, Category = "GA|Vehicle") float WetFrictionMultiplier = 0.68f;

	/** Impact-speed (cm/s delta) thresholds: crunch / structural / zone failure. */
	UPROPERTY(EditDefaultsOnly, Category = "GA|Vehicle") float ImpactThreshold_Crunch = 300.f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Vehicle") float ImpactThreshold_Structural = 700.f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Vehicle") float ImpactThreshold_Failure = 1200.f;

	/** Zone failure at this accumulated damage. */
	UPROPERTY(EditDefaultsOnly, Category = "GA|Vehicle") float ZoneFailureDamage = 100.f;

	/** Mesh used for the detached-wheel prop (assigned on BP for wheels that can pop). */
	UPROPERTY(EditDefaultsOnly, Category = "GA|Vehicle") TObjectPtr<UStaticMesh> DetachedWheelMesh;

	/** Dust/skid Niagara spawned on loose surfaces (gravel/mud/snow). */
	UPROPERTY(EditDefaultsOnly, Category = "GA|Vehicle") TObjectPtr<UNiagaraSystem> SurfaceDustEffect;

	float WetMultiplier = 1.f;
	FName CurrentSurfaceName = NAME_None;
	FVector LastFrameVelocity = FVector::ZeroVector;
	float DustSpawnTimer = 0.f;
	TMap<EDamageZone, float> ZoneDamage;
	TSet<EDamageZone> DetachedZones;
	TWeakObjectPtr<AGAWeatherManager> WeatherManager;
};
