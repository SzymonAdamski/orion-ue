#include "Orion.h"
#include "CartGeometry.h"
#if WITH_EDITOR
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "StaticMeshAttributes.h"
#include "MeshDescription.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "PhysicsEngine/BodySetup.h"
#include "UObject/SavePackage.h"
#include "Serialization/MemoryReader.h"
#endif
void AOrionMode::ImportOrion(){
#if WITH_EDITOR
 const FString Dir=FPaths::ProjectDir()/TEXT("SourceArt");
 TArray<FString> Files;
 IFileManager::Get().FindFiles(Files,*Dir,TEXT("meshbin"));
 for(const FString& File:Files){
  FString Name=FPaths::GetBaseFilename(File), Path=TEXT("/Game/Orion/Models/")+Name;
  if(FPackageName::DoesPackageExist(Path))continue;
  TArray<uint8> Data;
  if(!FFileHelper::LoadFileToArray(Data,*(Dir/File)))continue;
  FMemoryReader R(Data); int32 Nv=0,Ni=0; R<<Nv<<Ni;
  if(Nv<=0||Ni<=0||Ni%3||36LL*Nv+4LL*Ni+8!=Data.Num()) continue;
  FMeshDescription M;
  FStaticMeshAttributes Attr(M); Attr.Register();
  auto Pos=Attr.GetVertexPositions(); auto Col=Attr.GetVertexInstanceColors();
  auto Norm=Attr.GetVertexInstanceNormals(); auto UV=Attr.GetVertexInstanceUVs(); UV.SetNumChannels(1);
  auto Group=M.CreatePolygonGroup(); Attr.GetPolygonGroupMaterialSlotNames()[Group]=TEXT("Surface");
  TArray<FVector3f> N,C;
  FBox Bounds(ForceInit);
  for(int32 I=0;I<Nv;I++){
   FVector3f P,A,B; R<<P<<A<<B; Bounds+=FVector(P);
   Pos[M.CreateVertex()]=P; N.Add(A); C.Add(B);
  }
  for(int32 I=0;I<Ni;I+=3){
   TArray<FVertexInstanceID> Tri;
   for(int32 J=0;J<3;J++){
    int32 K; R<<K; check(N.IsValidIndex(K));
    auto Id=M.CreateVertexInstance(FVertexID(K));
    Norm[Id]=N[K]; Col[Id]=FVector4f(C[K],1);
    auto P=Pos[FVertexID(K)]; UV.Set(Id,0,FVector2f(P.Y+P.X*.31f,P.Z+P.X*.33f)*.04f);
    Tri.Add(Id);
   }
   M.CreateTriangle(Group,Tri);
  }
  UPackage* Pkg=CreatePackage(*Path);
  auto* Mesh=NewObject<UStaticMesh>(Pkg,*Name,RF_Public|RF_Standalone);
  Mesh->GetStaticMaterials().Add(FStaticMaterial(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Orion/M_Loot.M_Loot")),TEXT("Surface")));
  auto& Src=Mesh->AddSourceModel();
  Src.BuildSettings.bGenerateLightmapUVs=false;
  Src.BuildSettings.bRecomputeNormals=false;
  Src.BuildSettings.bRecomputeTangents=true;
  Src.BuildSettings.bUseMikkTSpace=false;
  Mesh->CreateMeshDescription(0,MoveTemp(M)); Mesh->CommitMeshDescription(0);
  Mesh->CreateBodySetup();
  auto* Body=Mesh->GetBodySetup();
  Body->CollisionTraceFlag=CTF_UseSimpleAsComplex;
  auto Box=[Body](FVector Center,FVector Size){
   FKBoxElem B(Size.X,Size.Y,Size.Z); B.Center=Center; Body->AggGeom.BoxElems.Add(B);
  };
  if(Name==TEXT("Cart")){
   Box({0,0,62},{107,76,3});
   Box({0,0,18},{104,74,4});
   for(float A:{-1.f,1.f}){
    Box({0,36.5*A,84},{107,3,44}); Box({52*A,0,84},{3,73,44});
    for(float B:{-1.f,1.f})Box({43*A,32*B,9},{12,7,18});
   }
   Box({-68,0,111},{6,76,6});
  }
  else if(Name==TEXT("LowCart")){
   using namespace OrionCart;
   const float Height = Rim - Bed;
   Box({0,0,Bed},{2*HalfLength+3,2*HalfWidth+Wall,Wall});
   Box({0,0,18},{104,74,4});
   for(float Sign:{-1.f,1.f}){
    Box({0,HalfWidth*Sign,(Rim+Bed)/2},{2*HalfLength+3,Wall,Height});
    Box({HalfLength*Sign,0,(Rim+Bed)/2},{Wall,2*HalfWidth,Height});
    for(float Other:{-1.f,1.f})Box({43*Sign,32*Other,9},{12,7,18});
   }
   Box({-68,0,111},{6,76,6});
  }else Box(Bounds.GetCenter(),Bounds.GetSize());
  Mesh->Build(false);
  FAssetRegistryModule::AssetCreated(Mesh);
  FSavePackageArgs Args; Args.TopLevelFlags=RF_Public|RF_Standalone;
  auto Dest=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
  UPackage::SavePackage(Pkg,Mesh,*Dest,Args);
 }
#endif
}
