#pragma once
#include "ShapeScene_p.hpp"
#include "Background.hpp"
#include "Border.hpp"
#include "ControlPanel.hpp"
#include "FillStyle.hpp"
#include "IRectangle.hpp"
#include "IncludeHelper.hpp"
#include "Noise.hpp"
#include "OrientationLayout.hpp"
#include "StyleSettings.hpp"

namespace DemoApp
{
    /// @brief The widget shape test
    class ShapeScene final : public ShapeScene_p
    {
    public:
        explicit ShapeScene(RetroFuturaGUI::Window* parentWindow) : ShapeScene_p(parentWindow) {}

    privateSlots:
        /// @brief Builds the controls and gives the preview widgets their starting shape
        void SetUp() override;

        /// @brief Lays the scene out side by side or stacked, as the scene is wider or taller
        void FollowOrientation() override;

    private:
        /// @brief Calls fn(widget, background, border) for each preview widget the settings go to
        template<class Fn> void forEachTarget(Fn&& fn);

        //Each page's controls
        void addCornersPage(ControlPage& page);
        void addImagesPage(ControlPage& page);
        void addCrtAndFogPage(ControlPage& page);
        void addGlowPage(ControlPage& page);
        void addDirectionPage(ControlPage& page);

        //Apply what the controls set to the preview widgets
        void applyShape();
        void applyFills();
        void applyRasters();
        void applyImages();
        void applyCrtAndFog();
        void applyEffects();
        void applyDirection();
        void applyAll();

#if defined(TARGET_PLATFORM_GAMECUBE)
        OrientationLayout _layout { 0.44f, 0.42f, 0.04f };
#else
        OrientationLayout _layout { 0.6f, 0.42f, 0.02f };
#endif
        ControlPanel _controlPanel {};
        bool _isButtonOnly { false };

    //Corners and border
        RetroFuturaGUI::Vector4 _cornerRadii { 4.0f };
        bool
            _areRadiiLinked { true },
            _isLinkingRadii { false };
        u32 _cutCorners { 0 };
        f32
            _skew { 0.0f },
            _borderWidth { 0.0f },
            _borderGap { 0.0f };
        std::array<RetroFuturaGUI::Slider*, 4> _radiusSliders {};

    //Colors and raster
        FillSettings
            _backgroundFill {},
            _borderFill { FillSettings::Uniform(RetroFuturaGUI::Vector4(0.36f, 0.68f, 0.89f, 1.0f)) };
        RasterSettings
            _backgroundRaster {},
            _borderRaster {};

    //Images, glass, pixelation
        uSize
            _backgroundImage { 0 },
            _borderImage { 0 };
        RetroFuturaGUI::ImageFit
            _backgroundImageFit { RetroFuturaGUI::ImageFit::Fill },
            _borderImageFit { RetroFuturaGUI::ImageFit::Fill };
        f32
            _backgroundImagePadding { 0.0f },
            _pixelateBlockSize { 0.0f };
        bool _isGlass { false };
        RetroFuturaGUI::GlassNoise _glassNoise {};

    //CRT lines and fog, on the background
        RetroFuturaGUI::CrtEffect _crtEffect { ._ChannelDisplacement = 0.0f, ._ScanlineWidth = 0.0f, ._ScanlineAlpha = 0.3f };
        FogSettings _fog {};

    //Effects, on the background
        EffectSettings
            _dropShadow {},
            _glow { ._Color = RetroFuturaGUI::Vector4(0.36f, 0.68f, 0.89f, 0.7f), ._Width = 10.0f },
            _innerGlow { ._Color = RetroFuturaGUI::Vector4(1.0f, 1.0f, 1.0f, 0.4f), ._Width = 3.0f, ._Distance = 1.0f };
        bool _isGlowOverBorder { false };

    //Direction of the slider and the progress bar
        bool
            _isVertical { false },
            _isInverted { false };
    };
}