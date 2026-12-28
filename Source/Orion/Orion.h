#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Orion.generated.h"

UCLASS()
class AOrionController : public APlayerController {
 GENERATED_BODY()
 TSet<FKey> HeldKeys;
public:
 virtual bool InputKey(const FInputKeyEventArgs& Args) override;
 virtual void FlushPressedKeys() override;
 FVector2D MoveAxes() const;
};

UCLASS()
class AOrionMode : public AGameModeBase {
 GENERATED_BODY()
public:
 AOrionMode();
 UFUNCTION(BlueprintCallable,Category="Orion") static void ImportOrion();
};
UCLASS()
class AOrionHUD : public AHUD {
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
};
UCLASS()
class AOrionPlayer : public ACharacter {
 GENERATED_BODY()
public:
 AOrionPlayer();
 virtual void BeginPlay() override;
 virtual void Tick(float Dt) override;
 UPROPERTY() TObjectPtr<class UCameraComponent> Eye;
 UPROPERTY() TObjectPtr<class UPhysicsHandleComponent> Grip;
 UPROPERTY() TObjectPtr<UPrimitiveComponent> Cart;
 UPROPERTY() TObjectPtr<UPrimitiveComponent> Focus;
 bool Pushing=false;
 int32 Count=0;
 UPROPERTY() TArray<TObjectPtr<UPrimitiveComponent>> Goods;
 virtual void CalcCamera(float Dt,FMinimalViewInfo& Out) override;
 bool Tape=true;
 float Stride=0, Motion=0, Lean=0;
 bool CanDropIntoCart(const UPrimitiveComponent* Item) const;
private:
 void StartCarry(UPrimitiveComponent& Item, float Yaw, float Reach);
 void UpdateCarry(UPrimitiveComponent& Item, const FVector& EyeLocation, const FRotator& Aim,
                  float Dt, float Scroll, bool Release, bool Toss);
 void UpdateVisibleHands(const FRotator& Aim);
 UPROPERTY() TObjectPtr<class UStaticMeshComponent> PawMeshes[2];
 UPROPERTY() TObjectPtr<class UStaticMeshComponent> SleeveMeshes[2];
 UPROPERTY() TObjectPtr<class UStaticMeshComponent> UpperSleeves[2];
 FQuat CarryOrientation = FQuat::Identity;
 float Range = 134.f;
 FVector CarryTarget = FVector::ZeroVector;
 float CartSteerYaw = 0.f;
public:
 float HP=100, BPM=72, Phase=.37f, Recovery=0, SampleTime=0;
 float Trace[155]={};
 int32 Head=0;
 FVector LastCartSpeed=FVector::ZeroVector;
 void Pulse(float Dt, float Effort);
};
