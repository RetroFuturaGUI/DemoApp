#include "TextScene.hpp"
#include "ResourceManager.hpp"
#include "Texture.hpp"
#include <array>
#include <span>
#include <string_view>

namespace
{
    constexpr std::array<std::string_view, 8> PageNames { "Sample & font", "Colors & fill", "Outline", "Drop shadow", "Glow & inner glow", "Raster", "Fog & glass", "Image & mask" };
    constexpr u32 RowsPerPage { 15 };

    constexpr std::array<std::string_view, 7> SampleNames { "Effects", "Emoji", "Kanji", "Thai", "Mixed scripts", "Right to left", "Vertical" };

    //The first is the Aesthetic's own font, kept until another is picked. Each platform has fonts of its own to try
#if defined(TARGET_PLATFORM_WINDOWS)
    constexpr std::array<std::string_view, 6> FontFamilies { "Default", "Segoe UI", "Arial", "Times New Roman", "Consolas", "Comic Sans MS" };
#elif defined(TARGET_PLATFORM_ANDROID)
    constexpr std::array<std::string_view, 6> FontFamilies { "Default", "Roboto", "Noto Serif", "Droid Sans Mono", "Dancing Script", "Carrois Gothic SC" };
#else
    constexpr std::array<std::string_view, 6> FontFamilies { "Default", "Noto Sans", "Arial", "Noto Serif", "DejaVu Sans Mono", "Liberation Serif" };
#endif

    constexpr std::array<std::string_view, 2> FontUnitNames { "Pixels", "Points" };
    constexpr std::array<std::string_view, 3> SlantNames { "Roman", "Italic", "Oblique" };
    constexpr std::array<std::string_view, 9> WeightNames { "Thin", "Extra light", "Light", "Normal", "Medium", "Semi bold", "Bold", "Extra bold", "Black" };
    constexpr std::array<std::string_view, 3> AlignmentNames { "Left", "Right", "Center" };
    constexpr std::array<std::string_view, 3> FlowNames { "Horizontal", "Vertical, left to right", "Vertical, right to left" };
    constexpr std::array<std::string_view, 2> MaskModeNames { "Alpha", "Shade" };
    constexpr std::array<std::string_view, 2> MaskSpanNames { "Whole text", "Each line" };

    constexpr auto ImageLabels { DemoApp::TextureLabels(DemoApp::ImageChoices) };
    constexpr auto MaskLabels { DemoApp::TextureLabels(DemoApp::MaskChoices) };

    PlatformBridge::Fonts::Weight weightAt(const uSize index)
    {
        return static_cast<PlatformBridge::Fonts::Weight>(100 * static_cast<i32>(std::min<uSize>(index, WeightNames.size() - 1) + 1));
    }

    uSize weightIndex(const PlatformBridge::Fonts::Weight weight)
    {
        return static_cast<uSize>(static_cast<i32>(weight) / 100 - 1);
    }

    /// @brief An enum's value at a combo box's index, held inside the choices
    template<class Enum, uSize N> Enum choiceAt(const uSize index, const std::array<std::string_view, N>&)
    {
        return static_cast<Enum>(std::min(index, N - 1));
    }

    //The texts' starting colors. blue, pink and yellow, the same in every state
    DemoApp::FillSettings startingFill()
    {
        DemoApp::FillSettings fill {};

        for(std::array<glm::vec4, 3>& stops : fill._Colors)
            stops = { glm::vec4(0.25f, 0.6f, 1.0f, 1.0f), glm::vec4(1.0f, 0.3f, 0.65f, 1.0f), glm::vec4(1.0f, 0.85f, 0.2f, 1.0f) };

        fill._StopCount = 3;
        fill._AnimationSpeed = 0.18f;
        fill._RotationSpeed = 12.0f;
        return fill;
    }
}

void DemoApp::TextScene::SetUp()
{
    _fill = startingFill();
    _controlPanel.Build(_controls.Get(), PageNames, RowsPerPage);

    addSampleAndFontPage(_controlPanel.GetPage(0));
    AddFillControls(_controlPanel.GetPage(1), _fill, [this]() { applyFill(); });
    addOutlinePage(_controlPanel.GetPage(2));
    addEffectsPage(_controlPanel.GetPage(3));
    addGlowPage(_controlPanel.GetPage(4));
    AddRasterControls(_controlPanel.GetPage(5), _raster, [this]() { applyRaster(); });
    addFogAndGlassPage(_controlPanel.GetPage(6));
    addTexturePage(_controlPanel.GetPage(7));
    applyAll();
    FollowOrientation();
}

void DemoApp::TextScene::FollowOrientation()
{
    if(!_scene)
        return;

    _layout.Update(_rootLasagna.Get(), glm::vec2(_scene->GetSize()));
}

template<class Fn> void DemoApp::TextScene::forEachPreviewText(Fn&& fn)
{
    if(_noteTextBox)
        fn(_noteTextBox->GetText());

    if(_sampleLabel)
        fn(_sampleLabel->GetText());

    if(_sampleButton)
        fn(_sampleButton->GetText());
}

void DemoApp::TextScene::addSampleAndFontPage(ControlPage& page)
{
    page.AddComboBox("Sample", SampleNames, static_cast<uSize>(_sample), [this](const uSize index) { showSample(choiceAt<TextSample>(index, SampleNames)); });
    page.AddComboBox("Font", FontFamilies, 0, [this](const uSize index)
    {
        _fontFamily = std::min(index, FontFamilies.size() - 1);
        _isFontFamilySet = true;
        applyFont();
    });
    page.AddSlider("Size", 8.0f, 96.0f, _fontSize, 0, [this](const f32 value) { _fontSize = value; applyFont(); });
    page.AddComboBox("Size unit", FontUnitNames, static_cast<uSize>(_fontUnit), [this](const uSize index) { _fontUnit = choiceAt<RetroFuturaGUI::FontSizeUnit>(index, FontUnitNames); applyFont(); });
    page.AddComboBox("Weight", WeightNames, weightIndex(_weight), [this](const uSize index) { _weight = weightAt(index); applyFont(); });
    page.AddComboBox("Slant", SlantNames, static_cast<uSize>(_slant), [this](const uSize index) { _slant = choiceAt<PlatformBridge::Fonts::Slant>(index, SlantNames); applyFont(); });
    _alignmentChoice = page.AddComboBox("Alignment", AlignmentNames, static_cast<uSize>(_alignment), [this](const uSize index) { _alignment = choiceAt<RetroFuturaGUI::TextAlignment>(index, AlignmentNames); applyFont(); });
    _flowChoice = page.AddComboBox("Flow", FlowNames, static_cast<uSize>(_flow), [this](const uSize index)
    {
        _flow = choiceAt<RetroFuturaGUI::TextFlow>(index, FlowNames);

        //Columns start at the side they read from, as the vertical sample's do; the alignment can be changed after
        if(RetroFuturaGUI::TextFlow::Horizontal != _flow)
        {
            _alignment = RetroFuturaGUI::TextFlow::VerticalRightToLeft == _flow ? RetroFuturaGUI::TextAlignment::Right : RetroFuturaGUI::TextAlignment::Left;

            if(_alignmentChoice)
                _alignmentChoice->SetIndex(static_cast<uSize>(_alignment), false);
        }

        applyFont();
    });
    page.AddCheckBox("Word wrap", _isWordWrapped, [this](const bool isOn) { _isWordWrapped = isOn; applyFont(); });
    page.AddSlider("Spacing", -4.0f, 24.0f, _letterSpacing, 1, [this](const f32 value) { _letterSpacing = value; applyFont(); });
    page.AddSlider("Padding", 0.0f, 48.0f, _padding, 0, [this](const f32 value) { _padding = value; applyFont(); });
    page.AddSlider("Emoji tint", 0.0f, 1.0f, _glyphTint, 2, [this](const f32 value) { _glyphTint = value; applyFont(); });
    page.AddCheckBox("Enabled", _isPreviewEnabled, [this](const bool isOn)
    {
        _isPreviewEnabled = isOn;

        if(_noteTextBox)
            _noteTextBox->SetEnabled(isOn, false);

        if(_sampleButton)
            _sampleButton->SetEnabled(isOn, false);
    });
}

void DemoApp::TextScene::addOutlinePage(ControlPage& page)
{
    page.AddSlider("Outline width", 0.0f, 12.0f, _outlineWidth, 1, [this](const f32 value) { _outlineWidth = value; applyOutline(); });
    page.AddComboBox("Outline image", ImageLabels, _outlineImage, [this](const uSize index) { _outlineImage = std::min(index, ImageChoices.size() - 1); applyOutline(); });
    page.AddComboBox("Image fit", ImageFitNames, static_cast<uSize>(_outlineImageFit), [this](const uSize index) { _outlineImageFit = choiceAt<RetroFuturaGUI::ImageFit>(index, ImageFitNames); applyOutline(); });
    AddFillControls(page, _outlineFill, [this]() { applyOutline(); });
}

void DemoApp::TextScene::addEffectsPage(ControlPage& page)
{
    AddEffectControls(page, "Shadow", EffectKind::DropShadow, _dropShadow, [this]() { applyEffects(); });
}

void DemoApp::TextScene::addGlowPage(ControlPage& page)
{
    AddEffectControls(page, "Glow", EffectKind::Glow, _glow, [this]() { applyEffects(); });
    AddEffectControls(page, "Inner", EffectKind::InnerGlow, _innerGlow, [this]() { applyEffects(); });
}

void DemoApp::TextScene::addFogAndGlassPage(ControlPage& page)
{
    AddFogControls(page, _fog, [this]() { applyFog(); });
    page.SkipRow();

    //The glass shows the window's backdrop through the glyphs, so the fill turns see-through with it
    page.AddCheckBox("Glass", _isGlass, [this](const bool isOn)
    {
        _isGlass = isOn;
        setFillOpacity(isOn ? 0.35f : 1.0f);
        applyGlass();
    });
    page.AddSlider("Glass cells", 8.0f, 512.0f, _glassNoise._CellSize, 0, [this](const f32 value) { _glassNoise._CellSize = value; applyGlass(); });
    page.AddSlider("Glass distortion", 0.0f, 48.0f, _glassNoise._Distortion, 1, [this](const f32 value) { _glassNoise._Distortion = value; applyGlass(); });
    page.AddSlider("Glass seed", 0.0f, 16.0f, 0.0f, 0, [this](const f32 value) { _glassNoise._Seed = static_cast<u32>(value); applyGlass(); });
}

void DemoApp::TextScene::addTexturePage(ControlPage& page)
{
    _fillOpacitySlider = page.AddSlider("Fill opacity", 0.0f, 1.0f, _fillOpacity, 2, [this](const f32 value) { _fillOpacity = value; applyFill(); });

    //An image shows alone at first, the fill cleared over it. The opacity brings the fill back as a tint
    _imageChoice = page.AddComboBox("Image", ImageLabels, _image, [this](const uSize index)
    {
        const uSize image { std::min(index, ImageChoices.size() - 1) };

        if(0 == _image && 0 != image)
            setFillOpacity(0.0f);
        else if(0 == image)
            setFillOpacity(_isGlass ? 0.35f : 1.0f);

        _image = image;
        applyTexture();
    });
    page.AddComboBox("Image fit", ImageFitNames, static_cast<uSize>(_imageFit), [this](const uSize index) { _imageFit = choiceAt<RetroFuturaGUI::ImageFit>(index, ImageFitNames); applyTexture(); });
    page.AddSlider("Image padding", 0.0f, 32.0f, _imagePadding, 0, [this](const f32 value) { _imagePadding = value; applyTexture(); });
    page.SkipRow();
    _maskChoice = page.AddComboBox("Mask", MaskLabels, _mask, [this](const uSize index) { _mask = std::min(index, MaskChoices.size() - 1); applyTexture(); });
    page.AddComboBox("Mask mode", MaskModeNames, static_cast<uSize>(_maskMode), [this](const uSize index) { _maskMode = choiceAt<RetroFuturaGUI::MaskMode>(index, MaskModeNames); applyTexture(); });
    page.AddComboBox("Mask fit", ImageFitNames, static_cast<uSize>(_maskFit), [this](const uSize index) { _maskFit = choiceAt<RetroFuturaGUI::ImageFit>(index, ImageFitNames); applyTexture(); });
    page.AddComboBox("Mask span", MaskSpanNames, static_cast<uSize>(_maskSpan), [this](const uSize index) { _maskSpan = choiceAt<RetroFuturaGUI::MaskSpan>(index, MaskSpanNames); applyTexture(); });
    page.SkipRow();

    //What the Note scene's Metal button does... the metal image under the chrome mask. With the fit, mask mode and span as they
    //start (Fill, Shade, Each line), the metal keeps its proportions and each line is shaded into chrome
    page.AddButton("Chrome preset", [this]()
    {
        if(_imageChoice)
            _imageChoice->SetIndex(1, true);

        if(_maskChoice)
            _maskChoice->SetIndex(1, true);
    });
}

void DemoApp::TextScene::showSample(const TextSample sample)
{
    //Columns run right to left, so they start at the box's right edge, and Hebrew and Arabic are set against it too. Every other sample reads from the left
    const bool
        isVertical { TextSample::Vertical == sample },
        isRightAligned { isVertical || TextSample::RightToLeft == sample };
    _sample = sample;
    _flow = isVertical ? RetroFuturaGUI::TextFlow::VerticalRightToLeft : RetroFuturaGUI::TextFlow::Horizontal;
    _alignment = isRightAligned ? RetroFuturaGUI::TextAlignment::Right : RetroFuturaGUI::TextAlignment::Left;

    if(_flowChoice)
        _flowChoice->SetIndex(static_cast<uSize>(_flow), false);

    if(_alignmentChoice)
        _alignmentChoice->SetIndex(static_cast<uSize>(_alignment), false);

    if(_noteTextBox)
        _noteTextBox->GetText().SetString(getSampleText(sample), false);

    applyFont();
}

void DemoApp::TextScene::applyFont()
{
    forEachPreviewText([this](RetroFuturaGUI::WidgetText& text)
    {
        if(_isFontFamilySet && 0 != _fontFamily)
            text.SetFontFamily(FontFamilies[_fontFamily], _fontSize, _fontUnit, _slant, _weight);
        else if(_isFontFamilySet)
            text.ResetSetting(RetroFuturaGUI::StyleSetting::FontFamily); //back to the Aesthetic's

        text.SetFontSize(_fontSize, _fontUnit);
        text.SetFontSlant(_slant);
        text.SetFontWeight(_weight);
        text.SetLetterSpacing(_letterSpacing);
        text.SetPadding(_padding);
        text.SetColorGlyphTint(_glyphTint);
    });

    //The Label and the Button keep their text centered on one line; only the note follows the alignment, flow and wrapping
    if(!_noteTextBox)
        return;

    _noteTextBox->GetText().SetAlignment(_alignment);
    _noteTextBox->GetText().SetFlow(_flow);
    _noteTextBox->GetText().EnableWordWrap(_isWordWrapped);
}

void DemoApp::TextScene::applyFill()
{
    forEachPreviewText([this](RetroFuturaGUI::WidgetText& text) { ApplyFill(text, _fill, _fillOpacity); });
}

void DemoApp::TextScene::applyOutline()
{
    const std::string_view imagePath { ImageChoices[std::min(_outlineImage, ImageChoices.size() - 1)]._Path };

    forEachPreviewText([this, imagePath](RetroFuturaGUI::WidgetText& text)
    {
        RetroFuturaGUI::Outline& outline { text.GetOutline() };
        ApplyFill(outline, _outlineFill);
        outline.SetWidth(_outlineWidth);
        outline.SetImageFit(_outlineImageFit);

        if(imagePath.empty())
            outline.SetImageTextureID(0);
        else
            outline.SetImage(imagePath);
    });
}

void DemoApp::TextScene::applyEffects()
{
    forEachPreviewText([this](RetroFuturaGUI::WidgetText& text)
    {
        ApplyDropShadow(text.GetDropShadow(), _dropShadow);
        ApplyGlow(text.GetGlow(), _glow);
        ApplyInnerGlow(text.GetInnerGlow(), _innerGlow);
    });
}

void DemoApp::TextScene::applyRaster()
{
    forEachPreviewText([this](RetroFuturaGUI::WidgetText& text) { ApplyRaster(text, _raster); });
}

void DemoApp::TextScene::applyFog()
{
    forEachPreviewText([this](RetroFuturaGUI::WidgetText& text) { ApplyFog(text, _fog); });
}

void DemoApp::TextScene::applyGlass()
{
    u32 backdropID { 0 };

    if(_isGlass)
    {
        RetroFuturaGUI::Texture* backdrop { RetroFuturaGUI::ResourceManager::GetTexture("Resources/Images/FrutigerAero.png") };

        if(backdrop)
            backdropID = backdrop->GetID();
    }

    forEachPreviewText([this, backdropID](RetroFuturaGUI::WidgetText& text)
    {
        text.SetGlassNoise(_glassNoise);
        text.SetWindowBackgroundImageTextureID(backdropID);
    });
}

void DemoApp::TextScene::applyTexture()
{
    const std::string_view
        imagePath { ImageChoices[std::min(_image, ImageChoices.size() - 1)]._Path },
        maskPath { MaskChoices[std::min(_mask, MaskChoices.size() - 1)]._Path };

    forEachPreviewText([this, imagePath, maskPath](RetroFuturaGUI::WidgetText& text)
    {
        if(imagePath.empty())
            text.SetImageTextureID(0);
        else
            text.SetImage(imagePath);

        if(maskPath.empty())
            text.SetMaskTextureID(0);
        else
            text.SetMask(maskPath);

        text.SetImageFit(_imageFit);
        text.SetImagePadding(_imagePadding);
        text.SetMaskMode(_maskMode);
        text.SetMaskFit(_maskFit);
        text.SetMaskSpan(_maskSpan);
    });
}

void DemoApp::TextScene::applyAll()
{
    applyFont();
    applyFill();
    applyOutline();
    applyEffects();
    applyRaster();
    applyFog();
    applyGlass();
    applyTexture();
}

void DemoApp::TextScene::setFillOpacity(const f32 opacity)
{
    if(!_fillOpacitySlider)
    {
        _fillOpacity = opacity;
        applyFill();
        return;
    }

    _fillOpacitySlider->SetValue<f32>(opacity, true); //its slot keeps the value, shows it and applies the fill
}

std::string_view DemoApp::TextScene::getSampleText(const TextSample sample)
{
    switch(sample)
    {
        case TextSample::Emoji:
            return "Emoji 😀 😂 🥰 🤔\n"
                   "👍🏽 👋🏿 🙌🏼\n"
                   "👨‍👩‍👧 👩‍💻 🧑‍🚀\n"
                   "🐱 🍕 🚀 🧉 ❤️ ✨";
        case TextSample::Kanji:
            return "漢字と仮名\n"
                   "日本語の文章です。\n"
                   "東京・京都・大阪\n"
                   "春夏秋冬、花鳥風月！";
        case TextSample::Thai:
            return "ภาษาไทย\n"
                   "สวัสดีครับ\n"
                   "ขอบคุณมาก น้ำใจ\n"
                   "กรุงเทพมหานคร";
        case TextSample::Mixed:
            return "Jalapeño 🌶️, Paloma 🕊️\n"
                   "Coração 💜, Olá 👋🏽\n"
                   "แมว 🐈‍⬛, ศักดิ์สิทธิ์ ☘️\n"
                   "大山猫 🐱, あぢさゐ 🌺\n"
                   "𰻝𰻝面 🍜, ⻱龜亀龟 🐢\n"
                   "Fußgängerübergänge 🚶🏽\n"
                   "👩🏾‍👩🏾‍👧🏾‍👦🏾🏳️‍⚧️🇫🇮🫘, Unicode 18 test: 🪋";
        case TextSample::RightToLeft:
            return "שלום עולם!\n"
                   "مرحبا بالعالم\n"
                   "עברית and العربية\n"
                   "(גרסה 2.0) نسخة 3";
        case TextSample::Vertical:
            return "縦書きの\n"
                   "「テスト」です。\n"
                   "二列目、三列目";
        default: //Effects
            return "RetroFuturaGUI\nText effects\nFill, raster, fog\nGlass, metal, outline";
    }
}