#pragma once
#include "TextScene_p.hpp"
#include "ControlPanel.hpp"
#include "IncludeHelper.hpp"
#include "Noise.hpp"
#include "OrientationLayout.hpp"
#include "StyleSettings.hpp"
#include "TextLayout.hpp"
#include "WidgetText.hpp"
#include <string_view>

namespace DemoApp
{
    /// @brief The text test
    class TextScene final : public TextScene_p
    {
    public:
        explicit TextScene(RetroFuturaGUI::Window* parentWindow) : TextScene_p(parentWindow) {}

    privateSlots:
        /// @brief Builds the controls and gives the preview's texts their starting style
        void SetUp() override;

        /// @brief Lays the scene out side by side or stacked, as the scene is wider or taller
        void FollowOrientation() override;

    private:
        /// @brief The texts the sample choice puts into the note, in the choice's order
        enum class TextSample : u32
        {
            Effects, // the effects' names, as the note starts
            Emoji, // faces, skin tones and sequences joined into one glyph
            Kanji, // kanji with kana and Japanese punctuation
            Thai, // vowels and tone marks stacked over and under the letters
            Mixed, // several scripts and emoji on a line, and kerning
            RightToLeft, // Hebrew and Arabic, and English mixed into them
            Vertical // Japanese in columns from right to left, with vertical punctuation
        };

        /// @brief Returns a sample's text (in UTF-8)
        static std::string_view getSampleText(const TextSample sample);

        /// @brief Calls fn with the text of each preview widget. The note, the Label and the Button
        template<class Fn> void forEachPreviewText(Fn&& fn);

    //controls
        void addSampleAndFontPage(ControlPage& page);
        void addOutlinePage(ControlPage& page);
        void addEffectsPage(ControlPage& page);
        void addGlowPage(ControlPage& page);
        void addFogAndGlassPage(ControlPage& page);
        void addTexturePage(ControlPage& page);

    //Apply
        void showSample(const TextSample sample);
        void applyFont();
        void applyFill();
        void applyOutline();
        void applyEffects();
        void applyRaster();
        void applyFog();
        void applyGlass();
        void applyTexture();
        void applyAll();

        /// @brief Sets the fill's opacity, through its slider so that shows it too
        void setFillOpacity(const f32 opacity);

        OrientationLayout _layout { 0.6f, 0.42f, 0.02f };
        ControlPanel _controlPanel {};

    //Sample and font
        TextSample _sample { TextSample::Effects };
        uSize _fontFamily { 0 };
        bool _isFontFamilySet { false }; //the Aesthetic's font until one is picked
        f32
            _fontSize { 40.0f },
            _letterSpacing { 0.0f },
            _padding { 8.0f },
            _glyphTint { 0.0f };
        RetroFuturaGUI::FontSizeUnit _fontUnit { RetroFuturaGUI::FontSizeUnit::Points };
        PlatformBridge::Fonts::Slant _slant { PlatformBridge::Fonts::Slant::Roman };
        PlatformBridge::Fonts::Weight _weight { PlatformBridge::Fonts::Weight::Normal };
        RetroFuturaGUI::TextAlignment _alignment { RetroFuturaGUI::TextAlignment::Left };
        RetroFuturaGUI::TextFlow _flow { RetroFuturaGUI::TextFlow::Horizontal };
        bool _isWordWrapped { false };
        RetroFuturaGUI::ComboBox
            * _alignmentChoice { nullptr },
            * _flowChoice { nullptr };

    //Colors
        FillSettings _fill {};
        f32 _fillOpacity { 1.0f };
        RetroFuturaGUI::Slider* _fillOpacitySlider { nullptr };
        bool _isPreviewEnabled { true };

    //Outline
        FillSettings _outlineFill { FillSettings::Uniform(glm::vec4(0.05f, 0.05f, 0.2f, 1.0f)) };
        f32 _outlineWidth { 0.0f };
        uSize _outlineImage { 0 };
        RetroFuturaGUI::ImageFit _outlineImageFit { RetroFuturaGUI::ImageFit::Stretch };

    //Effects
        EffectSettings
            _dropShadow {},
            _glow { ._Color = glm::vec4(0.16f, 0.55f, 1.0f, 0.6f), ._Width = 10.0f },
            _innerGlow { ._Color = glm::vec4(1.0f, 1.0f, 1.0f, 0.5f), ._Width = 2.0f, ._Distance = 1.0f };

    //Raster and fog
        RasterSettings _raster {};
        FogSettings _fog {};

    //Glass
        bool _isGlass { false };
        RetroFuturaGUI::GlassNoise _glassNoise {};

    //Image and mask in the glyphs
        uSize
            _image { 0 },
            _mask { 0 };
        f32 _imagePadding { 0.0f };
        RetroFuturaGUI::ImageFit
            _imageFit { RetroFuturaGUI::ImageFit::Fill },
            _maskFit { RetroFuturaGUI::ImageFit::Stretch };
        RetroFuturaGUI::MaskMode _maskMode { RetroFuturaGUI::MaskMode::Shade };
        RetroFuturaGUI::MaskSpan _maskSpan { RetroFuturaGUI::MaskSpan::EachLine };
        RetroFuturaGUI::ComboBox
            * _imageChoice { nullptr },
            * _maskChoice { nullptr };
    };
}