// Build the editable Unreal materials once on the first project open. No
// Blueprint construction script or machine-specific asset path is required.
#include "AssetRegistry/AssetRegistryModule.h"
#include "HAL/FileManager.h"
#include "Engine/Texture2D.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

namespace
{
FString PackageName(const FString &Name)
{
    return TEXT("/Game/GeneratedSea/V07/") + Name;
}
template <class T> T *Existing(const FString &Name)
{
    const FString Package = PackageName(Name);
    if (!FPackageName::DoesPackageExist(Package)) return nullptr;
    return LoadObject<T>(nullptr, *(Package + TEXT(".") + Name));
}
template <class T> T *Create(const FString &Name)
{
    UPackage *Package = CreatePackage(*PackageName(Name));
    Package->FullyLoad();
    return NewObject<T>(Package, *Name, RF_Public | RF_Standalone);
}
void Save(UObject *Asset)
{
    UPackage *Package = Asset->GetOutermost();
    Asset->PostEditChange();
    FAssetRegistryModule::AssetCreated(Asset);
    Package->MarkPackageDirty();
    FSavePackageArgs Args;
    Args.TopLevelFlags = RF_Standalone | RF_Public;
    Args.SaveFlags = SAVE_NoError;
    const FString Filename =
        FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
    if (!UPackage::SavePackage(Package, Asset, *Filename, Args))
        UE_LOG(LogTemp, Error, TEXT("FirstSea could not save %s"), *Filename);
}

UTexture2D *CreateMap(const FString &Key)
{
    const FString Name = TEXT("T_") + Key;
    if (auto *Map = Existing<UTexture2D>(Name)) return Map;
    const FString File = FPaths::ProjectContentDir() / TEXT("FirstSea/Maps") / (Key + TEXT(".png"));
    TArray<uint8> Bytes;
    TArray64<uint8> Pixels;
    auto &Decoder = FModuleManager::LoadModuleChecked<IImageWrapperModule>("ImageWrapper");
    auto Reader = Decoder.CreateImageWrapper(EImageFormat::PNG);
    if (!FFileHelper::LoadFileToArray(Bytes, *File) || !Reader.IsValid() ||
        !Reader->SetCompressed(Bytes.GetData(), Bytes.Num()) || !Reader->GetRaw(ERGBFormat::BGRA, 8, Pixels))
    {
        UE_LOG(LogTemp, Error, TEXT("FirstSea could not decode %s"), *File);
        return nullptr;
    }
    auto *Map = Create<UTexture2D>(Name);
    const bool Normal = Key.EndsWith(TEXT("_Normal")) || Key == TEXT("Ripples");
    Map->SRGB = Key.EndsWith(TEXT("_Color"));
    Map->CompressionSettings = Normal ? TC_Normalmap : Map->SRGB ? TC_Default : TC_Masks;
    Map->bFlipGreenChannel = Normal;
    Map->Source.Init(static_cast<int32>(Reader->GetWidth()), static_cast<int32>(Reader->GetHeight()), 1, 1,
                     TSF_BGRA8, Pixels.GetData());
    Save(Map);
    return Map;
}
template <class T> T *Add(UMaterial *Material, int X, int Y)
{
    T *Expression = NewObject<T>(Material);
    Expression->MaterialExpressionEditorX = X;
    Expression->MaterialExpressionEditorY = Y;
    Material->GetExpressionCollection().AddExpression(Expression);
    return Expression;
}
UMaterialExpressionTextureSampleParameter2D *Sample(UMaterial *Material, const TCHAR *Key, UTexture2D *Map,
                                                    EMaterialSamplerType Type, int Y)
{
    auto *Node = Add<UMaterialExpressionTextureSampleParameter2D>(Material, -940, Y);
    Node->Texture = Map;
    Node->SamplerType = Type;
    Node->ParameterName = FName(Key);
    return Node;
}
void BuildSurface(const FString &Name, UTexture2D *Base = nullptr, UTexture2D *Normal = nullptr,
                  UTexture2D *Surface = nullptr)
{
    if (Existing<UMaterial>(Name)) return;
    const bool Masked = Name == TEXT("M_FirstSeaCanopy");
    if (Masked && !Base) return;
    if (Name == TEXT("M_FirstSeaPBR") && (!Base || !Normal || !Surface)) return;
    UMaterial *Material = Create<UMaterial>(Name);
    Material->TwoSided = true;
    auto *Data = Material->GetEditorOnlyData();
    auto *Color = Add<UMaterialExpressionVertexColor>(Material, -960, -514);
    auto *Tint = Add<UMaterialExpressionVectorParameter>(Material, -965, -752);
    Tint->ParameterName = TEXT("Tint");
    Tint->DefaultValue = FLinearColor::White;
    auto *Tinted = Add<UMaterialExpressionMultiply>(Material, -536, -502);
    Tinted->A.Connect(0, Color);
    Tinted->B.Connect(0, Tint);
    auto *Rough = Add<UMaterialExpressionScalarParameter>(Material, -521, 248);
    Rough->ParameterName = TEXT("Roughness");
    Rough->DefaultValue = .75f;
    auto *Metal = Add<UMaterialExpressionScalarParameter>(Material, -280, -161);
    Metal->ParameterName = TEXT("Metallic");
    Metal->DefaultValue = 0;
    auto *Light = Add<UMaterialExpressionScalarParameter>(Material, -422, 735);
    Light->ParameterName = TEXT("Glow");
    Light->DefaultValue = 0.f;
    auto *Emission = Add<UMaterialExpressionMultiply>(Material, -212, 666);
    Emission->A.Connect(0, Tinted);
    Emission->B.Connect(0, Light);
    Data->EmissiveColor.Connect(0, Emission);
    Data->Metallic.Connect(0, Metal);
    Data->BaseColor.Connect(0, Tinted);
    Data->Roughness.Connect(0, Rough);
    if (Base)
    {
        auto *Albedo = Sample(Material, TEXT("Grain"), Base, SAMPLERTYPE_Color, -260);
        auto *Grain = Add<UMaterialExpressionMultiply>(Material, -247, -362);
        Grain->A.Connect(0, Tinted);
        Grain->B.Connect(0, Albedo);
        Data->BaseColor.Connect(0, Grain);
        if (Masked)
        {
            Material->BlendMode = BLEND_Masked;
            Material->OpacityMaskClipValue = .31f;
            Data->OpacityMask.Connect(4, Albedo);
        }
    }
    if (Normal && Surface)
    {
        auto *Detail = Sample(Material, TEXT("Relief"), Normal, SAMPLERTYPE_Normal, 458);
        auto *ORM = Sample(Material, TEXT("Surface"), Surface, SAMPLERTYPE_Masks, 68);
        auto *Finish = Add<UMaterialExpressionMultiply>(Material, -247, 143);
        Finish->A.Connect(0, Rough);
        Finish->B.Connect(2, ORM);
        Data->Normal.Connect(0, Detail);
        Data->Roughness.Connect(0, Finish);
        Data->AmbientOcclusion.Connect(1, ORM);
    }
    Save(Material);
}
} // namespace
class FFirstSeaEditorModule final : public IModuleInterface
{
  public:
    void StartupModule() override
    {
        if (!GIsEditor || IsRunningCommandlet()) return;
        IFileManager::Get().MakeDirectory(*(FPaths::ProjectContentDir() / TEXT("GeneratedSea/V07")), true);
        BuildSurface(TEXT("M_FirstSeaColor"));
        BuildSurface(TEXT("M_FirstSeaCanopy"), CreateMap(TEXT("Canopy_Color")));
        UTexture2D *Base = nullptr, *Relief = nullptr, *Surface = nullptr;
        for (const FString Key :
             {TEXT("Oak"), TEXT("Basalt"), TEXT("Beach"), TEXT("Metal"), TEXT("Canvas"), TEXT("Hemp")})
        {
            Base = CreateMap(Key + TEXT("_Color"));
            Relief = CreateMap(Key + TEXT("_Normal"));
            Surface = CreateMap(Key + TEXT("_Surface"));
        }
        CreateMap(TEXT("Ripples"));
        BuildSurface(TEXT("M_FirstSeaPBR"), Base, Relief, Surface);
    }
};
IMPLEMENT_MODULE(FFirstSeaEditorModule, OceanAdventureEditor)
