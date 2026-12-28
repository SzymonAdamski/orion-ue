#include "Orion.h"
#include "CartGeometry.h"
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl,Orion,"Orion");
AOrionMode::AOrionMode(){ PlayerControllerClass=AOrionController::StaticClass(); DefaultPawnClass=AOrionPlayer::StaticClass(); HUDClass=AOrionHUD::StaticClass(); }
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Engine/Canvas.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerInput.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "InputKeyEventArgs.h"
bool AOrionController::InputKey(const FInputKeyEventArgs& Args){
 const FKey K=Args.Key;
 if(K==EKeys::W||K==EKeys::A||K==EKeys::S||K==EKeys::D||K==EKeys::Up||K==EKeys::Left||K==EKeys::Down||K==EKeys::Right){
  if(Args.Event==IE_Released)HeldKeys.Remove(K);
  else if(Args.Event==IE_Pressed||Args.Event==IE_Repeat)HeldKeys.Add(K);
  return true;
 }
 return Super::InputKey(Args);
}
void AOrionController::FlushPressedKeys(){HeldKeys.Reset();Super::FlushPressedKeys();}
FVector2D AOrionController::MoveAxes() const{
 auto Down=[this](FKey A,FKey B){return HeldKeys.Contains(A)||HeldKeys.Contains(B)?1.:0.;};
 return FVector2D(Down(EKeys::W,EKeys::Up)-Down(EKeys::S,EKeys::Down),
                  Down(EKeys::D,EKeys::Right)-Down(EKeys::A,EKeys::Left)).GetSafeNormal();
}
void AOrionPlayer::Pulse(float Dt,float Effort){
 const FVector V=Cart?Cart->GetPhysicsLinearVelocity()*FVector(1,1,0):FVector::ZeroVector;
 Recovery=FMath::Max(0.f,Recovery-Dt);
 if(Pushing && Recovery<2 && LastCartSpeed.Size()>155 && (V-LastCartSpeed).Size()>138){
  HP=FMath::Max(0.f,HP-20); Recovery=4;
 }
 LastCartSpeed=V;
 if(HP>0 && Recovery==0 && Effort==0 && V.Size()<15)HP=FMath::Min(100.f,HP+4*Dt);
 float Target=72+Effort+(100-HP)*.84f;
 BPM=HP>0?FMath::FInterpConstantTo(BPM,Target,Dt,Target>BPM?25:10):0;
 SampleTime+=Dt;
 while(SampleTime>=.01f){
  SampleTime-=.01f;
  Phase=FMath::Frac(Phase+BPM/6000.f);
  auto Peak=[this](float At,float Width){return FMath::Exp(-FMath::Square((Phase-At)/Width));};
  Trace[Head]=HP>0?3*Peak(.09,.032)-4*Peak(.205,.017)+18*Peak(.246,.018)-8*Peak(.29,.021)+5*Peak(.5,.065):0;
  Head=(Head+1)%155;
 }
}
namespace {
float LootMass(const UStaticMeshComponent& Body)
{
 const FName Model = Body.GetStaticMesh()->GetFName();
 if(Model == TEXT("TubeTV")) return 21.f;
 if(Model == TEXT("Receiver")) return 8.f;
 if(Model == TEXT("Boombox")) return 5.5f;
 const FVector Size = 2 * Body.GetStaticMesh()->GetBounds().BoxExtent;
 return FMath::Clamp(Size.X * Size.Y * Size.Z / 5500., .18, 3.2);
}

float CarryWeight(const UPrimitiveComponent& Item)
{
 const float MassRatio = FMath::Clamp((Item.GetMass() - .45f) / 20.55f, 0.f, 1.f);
 return FMath::Sqrt(MassRatio);
}
}

AOrionPlayer::AOrionPlayer(){
 PrimaryActorTick.bCanEverTick=true;
 GetCapsuleComponent()->InitCapsuleSize(32,88);
 Eye=CreateDefaultSubobject<UCameraComponent>(TEXT("View")); Eye->SetupAttachment(GetRootComponent());
 Eye->SetRelativeLocation(FVector(0,0,72)); Eye->bUsePawnControlRotation=true; Eye->FieldOfView=88;
 Grip=CreateDefaultSubobject<UPhysicsHandleComponent>(TEXT("Hands"));
 Grip->SetLinearStiffness(3600); Grip->SetLinearDamping(165); Grip->SetInterpolationSpeed(14);
 for(int32 Side = 0; Side < 2; Side++){
  PawMeshes[Side] = CreateDefaultSubobject<UStaticMeshComponent>(Side ? TEXT("RightPaw") : TEXT("LeftPaw"));
  SleeveMeshes[Side] = CreateDefaultSubobject<UStaticMeshComponent>(Side ? TEXT("RightSleeve") : TEXT("LeftSleeve"));
  UpperSleeves[Side] = CreateDefaultSubobject<UStaticMeshComponent>(Side ? TEXT("RightUpperSleeve") : TEXT("LeftUpperSleeve"));
  for(auto* Component : {PawMeshes[Side].Get(), SleeveMeshes[Side].Get(), UpperSleeves[Side].Get()}){
   Component->SetupAttachment(GetRootComponent());
   Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Component->SetCastShadow(false);
   Component->SetVisibility(false);
  }
 }
 GetCharacterMovement()->MaxWalkSpeed=255;
 GetCharacterMovement()->MaxStepHeight=20;
 GetCharacterMovement()->bEnablePhysicsInteraction=false;
}
void AOrionPlayer::BeginPlay(){
 Super::BeginPlay();
 Pulse(1.56f,0);
 auto* Sleeve = LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Orion/Models/CoatSleeve.CoatSleeve"));
 for(int32 Side = 0; Side < 2; Side++){
  const TCHAR* Path = Side ? TEXT("/Game/Orion/Models/RightPaw.RightPaw") : TEXT("/Game/Orion/Models/LeftPaw.LeftPaw");
  PawMeshes[Side]->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,Path));
  SleeveMeshes[Side]->SetStaticMesh(Sleeve);
  UpperSleeves[Side]->SetStaticMesh(Sleeve);
 }
 if(auto* TapeFX=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Orion/M_Hi8.M_Hi8")))
  Eye->AddOrUpdateBlendable(TapeFX,1.f);
 auto& PP=Eye->PostProcessSettings;
 PP.bOverride_BloomIntensity=true; PP.BloomIntensity=.86f;
 PP.bOverride_MotionBlurAmount=true; PP.MotionBlurAmount=.17f;
 PP.bOverride_VignetteIntensity=true; PP.VignetteIntensity=.16f;
 for(TActorIterator<AStaticMeshActor> It(GetWorld());It;++It){
  bool Basket=It->ActorHasTag("Cart");
  if(!Basket && !It->ActorHasTag("Item"))continue;
  auto* Body=It->GetStaticMeshComponent();
  Body->SetCollisionProfileName(TEXT("PhysicsActor")); Body->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
  Body->SetUseCCD(true); Body->SetSimulatePhysics(true);
  Body->SetMassOverrideInKg(NAME_None,Basket ? 24.f : LootMass(*Body),true);
  Body->SetLinearDamping(Basket?2.f:.32f); Body->SetAngularDamping(Basket?5.f:1.6f);
  if(Basket)Cart=Body;
  else{ Goods.Add(Body); Body->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore); }
 }
 if(auto* PC=Cast<APlayerController>(Controller))PC->SetInputMode(FInputModeGameOnly());
 UE_LOG(LogTemp,Display,TEXT("Orion ready: %d items, cart %d"),Goods.Num(),Cart!=nullptr);
}
void AOrionPlayer::CalcCamera(float Dt,FMinimalViewInfo& Out){
 Super::CalcCamera(Dt,Out);
 if(!Tape)return;
 float T=GetWorld()->GetTimeSeconds();
 Out.Location.Z+=Motion*1.35f*FMath::Sin(2*Stride)+.35f*FMath::Sin(T*1.84f);
 Out.Rotation.Roll+=Lean+Motion*.45f*FMath::Sin(Stride)+.12f*FMath::Sin(1.34f*T);
 Out.Rotation.Pitch+=.09f*FMath::Sin(T*2.15f)+.14f*Motion*FMath::Cos(2*Stride);
}
void AOrionPlayer::StartCarry(UPrimitiveComponent& Item, float Yaw, float Reach)
{
 const float Weight = CarryWeight(Item);
 Grip->SetLinearStiffness(FMath::Lerp(4600.f, 2950.f, Weight));
 Grip->SetLinearDamping(FMath::Lerp(230.f, 320.f, Weight));
 Grip->SetAngularStiffness(FMath::Lerp(2600.f, 840.f, Weight));
 Grip->SetAngularDamping(FMath::Lerp(310.f, 185.f, Weight));
 Grip->SetInterpolationSpeed(FMath::Lerp(18.f, 5.f, Weight));
 Range = FMath::Clamp(Reach, 92.f, 210.f);
 CarryTarget = Item.GetCenterOfMass();
 CarryOrientation = FRotator(0, Yaw, 0).Quaternion().Inverse() * Item.GetComponentQuat();
 Grip->GrabComponentAtLocationWithRotation(&Item, NAME_None, Item.GetCenterOfMass(), Item.GetComponentRotation());
}

void AOrionPlayer::UpdateCarry(UPrimitiveComponent& Item, const FVector& EyeLocation, const FRotator& Aim,
                               float Dt, float Scroll, bool Release, bool Toss)
{
 if(FVector::DistSquared(EyeLocation, Item.GetCenterOfMass()) > FMath::Square(330.f))
 {
  Grip->ReleaseComponent();
  return;
 }
 const float Weight = CarryWeight(Item);
 if(Release || Toss)
 {
  Grip->ReleaseComponent();
  if(Toss)
   Item.AddImpulse(Aim.Vector() * FMath::Lerp(335.f, 98.f, Weight), NAME_None, true);
  return;
 }
 Range = FMath::Clamp(Range + Scroll * 14.f, FMath::Lerp(75.f, 100.f, Weight), FMath::Lerp(155.f, 179.f, Weight));
 const FVector Target = EyeLocation + Aim.Vector() * Range;
 const float FollowSpeed = FMath::Lerp(970.f, 245.f, Weight);
 CarryTarget = FMath::VInterpConstantTo(CarryTarget, Target, Dt, FollowSpeed);
 CarryTarget = Target + (CarryTarget - Target).GetClampedToMaxSize(FMath::Lerp(12.f, 57.f, Weight));
 const FVector LocalLag = FRotator(0, Aim.Yaw, 0).UnrotateVector(Target - Item.GetCenterOfMass());
 // Let the body follow the spring. Tilt the grip slightly while it catches up.
 const float Heel = FMath::Lerp(.08f, .34f, Weight);
 const FRotator Swing(FMath::Clamp(-LocalLag.X * Heel, -23., 23.), Aim.Yaw,
                      FMath::Clamp(LocalLag.Y * Heel, -24., 24.));
 Grip->SetTargetLocationAndRotation(CarryTarget, (Swing.Quaternion() * CarryOrientation).Rotator());
}

void AOrionPlayer::UpdateVisibleHands(const FRotator& Aim)
{
 auto* Item = Cast<UStaticMeshComponent>(Grip->GetGrabbedComponent());
 const bool Both = Pushing || (Item && Item->GetMass() >= 5.f);
 const FVector Origin = Eye->GetComponentLocation();
 for(int32 Side = 0; Side < 2; Side++)
 {
  auto* Palm = PawMeshes[Side].Get();
  auto* Sleeve = SleeveMeshes[Side].Get();
  const bool Show = HP > 0 && ((Side == 1 && Item) || Both);
  Palm->SetVisibility(Show);
  Sleeve->SetVisibility(Show);
  UpperSleeves[Side]->SetVisibility(Show);
  if(!Show) continue;
  const float Sign = Side ? 1.f : -1.f;
  const FVector Shoulder = Origin + Aim.RotateVector(FVector(6, Sign*26, -48));
  FVector Contact;
  if(Pushing && Cart)
  {
   Contact = Cart->GetComponentTransform().TransformPosition(FVector(-68, Sign*24, 111));
  }
  else if(Item)
  {
   FVector Min, Max;
   Item->GetLocalBounds(Min, Max);
   const FVector Center = (Min + Max) * .5f;
   const FVector Extent = (Max - Min) * .5f;
   const FVector Approach = Item->GetComponentTransform().InverseTransformVectorNoScale(
    Aim.RotateVector(FVector(-.65,Sign*(Both ? 1.25 : .85),-.82)));
   // Find the contact point on the visible surface of the moving mesh bounds.
   const double Scale = FMath::Max3(FMath::Abs(Approach.X)/FMath::Max(Extent.X, .1),
     FMath::Abs(Approach.Y)/FMath::Max(Extent.Y, .1), FMath::Abs(Approach.Z)/FMath::Max(Extent.Z, .1));
   Contact = Item->GetComponentTransform().TransformPosition(Center + Approach / FMath::Max(Scale, .01));
  }
  else continue;

  const FVector Elbow = FMath::Lerp(Shoulder,Contact,.55f) + Aim.RotateVector(FVector(0,Sign*10,-13));
  const FVector Direction = (Contact-Elbow).GetSafeNormal();
  const FVector Up = Aim.RotateVector(FVector::UpVector);
  const FQuat Rotation = FRotationMatrix::MakeFromXZ(Direction,Up).ToQuat();
  const FVector Wrist = Contact - Direction*8;
  Palm->SetWorldLocationAndRotation(Wrist,Rotation);
  Sleeve->SetWorldLocationAndRotation(Elbow,Rotation);
  Sleeve->SetWorldScale3D(FVector(FVector::Distance(Elbow,Wrist)/30.,1.15,1.15));
  const FQuat UpperRotation = FRotationMatrix::MakeFromXZ((Elbow-Shoulder).GetSafeNormal(),Up).ToQuat();
  UpperSleeves[Side]->SetWorldLocationAndRotation(Shoulder,UpperRotation);
  UpperSleeves[Side]->SetWorldScale3D(FVector((FVector::Distance(Shoulder,Elbow)+2.)/30.,1.27,1.26));
 }
}

bool AOrionPlayer::CanDropIntoCart(const UPrimitiveComponent* Item) const
{
 if(!Cart || !Item) return false;
 FVector Min, Max;
 if(const auto* Mesh = Cast<UStaticMeshComponent>(Item)) Mesh->GetLocalBounds(Min, Max);
 else return false;
 const FTransform CartTransform = Cart->GetComponentTransform();
 for(int Corner = 0; Corner < 8; ++Corner)
 {
  const FVector ItemCorner((Corner & 1) ? Max.X : Min.X, (Corner & 2) ? Max.Y : Min.Y, (Corner & 4) ? Max.Z : Min.Z);
  const FVector InCart = CartTransform.InverseTransformPosition(Item->GetComponentTransform().TransformPosition(ItemCorner));
  if(FMath::Abs(InCart.X) >= OrionCart::HalfLength-1.5 || FMath::Abs(InCart.Y) >= OrionCart::HalfWidth-1.5 || InCart.Z < OrionCart::Rim) return false;
 }
 return true;
}

void AOrionPlayer::Tick(float Dt){
 Super::Tick(Dt);
 auto* PC=Cast<AOrionController>(Controller);
 if(!PC)return;
 if(!PC->PlayerInput)return;
 float DX=PC->PlayerInput->GetRawKeyValue(EKeys::MouseX);
 float DY=PC->PlayerInput->GetRawKeyValue(EKeys::MouseY);
 if(PC->WasInputKeyJustPressed(EKeys::V)){
  Tape=!Tape;
  Eye->PostProcessBlendWeight=Tape?1.f:0.f;
 }
 float Speed=GetVelocity().Size2D();
 Stride+=Dt*Speed*.036f;
 Motion=FMath::FInterpTo(Motion,FMath::Min(1.f,Speed/226.f),Dt,7.f);
 Lean=FMath::FInterpTo(Lean,FMath::Clamp(-DX*.005f/FMath::Max(.001f,Dt),-1.f,1.f),Dt,5.f);
 auto Rot=PC->GetControlRotation().GetNormalized();
 Rot.Yaw+=DX*(Pushing?.115:.14);
 Rot.Pitch=FMath::Clamp(Rot.Pitch+DY*.14,-82.,78.);
 const bool Test=FParse::Param(FCommandLine::Get(),TEXT("OrionTest"));
 const float T=GetWorld()->GetTimeSeconds();
 const bool HeavyTest = FParse::Param(FCommandLine::Get(), TEXT("CarryTest"));
 if(HeavyTest && Cart)
 {
  static int Stage = 0;
  static UPrimitiveComponent* Television = nullptr;
  static FRotator PickupAim;
  if(T > 1 && Stage == 0)
  {
   for(auto Item: Goods)
    if(Item->GetMass() > 20.f) Television = Item;
   if(!Television){PC->ConsoleCommand(TEXT("quit"));return;}
   SetActorLocation({-555,-80,89},false,nullptr,ETeleportType::TeleportPhysics);
   Television->SetWorldLocationAndRotation({-399,-80,33}, FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
   Cart->SetWorldLocationAndRotation({-555,77,2}, FRotator(0,90,0), false, nullptr, ETeleportType::TeleportPhysics);
   PickupAim = (Television->GetCenterOfMass() - Eye->GetComponentLocation()).Rotation();
   Stage = 1;
  }
  if(Stage >= 1)
  {
   Rot = FRotator(FMath::Lerp(PickupAim.Pitch, 5., FMath::Clamp((T-2.25f)*2,0.f,1.f)),
                  FMath::Lerp(PickupAim.Yaw, 90., FMath::Clamp(T-2.8f,0.f,1.f)), 0);
   if(T > 2 && Stage == 1){StartCarry(*Television, Rot.Yaw, 157.f);Stage++;}
   if(T > 3.86 && Stage == 2)
   {
    const FVector Target = Eye->GetComponentLocation() + Rot.Vector() * Range;
    UE_LOG(LogTemp, Display, TEXT("Carry turn: mass %.1f, lag %.1f cm, speed %.0f"),
          Television->GetMass(), FVector::Dist(Target, Television->GetCenterOfMass()), GetCharacterMovement()->MaxWalkSpeed);
    Stage++;
   }
   if(T > 5.25 && Stage == 3)
   {
    UE_LOG(LogTemp, Display, TEXT("Carry drop guide %d TV %s"), CanDropIntoCart(Television), *Cart->GetComponentTransform().InverseTransformPosition(Television->GetCenterOfMass()).ToString());
    FScreenshotRequest::RequestScreenshot(TEXT("CarryHeavy.png"),true,false);
    Stage++;
   }
   if(T > 5.7 && Stage == 4){Grip->ReleaseComponent();Stage++;}
   if(T > 7 && Stage == 5){UE_LOG(LogTemp, Display, TEXT("Carry test: basket count %d TV %s"), Count, *Cart->GetComponentTransform().InverseTransformPosition(Television->GetCenterOfMass()).ToString());Stage++;PC->ConsoleCommand(TEXT("quit"));}
  }
 }
 if(Test && Cart){
  static int Stage=0;
  static bool TestMouseDown=false;
  if((T>4 && T<6.25)!=TestMouseDown){
   TestMouseDown=!TestMouseDown;
   PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::LeftMouseButton,
    TestMouseDown?IE_Pressed:IE_Released,TestMouseDown?1:0));
  }
  if(T>2 && Stage==0){FScreenshotRequest::RequestScreenshot(TEXT("Entry.png"),true,false);Stage++;}
  if(T>3 && Stage==1){
   SetActorLocation({440,-94,89},false,nullptr,ETeleportType::TeleportPhysics);
   Cart->SetWorldLocationAndRotation({440,22,2},FRotator(0,90,0),false,nullptr,ETeleportType::TeleportPhysics);Stage++;
  }
  if(T>3)Rot=FRotator(-17+FMath::Clamp((T-4.25)*40.,0.,14.),90*FMath::Clamp(T-4.7,0.,1.),0);
  if(T>3.7 && Stage==2){FScreenshotRequest::RequestScreenshot(TEXT("Counter.png"),true,false);Stage++;}
  if(T>5.95 && Stage==3){FScreenshotRequest::RequestScreenshot(TEXT("Drop.png"),true,false);Stage++;}
  if(T>7 && Stage==4){FScreenshotRequest::RequestScreenshot(TEXT("Basket.png"),true,false);Stage++;CartSteerYaw=Rot.Yaw;Pushing=true;}
  if(T>7.2 && T<8.15)AddMovementInput(FVector::RightVector);
  if(T>8.6 && Stage==5){
   UE_LOG(LogTemp,Display,TEXT("Test end: cart %s count %d"),*Cart->GetComponentLocation().ToString(),Count);
   Stage++; PC->ConsoleCommand(TEXT("quit"));
  }
 }
 const bool DoorTest = FParse::Param(FCommandLine::Get(),TEXT("DoorTest"));
 if((DoorTest || FParse::Param(FCommandLine::Get(),TEXT("DriveTest"))) && Cart){
  static int Stage=0;
  static FVector InitialCart;
  auto Key=[PC](FKey K, EInputEvent Event){
   PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Event,Event==IE_Released?0:1));
  };
  if(T>1.5 && Stage==0){InitialCart=Cart->GetComponentLocation();Key(EKeys::F,IE_Pressed);Stage++;}
  if(T>1.85 && Stage==1){
   UE_LOG(LogTemp,Display,TEXT("Drive after F: pushing %d, cart %s, player %s"),Pushing,*Cart->GetComponentLocation().ToString(),*GetActorLocation().ToString());
   Key(EKeys::F,IE_Released);Key(EKeys::W,IE_Pressed);Stage++;
  }
  if(T>2.65 && Stage==2){
   UE_LOG(LogTemp,Display,TEXT("Drive straight: pushing %d, delta %s"),Pushing,*(Cart->GetComponentLocation()-InitialCart).ToString());
   Stage++;
  }
  if(!DoorTest && T>2.65)Rot.Yaw=90.*FMath::Clamp((T-2.65)*1.8,0.,1.);
  if(DoorTest && T>5.85 && Stage==3){
   UE_LOG(LogTemp,Display,TEXT("Drive through Stereo: pushing %d, cart %s"),Pushing,*Cart->GetComponentLocation().ToString());
   FScreenshotRequest::RequestScreenshot(TEXT("LowCartDrive.png"),true,false);
   Key(EKeys::W,IE_Released); Key(EKeys::S,IE_Pressed); Stage++;
  }
  if(DoorTest && T>7 && Stage==4){
   UE_LOG(LogTemp,Display,TEXT("Drive backing out: pushing %d, cart %s"),Pushing,*Cart->GetComponentLocation().ToString());
   Key(EKeys::S,IE_Released); Stage++; PC->ConsoleCommand(TEXT("quit"));
  }
  if(!DoorTest && T>3.9 && Stage==3){
   UE_LOG(LogTemp,Display,TEXT("Drive corner: pushing %d, cart %s, player %s"),Pushing,*Cart->GetComponentLocation().ToString(),*GetActorLocation().ToString());
   Key(EKeys::W,IE_Released);Stage++;PC->ConsoleCommand(TEXT("quit"));
  }
 }
 PC->SetControlRotation(Rot);
 FVector Forward=FRotator(0,Rot.Yaw,0).Vector(), Right=FVector::UpVector^Forward;
 if(FParse::Param(FCommandLine::Get(),TEXT("WalkTest"))){
  static int Step=-1;
  static FVector Prev,OldCart;
  int Next=FMath::FloorToInt(T/.72f);
  if(Next!=Step){
   const FKey Keys[]={EKeys::W,EKeys::S,EKeys::A,EKeys::D};
   if(Step>=1){
    PC->InputKey(FInputKeyEventArgs::CreateSimulated(Keys[(Step-1)%4],IE_Released,0));
    UE_LOG(LogTemp,Display,TEXT("Walk %d player %s cart %s bpm %.0f"),Step,*(GetActorLocation()-Prev).ToString(),*(Cart->GetComponentLocation()-OldCart).ToString(),BPM);
   }
   Step=Next; Prev=GetActorLocation();OldCart=Cart->GetComponentLocation();
   if(Step==1)FScreenshotRequest::RequestScreenshot(TEXT("Vitals.png"),true,false);
   if(Step==5){GetCharacterMovement()->StopMovementImmediately(); SetActorLocation(Cart->GetComponentLocation()+FVector(-133,0,89),false,nullptr,ETeleportType::TeleportPhysics);Prev=GetActorLocation(); Pushing=true;}
   if(Step>=1&&Step<=8)PC->InputKey(FInputKeyEventArgs::CreateSimulated(Keys[(Step-1)%4],IE_Pressed,1));
   if(Step==9)PC->ConsoleCommand(TEXT("quit"));
  }
 }
 const FVector2D Axes=PC->MoveAxes();
 Pulse(Dt,GetVelocity().Size2D()>12?(Pushing?33.f:18.f):0.f);
 if(HP>0)AddMovementInput(Forward*Axes.X+Right*Axes.Y);
 if(PC->WasInputKeyJustPressed(EKeys::R)){UGameplayStatics::OpenLevel(this,FName(*UGameplayStatics::GetCurrentLevelName(this)));return;}
 if(HP<=0){Pushing=false; Grip->ReleaseComponent();UpdateVisibleHands(Rot);return;}
 auto Start=Eye->GetComponentLocation(); auto Dir=Rot.Vector();
 FHitResult Hit; FCollisionQueryParams Params; Params.AddIgnoredActor(this);
 GetWorld()->LineTraceSingleByChannel(Hit,Start,Start+Dir*255,ECC_Visibility,Params);
 Focus=Hit.GetComponent();
 auto* Held=Grip->GetGrabbedComponent();
 if(Cart && PC->WasInputKeyJustPressed(EKeys::F) && !Held)
 {
  if(Pushing)Pushing = false;
  else if(FVector::Dist2D(Cart->GetComponentLocation(), Start) < 195)
  {
   CartSteerYaw = Rot.Yaw;
   Cart->WakeAllRigidBodies();
   Pushing = true;
  }
 }
 GetCharacterMovement()->MaxWalkSpeed = Held ? FMath::Lerp(252.f, 133.f, CarryWeight(*Held)) : 255.f;
 if(Cart && Pushing)
 {
  const FVector PlayerToCart = Cart->GetComponentLocation() - GetActorLocation();
  const double Reach = PlayerToCart.Size2D();
  if(Reach > 275.)
  {
   Pushing = false;
  }
  else
  {
   // Steer the cart through a turn while keeping the grip within reach of its actual position.
   const float Turn = FMath::FindDeltaAngleDegrees(CartSteerYaw, float(Rot.Yaw));
   CartSteerYaw = FRotator::NormalizeAxis(CartSteerYaw + FMath::Clamp(Turn, -170.f * Dt, 170.f * Dt));
   FVector Delta = FRotator(0, CartSteerYaw, 0).Vector() * 128.f - PlayerToCart;
   Delta.Z = 0;
   const FVector Velocity = Cart->GetPhysicsLinearVelocity() * FVector(1,1,0);
   const FVector Desired = (Delta * 7.f + GetVelocity() * FVector(1,1,0)).GetClampedToMaxSize(272.f);
   Cart->AddForce(((Desired - Velocity) * 20.f).GetClampedToMaxSize(2450.f), NAME_None, true);
   const double Spin = FMath::Clamp(FMath::FindDeltaAngleDegrees(Cart->GetComponentRotation().Yaw, double(CartSteerYaw)) * 6., -155., 155.);
   Cart->SetPhysicsAngularVelocityInDegrees({0, 0, Spin});
   GetCharacterMovement()->MaxWalkSpeed = FMath::GetMappedRangeValueClamped(
    FVector2D(165., 245.), FVector2D(177., 75.), Reach);
  }
 }
 if(!Pushing && !Held && Goods.Contains(Focus) && PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)){
  Held=Focus;
  if(Test)UE_LOG(LogTemp,Display,TEXT("Picked %s"),*Held->GetName());
  StartCarry(*Held, Rot.Yaw, FMath::Min(Hit.Distance, FMath::Lerp(116.f, 139.f, CarryWeight(*Held))));
 }
 if(Held)
 {
  UpdateCarry(*Held, Start, Rot, Dt, PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis),
              !HeavyTest && !PC->IsInputKeyDown(EKeys::LeftMouseButton),
              PC->WasInputKeyJustPressed(EKeys::RightMouseButton));
 }
 UpdateVisibleHands(Rot);
 Count=0;
 if(Cart)for(auto B:Goods){
  FVector Local=Cart->GetComponentTransform().InverseTransformPosition(B->GetCenterOfMass());
  if(B!=Grip->GetGrabbedComponent() && FMath::Abs(Local.X)<OrionCart::HalfLength &&
     FMath::Abs(Local.Y)<OrionCart::HalfWidth && Local.Z>OrionCart::Bed-1 && Local.Z<OrionCart::Rim+1)Count++;
 }
}
void AOrionHUD::DrawHUD(){
 Super::DrawHUD();
 auto* P=Cast<AOrionPlayer>(GetOwningPawn());
 if(!P||!Canvas)return;
 float X=Canvas->SizeX*.5f,Y=Canvas->SizeY*.5f;
 const float S=FMath::Clamp(Canvas->SizeX/1152.f,.68f,1.7f);
 const float L=2*X-256*S,Top=21*S;
 FLinearColor C=P->HP>80?FLinearColor(.2,1,.52):P->HP>30?FLinearColor(1,.62,.12):FLinearColor(1,.09,.07);
 auto Rect=[&](float x,float y,float w,float h,float alpha){
  DrawRect(FLinearColor(C.R,C.G,C.B,alpha),L+x*S,Top+y*S,w*S,h*S);
 };
 DrawRect(FLinearColor(.002,.012,.009,.9),L,Top,234*S,69*S);
 for(int i=0;i<20;i++)Rect(8+i*8,6,1,48,.09);
 for(int i=0;i<7;i++)Rect(8,6+i*8,153,1,.09);
 Rect(168,6,1,48,.32);
 Rect(8,60,218,4,.16);Rect(8,60,2.18f*P->HP,4,.96);
 float PrevY=0;
 for(int i=0;i<155;i++){
  float Y1=Top+(32-1.25f*P->Trace[(P->Head+i)%155])*S;
  if(i)DrawLine(L+(7+i)*S,PrevY,L+(8+i)*S,Y1,C,1.65f*S);
  PrevY=Y1;
 }
 DrawRect(C,L+160*S,PrevY-2*S,4*S,4*S);
 auto Label=[&](FString Text,float y,float Size){
  float W,H;GetTextSize(Text,W,H,nullptr,Size*S);
  DrawText(Text,C,L+201*S-W/2,Top+y*S,nullptr,Size*S);
 };
 Label(FString::FromInt(FMath::RoundToInt(P->BPM)),5,2.1);
 Label(TEXT("BPM"),35,1.12);
 if(P->HP<=0){DrawText(TEXT("Omdlenie   /   R   Od nowa"),C,X-130,Y,nullptr,1.8);return;}
 bool Loot=P->Goods.Contains(P->Focus);
 FLinearColor Cream(1,.86,.6);
 auto* Held = P->Grip->GetGrabbedComponent();
 bool Over = P->CanDropIntoCart(Held);
 DrawRect(Over?FLinearColor::Green:Loot?Cream:FLinearColor::White,X-2,Y-2,4,4);
 // The tape deck overlays its own fixed-width 5x7 characters after the lens pass.
 if(P->Tape){
  static const uint8 Glyphs[][7]={
   {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},
   {2,6,10,18,31,2,2},{31,16,30,1,1,17,14},{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},
   {14,17,17,14,17,17,14},{14,17,17,15,1,2,12},{0,6,6,0,6,6,0},{0,0,0,0,0,6,6},
   {30,17,17,30,20,18,17},{31,16,16,30,16,16,31},{14,17,16,16,16,17,14}};
  auto OSD=[&](const FString& Text,float X0,float Y0,float Unit){
   const FString Map=TEXT("0123456789:.REC");
   for(int Pass=0;Pass<2;Pass++){
    int N=0;
    for(TCHAR Ch:Text){
     int Id;
     if(Map.FindChar(Ch,Id))for(int Row=0;Row<7;Row++){
      int Mask=Glyphs[Id][Row];
      for(int Col=0;Col<5;){
       if(!(Mask&(16>>Col))){Col++;continue;}
       int Begin=Col++;
       while(Col<5 && (Mask&(16>>Col)))Col++;
       float Offset=Pass?0:Unit*.68f;
       DrawRect(Pass?FLinearColor(.97,.94,.82,.96):FLinearColor(0,0,0,.8),
        X0+(N*6+Begin)*Unit+Offset,Y0+Row*Unit+Offset,(Col-Begin)*Unit+.2f,Unit+.2f);
      }
     }
     N++;
    }
   }
  };
  float T=GetWorld()->GetTimeSeconds();
  int Sec=int(T);
  float U=FMath::Max(1.f,FMath::RoundToFloat(2*S));
  float X0=31*S,Y0=29*S;
  FLinearColor Red(1,.045,.02,FMath::Frac(T)<.72f?1.f:.32f);
  for(int I=-4;I<=4;I++){
   float Span=FMath::Sqrt(20.f-I*I);
   DrawRect(Red,X0+(4.5f-Span)*U,Y0+(I+3)*U,Span*2*U,U+.1f);
  }
  OSD(TEXT("REC"),X0+12*U,Y0,U);
  OSD(FString::Printf(TEXT("%02d:%02d:%02d"),Sec/3600,(Sec/60)%60,Sec%60),X0+35*U,Y0,U);
  OSD(TEXT("17.10.1997"),X0,Y*2-42*S,U);
 }
 DrawText(FString::Printf(TEXT("KOSZ  %02d"),P->Count),Cream,X*2-110*S,Y*2-45*S,nullptr,1.35f*S);
 FString Hint=P->Pushing?TEXT("F   Puść wózek"):P->Grip->GetGrabbedComponent()?TEXT("Zwolnij LPM   Upuść     |     PPM   Rzuć     |     Rolka   Zasięg"):Loot?TEXT("Przytrzymaj LPM   Podnieś"):P->Cart&&FVector::Dist2D(P->GetActorLocation(),P->Cart->GetComponentLocation())<195?TEXT("F   Pchaj wózek"):TEXT("");
 if(Over)Hint=TEXT("Mieści się nad koszem   /   Zwolnij LPM");
 else if(Held && Held->GetMass() >= 5.f)
  Hint = FString::Printf(TEXT("%.1f kg   /   Rolka  Zasięg     |     Zwolnij LPM  Upuść"), Held->GetMass());
 float W,H; GetTextSize(Hint,W,H,nullptr,1.4);
 if(!Hint.IsEmpty())DrawRect(FLinearColor(0,0,0,.62),X-W/2-9,Y*1.67-5,W+18,H+10);
 DrawText(Hint,Cream,X-W/2,Y*1.67,nullptr,1.4);

}
