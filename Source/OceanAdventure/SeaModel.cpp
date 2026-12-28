#include "SeaModel.h"
#include "Dom/JsonObject.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace FirstSeaUE
{
FString Path(const FString &Relative)
{
    return FPaths::ProjectContentDir() / TEXT("FirstSea") / Relative;
}
namespace
{
TSharedPtr<FJsonObject> Parse(const FString &Text)
{
    TSharedPtr<FJsonObject> Object;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Object)) return {};
    return Object;
}
template <class T> T *Asset(const FString &Name)
{
    const FString Object = TEXT("/Game/GeneratedSea/V07/") + Name + TEXT(".") + Name;
    return LoadObject<T>(nullptr, *Object);
}
} // namespace
TSharedPtr<FJsonObject> Json(const FString &Relative)
{
    FString Body;
    return FFileHelper::LoadFileToString(Body, *Path(Relative)) ? Parse(Body) : nullptr;
}

UMaterialInterface *FSurfaceLibrary::Find(const FString &Name) const
{
    return Materials.FindRef(Name);
}
void FSurfaceLibrary::ApplyWeather(double Rain, double Snow)
{
    // Approximate the 0.5 coating on native lit materials. Preserve the original
    // roughness map and use the same material-specific rain response as the web view.
    const double Wet = FirstSea::Clamp(1.22 * Rain + .28 * Snow, 0., 1.);
    if (std::abs(Wet - LastRain) < .001) return;
    LastRain = Wet;
    for (const auto &Finish : Finishes)
    {
        auto *Instance = Finish.Instance.Get();
        if (!Instance) continue;
        const float Film = Finish.Coat * .45f;
        const float Coverage = Film + (1.f - Film) * Finish.Rain * float(Wet);
        const float Dry = Finish.Roughness;
        Instance->SetScalarParameterValue(TEXT("Roughness"),
                                          FMath::Lerp(Dry, FMath::Min(Dry, .25f), Coverage));
        const float Shade = 1.f - .33f * Coverage;
        Instance->SetVectorParameterValue(TEXT("Tint"), FLinearColor(Shade, Shade, Shade));
    }
}
bool FSurfaceLibrary::Load(AActor *Owner)
{
    auto *Plain = Asset<UMaterialInterface>(TEXT("M_FirstSeaColor"));
    auto *Mapped = Asset<UMaterialInterface>(TEXT("M_FirstSeaPBR"));
    auto *Foliage = Asset<UMaterialInterface>(TEXT("M_FirstSeaCanopy"));
    auto Data = Json(TEXT("Surfaces.json"));
    if (!Plain || !Mapped || !Foliage || !Data) return false;
    auto Make = [&](const FString &Name, const FString &Pattern, float Roughness, float Metallic,
                    FLinearColor Tint, float Glow) {
        const bool Masked = Pattern == TEXT("Canopy");
        auto *M = UMaterialInstanceDynamic::Create(Masked              ? Foliage
                                                   : Pattern.IsEmpty() ? Plain
                                                                       : Mapped,
                                                   Owner);
        if (!M) return false;
        Materials.Add(Name, M);
        M->SetScalarParameterValue(TEXT("Roughness"), Roughness);
        M->SetScalarParameterValue(TEXT("Metallic"), Metallic);
        M->SetVectorParameterValue(TEXT("Tint"), Tint);
        M->SetScalarParameterValue(TEXT("Glow"), Glow);
        if (Pattern.IsEmpty()) return true;
        const FString Key = TEXT("T_") + Pattern;
        auto *Color = Asset<UTexture2D>(Key + TEXT("_Color"));
        if (!Color) return false;
        M->SetTextureParameterValue(TEXT("Grain"), Color);
        if (Masked) return true;
        auto *Detail =
            Asset<UTexture2D>(Name == TEXT("Ocean") ? FString(TEXT("T_Ripples")) : Key + TEXT("_Normal"));
        auto *Surface = Asset<UTexture2D>(Key + TEXT("_Surface"));
        if (!Detail || !Surface) return false;
        M->SetTextureParameterValue(TEXT("Relief"), Detail);
        M->SetTextureParameterValue(TEXT("Surface"), Surface);
        return true;
    };
    for (const auto &Item : Data->Values)
    {
        const auto &Profile = Item.Value->AsObject();
        if (!Profile || !Make(Item.Key, Profile->GetStringField(TEXT("pattern")),
                              float(Profile->GetNumberField(TEXT("roughness"))),
                              float(Profile->GetNumberField(TEXT("metallic"))), FLinearColor::White,
                              Item.Key == TEXT("Glass") ? .4f : 0.f))
            return false;
        const float Rain = float(Profile->GetNumberField(TEXT("rain")));
        const float Coat = float(Profile->GetNumberField(TEXT("coat")));
        if (Rain > 0 || Coat > 0)
        {
            FFinish Finish;
            Finish.Instance = Cast<UMaterialInstanceDynamic>(Find(Item.Key));
            Finish.Roughness = float(Profile->GetNumberField(TEXT("roughness")));
            Finish.Rain = Rain;
            Finish.Coat = Coat;
            Finishes.Add(Finish);
        }
    }
    if (!Make(TEXT("Ocean"), TEXT("Beach"), .205f, .17f, FLinearColor::White, .046f)) return false;
    Make(TEXT("Ball"), TEXT(""), .52f, .42f, FLinearColor(.017f, .018f, .022f), 0);
    Make(TEXT("Trail"), TEXT(""), .62f, 0, FLinearColor(.2f, .85f, .74f), 1.5f);
    Make(TEXT("Chip"), TEXT(""), .85f, 0, FLinearColor(.52f, .245f, .094f), 0);
    Make(TEXT("Foam"), TEXT(""), .37f, 0, FLinearColor(.69f, .82f, .88f), .34f);
    Make(TEXT("Smoke"), TEXT(""), .94f, 0, FLinearColor(.36f, .34f, .31f), .12f);
    Make(TEXT("Spark"), TEXT(""), .42f, 0, FLinearColor(1.f, .36f, .052f), 5.2f);
    Make(TEXT("Rain"), TEXT(""), .47f, 0, FLinearColor(.26f, .36f, .43f), .4f);
    return true;
}

namespace
{
// Read only the tightly packed streams in the original models and new equipment.
// Bounds are validated before reading, including the lengths of the JSON and
// binary chunks. Do not interpret pointer-aligned glTF bytes as native structs.
struct FStream
{
    const uint8 *Bytes = nullptr;
    int32 Count = 0, Width = 0;
    float Number(int32 Index, int32 Lane) const
    {
        float Value;
        FMemory::Memcpy(&Value, Bytes + (Width * Index + Lane) * 4, 4);
        return Value;
    }
    FVector Direction(int32 Index) const
    {
        return FVector(Number(Index, 0), Number(Index, 2), Number(Index, 1));
    }
};
uint32 ReadWord(const uint8 *Data)
{
    uint32 Value;
    FMemory::Memcpy(&Value, Data, 4);
    return Value;
}
struct FFirstSeaFile
{
    TArray<uint8> File;
    TSharedPtr<FJsonObject> Model;
    const uint8 *Blob = nullptr;
    int32 Size = 0;
    bool Open(const FString &Name)
    {
        if (!FFileHelper::LoadFileToArray(File, *Path(FString(TEXT("Models")) / (Name + TEXT(".glb")))) ||
            File.Num() < 28)
            return false;
        const uint8 *P = File.GetData();
        if (ReadWord(P) != 0x46546C67 || ReadWord(P + 4) != 2 || ReadWord(P + 8) != uint32(File.Num()) ||
            ReadWord(P + 16) != 0x4E4F534A)
            return false;
        const uint32 N = ReadWord(P + 12);
        if (N > uint32(File.Num() - 28) || ReadWord(P + 24 + N) != 0x004E4942 ||
            ReadWord(P + 20 + N) != uint32(File.Num() - 28) - N)
            return false;
        const FUTF8ToTCHAR Text(reinterpret_cast<const ANSICHAR *>(P + 20), int32(N));
        Model = Parse(FString(Text.Length(), Text.Get()));
        Blob = P + 28 + N;
        Size = File.Num() - 28 - int32(N);
        return Model.IsValid();
    }
    TSharedPtr<FJsonObject> At(const TCHAR *Key, int32 Index) const
    {
        const TArray<TSharedPtr<FJsonValue>> *Array = nullptr;
        if (!Model->TryGetArrayField(Key, Array) || !Array->IsValidIndex(Index) ||
            (*Array)[Index]->Type != EJson::Object)
            return {};
        return (*Array)[Index]->AsObject();
    }
    bool Stream(int32 Index, int32 Width, FStream &Out) const
    {
        auto Info = At(TEXT("accessors"), Index);
        if (!Info || Info->HasField(TEXT("byteOffset")) || Info->HasField(TEXT("sparse"))) return false;
        const auto View = At(TEXT("bufferViews"), Info->GetIntegerField(TEXT("bufferView")));
        if (!View || View->HasField(TEXT("byteStride")) || View->GetIntegerField(TEXT("buffer")) != 0)
            return false;
        if (Info->GetIntegerField(TEXT("componentType")) != (Width == 1 ? 5125 : 5126)) return false;
        const FString Expected = Width == 1 ? FString(TEXT("SCALAR")) : FString::Printf(TEXT("VEC%d"), Width);
        if (Info->GetStringField(TEXT("type")) != Expected) return false;
        const int32 Start = View->GetIntegerField(TEXT("byteOffset"));
        const int32 N = Info->GetIntegerField(TEXT("count"));
        const int64 Length = int64(Width) * 4 * N;
        if (Start < 0 || N <= 0 || Length + Start > Size ||
            Length != View->GetIntegerField(TEXT("byteLength")))
            return false;
        Out = {Blob + Start, N, Width};
        return true;
    }
    bool Section(UProceduralMeshComponent *Mesh, int32 Id, const FJsonObject &Item,
                 const FSurfaceLibrary &Library) const
    {
        auto Mat = At(TEXT("materials"), Item.GetIntegerField(TEXT("material")));
        if (!Mat) return false;
        auto *Material = Library.Find(Mat->GetStringField(TEXT("name")));
        if (!Material) return false;
        auto Attr = Item.GetObjectField(TEXT("attributes"));
        if (!Attr) return false;
        FStream Vertices, Normals, Colors, UV, Tangent, Triangles;
        if (!Stream(Attr->GetIntegerField(TEXT("POSITION")), 3, Vertices) ||
            !Stream(Attr->GetIntegerField(TEXT("NORMAL")), 3, Normals) ||
            !Stream(Attr->GetIntegerField(TEXT("COLOR_0")), 3, Colors) ||
            !Stream(Item.GetIntegerField(TEXT("indices")), 1, Triangles) || Triangles.Count % 3)
            return false;
        const int32 N = Vertices.Count;
        if (N != Normals.Count || N != Colors.Count) return false;
        const bool Mapped = Attr->HasField(TEXT("TEXCOORD_0"));
        // The original canopy has masked albedo and UVs, but no normal map or tangent stream.
        const bool HasTangent = Attr->HasField(TEXT("TANGENT"));
        if (Mapped && (!Stream(Attr->GetIntegerField(TEXT("TEXCOORD_0")), 2, UV) || N != UV.Count))
            return false;
        if (HasTangent &&
            (!Mapped || !Stream(Attr->GetIntegerField(TEXT("TANGENT")), 4, Tangent) || N != Tangent.Count))
            return false;

        TArray<FVector> P, Normal;
        TArray<FVector2D> Coords;
        TArray<int32> Index;
        TArray<FColor> Tint;
        TArray<FProcMeshTangent> Frames;
        P.Reserve(N);
        Normal.Reserve(N);
        Tint.Reserve(N);
        Index.Reserve(Triangles.Count);
        if (Mapped)
        {
            Coords.Reserve(N);
            if (HasTangent) Frames.Reserve(N);
        }
        for (int32 I = 0; I < N; I++)
        {
            P.Add(Vertices.Direction(I) * 100.);
            Normal.Add(Normals.Direction(I));
            FLinearColor RGB(Colors.Number(I, 0), Colors.Number(I, 1), Colors.Number(I, 2));
            Tint.Add(RGB.ToFColor(false));
            if (Mapped)
            {
                Coords.Emplace(UV.Number(I, 0), UV.Number(I, 1));
                if (HasTangent) Frames.Emplace(Tangent.Direction(I), Tangent.Number(I, 3) > 0.f);
            }
        }
        for (int32 I = 0; I < Triangles.Count; I++)
        {
            const uint32 Value = ReadWord(Triangles.Bytes + 4 * I);
            if (Value >= uint32(N)) return false;
            Index.Add(int32(Value));
        }
        Mesh->CreateMeshSection(Id, P, Index, Normal, Coords, Tint, Frames, false);
        Mesh->SetMaterial(Id, Material);
        return true;
    }
};
} // namespace
bool FSeaModel::Load(AActor *Owner, USceneComponent *Parent, const FString &Name,
                     const FSurfaceLibrary &Library)
{
    Root = Component<USceneComponent>(Owner, Parent);
    FFirstSeaFile File;
    if (!File.Open(Name)) return false;
    const auto &Parts = File.Model->GetArrayField(TEXT("nodes"));
    for (const auto &Entry : Parts)
    {
        const auto &Part = Entry->AsObject();
        if (!Part) return false;
        const FString Key = Part->GetStringField(TEXT("name"));
        auto Source = File.At(TEXT("meshes"), Part->GetIntegerField(TEXT("mesh")));
        if (!Source || Nodes.Contains(Key)) return false;
        auto *Mesh = Component<UProceduralMeshComponent>(Owner, Root);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        const auto &Sections = Source->GetArrayField(TEXT("primitives"));
        for (int32 I = 0; I < Sections.Num(); I++)
        {
            auto Section = Sections[I]->AsObject();
            if (!Section || !File.Section(Mesh, I, *Section, Library)) return false;
        }
        Mesh->SetVisibility(!Part->HasField(TEXT("scale")));
        Nodes.Add(Key, Mesh);
    }
    return Nodes.Num() > 0;
}
void FSeaModel::Place(const FirstSea::Pose &Pose)
{
    Root->SetRelativeTransform(Transform(Pose));
}
void FSeaModel::Move(const char *Part, const FirstSea::Pose &Pose)
{
    auto *Node = Nodes.FindRef(UTF8_TO_TCHAR(Part));
    if (!Node) return;
    const bool Visible = Pose.scale.x > 0;
    Node->SetVisibility(Visible);
    if (Visible) Node->SetRelativeTransform(Transform(Pose));
}
void FSeaModel::Damage(int32 Broken)
{
    if (Broken == Holes) return;
    Holes = Broken;
    for (int32 I = 0; I < FirstSea::ZoneCount; I++)
    {
        const bool Hit = (Broken & (1 << I)) != 0;
        if (auto *Skin = Nodes.FindRef(FString::Printf(TEXT("Skin%d"), I))) Skin->SetVisibility(!Hit);
        if (auto *Wreck = Nodes.FindRef(FString::Printf(TEXT("Wreck%d"), I))) Wreck->SetVisibility(Hit);
    }
}
} // namespace FirstSeaUE
