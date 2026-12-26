#include "SeaHud.h"

#include "SeaGameMode.h"
#include "UI/Hud.h"

#include "Containers/StringView.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Fonts/SlateFontInfo.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElementTypes.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Styling/ISlateStyle.h"
#include "Styling/SlateBrush.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SLeafWidget.h"

namespace SeaPresentation
{
    constexpr float DesignWidth = 1600.f;
    constexpr float DesignHeight = 900.f;

    static FLinearColor Ink(tide::Color Rgb, float Alpha)
    {
        FLinearColor Result = FLinearColor::FromSRGBColor(FColor(
            static_cast<uint8>(Rgb >> 16), static_cast<uint8>(Rgb >> 8), static_cast<uint8>(Rgb)));
        Result.A = FMath::Clamp(Alpha, 0.f, 1.f);
        return Result;
    }

    // Prefer the player's installed CJK faces without redistributing them.
    // Select once when the viewport opens. Slate owns the font cache.
    static FSlateFontInfo ChineseFont(bool bSerif)
    {
        TArray<FString> Candidates;
#if PLATFORM_WINDOWS
        const FString SystemFonts = FPaths::Combine(
            FPlatformMisc::GetEnvironmentVariable(TEXT("WINDIR")), TEXT("Fonts"));
        if (bSerif)
        {
            Candidates.Add(FPaths::Combine(SystemFonts, TEXT("simsun.ttc")));
            Candidates.Add(FPaths::Combine(SystemFonts, TEXT("simkai.ttf")));
        }
        Candidates.Add(FPaths::Combine(SystemFonts, TEXT("msyh.ttc")));
        Candidates.Add(FPaths::Combine(SystemFonts, TEXT("NotoSansSC-VF.ttf")));
        Candidates.Add(FPaths::Combine(SystemFonts, TEXT("simhei.ttf")));
#elif PLATFORM_MAC
        Candidates.Add(TEXT("/System/Library/Fonts/PingFang.ttc"));
#elif PLATFORM_LINUX
        Candidates.Add(TEXT("/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc"));
#endif
        Candidates.Add(FPaths::Combine(FPaths::EngineContentDir(), TEXT("Slate/Fonts/DroidSansFallback.ttf")));

        for (const FString& Path : Candidates)
        {
            if (IFileManager::Get().FileExists(*Path))
            {
                const FName Face(TEXT("Regular"));
                const TSharedPtr<const FCompositeFont> Font = MakeShared<FCompositeFont>(
                    Face, Path, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
                return FSlateFontInfo(Font, 16.f, Face, FFontOutlineSettings());
            }
        }
        return FCoreStyle::GetDefaultFontStyle(FName(TEXT("Regular")), 16.f, FFontOutlineSettings());
    }

    class FSeaCanvas final : public tide::Canvas
    {
    public:
        FSeaCanvas(const FGeometry& InGeometry, FSlateWindowElementList& InElements, int32 InLayer,
                   const TArray<FSlateBrush>& InPlates, const FSlateFontInfo& InBody, const FSlateFontInfo& InTitle)
            : Geometry(InGeometry), Elements(InElements), Layer(InLayer),
              Plates(InPlates), BodyFont(InBody), TitleFont(InTitle),
              White(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"))),
              Measure(FSlateApplication::Get().GetRenderer()->GetFontMeasureService())
        {
            // The allocated geometry is already in DPI-adjusted Slate units.
            const auto Extent = Geometry.GetLocalSize();
            Page = tide::HudViewport(float(Extent.X),float(Extent.Y));
        }

        int32 LastLayer() const { return Layer; }
        tide::HudViewport viewport() const override { return Page; }

        void rect(float X, float Y, float W, float H, tide::Color Color, float Alpha) override
        {
            if (W <= 0 || H <= 0 || Alpha <= 0) return;
            Page.bleed(X,Y,W,H);
            const FPaintGeometry Box = Geometry.ToPaintGeometry(
                FVector2f(W * Page.scale,H * Page.scale), FSlateLayoutTransform(FVector2f(Page.x(X),Page.y(Y))));
            FSlateDrawElement::MakeBox(Elements, Next(EBatch::Rect), Box, White,
                ESlateDrawEffect::None, Ink(Color, Alpha));
        }

        void line(float X, float Y, float X2, float Y2, tide::Color Color, float Width, float Alpha) override
        {
            if (Alpha <= 0 || Width <= 0) return;
            TArray<FVector2f> Points;
            Points.Reserve(2);
            Points.Emplace(Page.x(X),Page.y(Y));
            Points.Emplace(Page.x(X2),Page.y(Y2));
            FSlateDrawElement::MakeLines(Elements, Next(EBatch::Line), Geometry.ToPaintGeometry(),
                MoveTemp(Points), ESlateDrawEffect::None, Ink(Color, Alpha), true,
                Width * Page.scale);
        }

        void text(float X, float Y, const std::wstring& Value, float Size, tide::Color Color,
                  int Align, bool bSerif, float Alpha) override
        {
            if (Value.empty() || Alpha <= 0) return;
            const FString Label(Value.c_str());
            FSlateFontInfo Font = bSerif ? TitleFont : BodyFont;
            // Shared HUD sizes are pixels at 96 DPI. Slate uses typographic points.
            Font.Size = Size * (72.f / 96.f);
            const auto Bounds = Measure->Measure(FStringView(Label), Font, 1.f);
            const FVector2f Extent(static_cast<float>(Bounds.X), static_cast<float>(Bounds.Y));
            const float Scale = Page.scale;
            const float Pivot = (static_cast<float>(Align) + 1.f) * .5f;
            const FVector2f Origin(Page.x(X) - Extent.X * Pivot * Scale, Page.y(Y) - Extent.Y * .5f * Scale);
            const FPaintGeometry Box = Geometry.ToPaintGeometry(Extent, FSlateLayoutTransform(Scale, Origin));
            FSlateDrawElement::MakeText(Elements, Next(EBatch::Text), Box, Label, Font,
                ESlateDrawEffect::None, Ink(Color, Alpha));
        }

        void picture(tide::Plate Id,float X,float Y,float W,float H) override
        {
            const int32 Index=static_cast<int32>(Id);
            if (!Plates.IsValidIndex(Index) || !Plates[Index].GetResourceObject())
            {
                rect(X,Y,W,H,0x0A2029,1.f);
                return;
            }
            const auto& Brush=Plates[Index];
            const auto Dims=Brush.GetImageSize();
            Page.bleed(X,Y,W,H);
            auto Area=tide::fitPlate(Id,Page.x(X),Page.y(Y),W*Page.scale,H*Page.scale,float(Dims.X),float(Dims.Y));
            const auto Box=Geometry.ToPaintGeometry(
                FVector2f(Area.w,Area.h),FSlateLayoutTransform(FVector2f(Area.x,Area.y)));
            FSlateDrawElement::MakeBox(Elements,Next(EBatch::Artwork),Box,
                &Brush,ESlateDrawEffect::None,FLinearColor::White);
        }

    private:
        // Keep adjacent gradient strips on one layer while preserving the
        // original draw order between textures, labels and geometric elements.
        enum class EBatch { Empty, Rect, Line, Text, Artwork };

        uint32 Next(EBatch Batch)
        {
            if (Batch != CurrentBatch)
            {
                CurrentBatch = Batch;
                ++Layer;
            }
            return static_cast<uint32>(Layer);
        }

        const FGeometry& Geometry;
        FSlateWindowElementList& Elements;
        int32 Layer;
        const TArray<FSlateBrush>& Plates;
        const FSlateFontInfo& BodyFont;
        const FSlateFontInfo& TitleFont;
        const FSlateBrush* White;
        TSharedRef<FSlateFontMeasure> Measure;
        EBatch CurrentBatch = EBatch::Empty;
        tide::HudViewport Page;
    };

    class SSeaOverlay final : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(SSeaOverlay) {}
            SLATE_ARGUMENT(UWorld*, SceneWorld)
            SLATE_ARGUMENT(TArray<UTexture2D*>, Plates)
        SLATE_END_ARGS()

        void Construct(const FArguments& InArgs)
        {
            SceneWorld = InArgs._SceneWorld;
            BodyFont = ChineseFont(false);
            TitleFont = ChineseFont(true);
            for (UTexture2D* Texture : InArgs._Plates)
            {
                FSlateBrush& Brush=Plates.AddDefaulted_GetRef();
                Brush.DrawAs=ESlateBrushDrawType::Image;
                if (!Texture) continue;
                Brush.SetImageSize(FVector2f(float(Texture->GetSizeX()),float(Texture->GetSizeY())));
                Brush.SetResourceObject(Texture);
            }
            SetVisibility(EVisibility::HitTestInvisible);
            ForceVolatile(true);
        }

        virtual FVector2D ComputeDesiredSize(float) const override
        {
            return FVector2D(DesignWidth, DesignHeight);
        }

        virtual int32 OnPaint(const FPaintArgs&, const FGeometry& AllottedGeometry, const FSlateRect&,
                              FSlateWindowElementList& OutDrawElements, int32 LayerId,
                              const FWidgetStyle&, bool) const override
        {
            UWorld* CurrentWorld = SceneWorld.Get();
            const auto Extent = AllottedGeometry.GetLocalSize();
            if (!CurrentWorld || Extent.X <= 0 || Extent.Y <= 0) return LayerId;
            const ASeaGameMode* GameMode = CurrentWorld->GetAuthGameMode<ASeaGameMode>();
            if (!GameMode) return LayerId;

            FSeaCanvas Painter(AllottedGeometry, OutDrawElements, LayerId, Plates, BodyFont, TitleFont);
            tide::drawHud(Painter, GameMode->Simulation);
            return Painter.LastLayer();
        }

    private:
        TWeakObjectPtr<UWorld> SceneWorld;
        TArray<FSlateBrush> Plates;
        FSlateFontInfo BodyFont;
        FSlateFontInfo TitleFont;
    };
}

void ASeaHud::BeginPlay()
{
    Super::BeginPlay();

    UGameViewportClient* GameViewport = GetWorld()->GetGameViewport();
    if (!GameViewport || !FSlateApplication::IsInitialized()) return;

    TArray<UTexture2D*> Pages;
    for (const wchar_t* Name : tide::folio)
    {
        const FString ArtPath=FPaths::Combine(FPaths::ProjectContentDir(),TEXT("Illustrations"),Name);
        UTexture2D* Texture=FImageUtils::ImportFileAsTexture2D(ArtPath);
        if (!Texture)
        {
            UE_LOG(LogTemp, Warning, TEXT("Could not load illustration at %s"), *ArtPath);
        }
        Illustrations.Add(Texture);
        Pages.Add(Texture);
    }

    AttachedViewport = GameViewport;
    SeaOverlay = SNew(SeaPresentation::SSeaOverlay)
        .SceneWorld(GetWorld())
        .Plates(Pages);
    GameViewport->AddViewportWidgetContent(SeaOverlay.ToSharedRef(), 10);
}

void ASeaHud::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (SeaOverlay.IsValid() && AttachedViewport.IsValid())
    {
        AttachedViewport->RemoveViewportWidgetContent(SeaOverlay.ToSharedRef());
    }
    SeaOverlay.Reset();
    AttachedViewport.Reset();
    Illustrations.Reset();
    Super::EndPlay(EndPlayReason);
}
