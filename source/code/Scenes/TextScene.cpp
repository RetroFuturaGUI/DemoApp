#include "TextScene.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <span>
#include <string_view>

namespace
{
#if defined(TARGET_PLATFORM_GAMECUBE) //it has no glass
    constexpr std::string_view FogPageName { "Fog" };
#else
    constexpr std::string_view FogPageName { "Fog & glass" };
#endif

    constexpr std::array<std::string_view, 9> PageNames { "Sample & font", "Colors & fill", "Outline", "Drop shadow", "Glow & inner glow", "Raster", FogPageName, "Image & mask", "Glyph jitter" };
    constexpr u32 RowsPerPage { 15 };

#if defined(TARGET_PLATFORM_GAMECUBE) //its one bitmap font has Latin and Thai
    constexpr std::array<std::string_view, 2> SampleNames { "Effects", "Thai" };
#else
    constexpr std::array<std::string_view, 7> SampleNames { "Effects", "Emoji", "Kanji", "Thai", "Mixed scripts", "Right to left", "Vertical" };
#endif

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

    //The states a glyph jitter has, and the axes it moves or scales along, as the choices list them
    constexpr std::array<std::string_view, 4> JitterStateNames { "Enabled", "Disabled", "Hover", "Clicked" };
    constexpr std::array<RetroFuturaGUI::ColorState, 4> JitterStates { RetroFuturaGUI::ColorState::Enabled, RetroFuturaGUI::ColorState::Disabled, RetroFuturaGUI::ColorState::Hover, RetroFuturaGUI::ColorState::Clicked };
    constexpr std::array<std::string_view, 3> AxesNames { "X and Y", "X", "Y" };
    constexpr std::array<RetroFuturaGUI::Axis, 3> AxesChoices { RetroFuturaGUI::Axis::X | RetroFuturaGUI::Axis::Y, RetroFuturaGUI::Axis::X, RetroFuturaGUI::Axis::Y };
    constexpr std::array<std::string_view, 4> EasingNames { "Linear", "Ease in", "Ease out", "Ease in and out" };

    /// @brief The axes choice's index showing the axes, the first (both) for any other mask
    uSize axesIndex(const RetroFuturaGUI::Axis axes)
    {
        const auto found { std::ranges::find(AxesChoices, axes) };
        return AxesChoices.end() == found ? 0 : static_cast<uSize>(found - AxesChoices.begin());
    }

    constexpr auto ImageLabels { DemoApp::TextureLabels(DemoApp::ImageChoices) };
    constexpr auto MaskLabels { DemoApp::TextureLabels(DemoApp::MaskChoices) };
    constexpr std::string_view GlassBackdrop { "Resources/Images/FrutigerAero.png" };
    constexpr f32 GlassFillOpacity { 0.35f };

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

    /// @brief The image file of the texture choice at the index, empty for None
    std::string_view choicePath(std::span<const DemoApp::TextureChoice> choices, const uSize index)
    {
        return choices[std::min(index, choices.size() - 1)]._Path;
    }

    /// @brief Shows the image file on a text or outline, none for an empty path
    template<class Part> void showImage(Part& part, std::string_view path)
    {
        if(path.empty())
            part.SetImageTextureID(0);
        else
            part.SetImage(path);
    }
}

void DemoApp::TextScene::SetUp()
{
    if(!_noteTextBox)
        return;

    //The three preview texts share the markup's TextPreview flavor, so the note shows the look of all of them
    const RetroFuturaGUI::WidgetText& note { _noteTextBox->GetText() };
    _fill = ReadFill(note);
    _controlPanel.Build(_controls.Get(), PageNames, RowsPerPage);

    addSampleAndFontPage(_controlPanel.GetPage(0), note);
    AddFillControls(_controlPanel.GetPage(1), _fill, [this]() { applyFill(); });
    addOutlinePage(_controlPanel.GetPage(2), note);
    addEffectPages(_controlPanel.GetPage(3), _controlPanel.GetPage(4), note);
    AddRasterControls(_controlPanel.GetPage(5), ReadRaster(note), [this](const RasterSettings& raster)
    {
        forEachPreviewText([&raster](RetroFuturaGUI::WidgetText& text) { ApplyRaster(text, raster); });
    });
    addFogAndGlassPage(_controlPanel.GetPage(6), note);
    addTexturePage(_controlPanel.GetPage(7), note);
    addGlyphJitterPage(_controlPanel.GetPage(8));    FollowOrientation();
}

void DemoApp::TextScene::FollowOrientation()
{
    if(!_scene)
        return;

    _layout.Update(_rootLasagna.Get(), _scene->GetSize().GetXY());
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

template<class Value, class Set> std::function<void(Value)> DemoApp::TextScene::onPreviews(Set set)
{
    return [this, set](const Value value) { forEachPreviewText([&set, value](RetroFuturaGUI::WidgetText& text) { set(text, value); }); };
}

template<class Value, class Set> std::function<void(Value)> DemoApp::TextScene::onNote(Set set)
{
    return [this, set](const Value value)
    {
        if(!_noteTextBox)
            return;

        set(_noteTextBox->GetText(), value);
    };
}

void DemoApp::TextScene::addSampleAndFontPage(ControlPage& page, const RetroFuturaGUI::WidgetText& note)
{
    using RetroFuturaGUI::WidgetText;

    //The note starts with the first sample's text, Effects, and the font starts as Default. The note shows the Aesthetic's
    //family as it would one of its own, so reading it would show the Aesthetic's as a choice of the list
#if defined(TARGET_PLATFORM_GAMECUBE)
    page.AddComboBox("Sample", SampleNames, 0, [this](const uSize index) { showSample(0 == index ? TextSample::Effects : TextSample::Thai); });
#else
    page.AddComboBox("Sample", SampleNames, 0, [this](const uSize index) { showSample(choiceAt<TextSample>(index, SampleNames)); });
    page.AddComboBox("Font", FontFamilies, 0, [this](const uSize index) { setFontFamily(index); });
#endif
    _sizeSlider = page.AddSlider("Size", 8.0f, 96.0f, note.GetFontSize(_fontUnit), 0, [this](const f32 size) { setFontSize(size); });

#if defined(TARGET_PLATFORM_GAMECUBE) //every size keeps its glyphs, each effect's too. In single pixels they would fill the memory.
    if(_sizeSlider)
        _sizeSlider->SetStepSize<f32>(8.0f);
#endif

    page.AddComboBox("Size unit", FontUnitNames, static_cast<uSize>(_fontUnit), [this](const uSize index)
    {
        _fontUnit = choiceAt<RetroFuturaGUI::FontSizeUnit>(index, FontUnitNames);

        if(!_sizeSlider)
            return;

        setFontSize(_sizeSlider->GetValue<f32>()); //the same number, in the other unit
    });
#if !defined(TARGET_PLATFORM_GAMECUBE) //a bitmap font has one weight and slant
    page.AddComboBox("Weight", WeightNames, weightIndex(note.GetFontWeight()), onPreviews<uSize>([](WidgetText& text, const uSize index) { text.SetFontWeight(weightAt(index)); }));
    page.AddComboBox("Slant", SlantNames, static_cast<uSize>(note.GetFontSlant()), onPreviews<uSize>([](WidgetText& text, const uSize index)
    {
        text.SetFontSlant(choiceAt<PlatformBridge::Fonts::Slant>(index, SlantNames));
    }));
#endif
    _alignmentChoice = page.AddComboBox("Alignment", AlignmentNames, static_cast<uSize>(note.GetAlignment()), onNote<uSize>([](WidgetText& text, const uSize index)
    {
        text.SetAlignment(choiceAt<RetroFuturaGUI::TextAlignment>(index, AlignmentNames));
    }));
    _flowChoice = page.AddComboBox("Flow", FlowNames, static_cast<uSize>(note.GetFlow()), [this](const uSize index)
    {
        if(!_noteTextBox)
            return;

        //Columns start at the side they read from, as the vertical sample's do; the alignment can be changed after
        const RetroFuturaGUI::TextFlow flow { choiceAt<RetroFuturaGUI::TextFlow>(index, FlowNames) };
        const RetroFuturaGUI::TextAlignment alignment
        {
            RetroFuturaGUI::TextFlow::VerticalRightToLeft == flow ? RetroFuturaGUI::TextAlignment::Right :
            RetroFuturaGUI::TextFlow::VerticalLeftToRight == flow ? RetroFuturaGUI::TextAlignment::Left : _noteTextBox->GetText().GetAlignment()
        };
        showLayout(flow, alignment);
    });
    page.AddCheckBox("Word wrap", note.IsWordWrapEnabled(), onNote<bool>([](WidgetText& text, const bool isOn) { text.EnableWordWrap(isOn); }));
    page.AddSlider("Spacing", -4.0f, 24.0f, note.GetLetterSpacing(), 1, onPreviews<f32>([](WidgetText& text, const f32 spacing) { text.SetLetterSpacing(spacing); }));
    page.AddSlider("Padding", 0.0f, 48.0f, note.GetPadding(), 0, onPreviews<f32>([](WidgetText& text, const f32 padding) { text.SetPadding(padding); }));
#if !defined(TARGET_PLATFORM_GAMECUBE) //no colored glyphs there
    page.AddSlider("Emoji tint", 0.0f, 1.0f, note.GetColorGlyphTint(), 2, onPreviews<f32>([](WidgetText& text, const f32 tint) { text.SetColorGlyphTint(tint); }));
#endif
    page.AddCheckBox("Enabled", _noteTextBox && _noteTextBox->IsEnabled(), [this](const bool isOn)
    {
        if(_noteTextBox)
            _noteTextBox->SetEnabled(isOn, false);

        if(_sampleButton)
            _sampleButton->SetEnabled(isOn, false);
    });
}

void DemoApp::TextScene::addOutlinePage(ControlPage& page, const RetroFuturaGUI::WidgetText& note)
{
    using RetroFuturaGUI::WidgetText;
    const RetroFuturaGUI::Outline& outline { note.GetOutline() };

    page.AddSlider("Outline width", 0.0f, 12.0f, outline.GetWidth(), 1, onPreviews<f32>([](WidgetText& text, const f32 width) { text.GetOutline().SetWidth(width); }));
    page.AddComboBox("Outline image", ImageLabels, TextureChoiceIndex(ImageChoices, outline.GetImageTextureID()), onPreviews<uSize>([](WidgetText& text, const uSize index)
    {
        showImage(text.GetOutline(), choicePath(ImageChoices, index));
    }));
    page.AddComboBox("Image fit", ImageFitNames, static_cast<uSize>(outline.GetImageFit()), onPreviews<uSize>([](WidgetText& text, const uSize index)
    {
        text.GetOutline().SetImageFit(choiceAt<RetroFuturaGUI::ImageFit>(index, ImageFitNames));
    }));
    AddFillControls(page, ReadFill(outline), [this](const FillSettings& fill)
    {
        forEachPreviewText([&fill](WidgetText& text) { ApplyFill(text.GetOutline(), fill); });
    });
}

void DemoApp::TextScene::addEffectPages(ControlPage& shadowPage, ControlPage& glowPage, const RetroFuturaGUI::WidgetText& note)
{
    using RetroFuturaGUI::WidgetText;

    AddEffectControls(shadowPage, "Shadow", EffectKind::DropShadow, ReadEffect(note.GetDropShadow()), [this](const EffectSettings& shadow)
    {
        forEachPreviewText([&shadow](WidgetText& text) { ApplyDropShadow(text.GetDropShadow(), shadow); });
    });
    AddEffectControls(glowPage, "Glow", EffectKind::Glow, ReadEffect(note.GetGlow()), [this](const EffectSettings& glow)
    {
        forEachPreviewText([&glow](WidgetText& text) { ApplyGlow(text.GetGlow(), glow); });
    });
    AddEffectControls(glowPage, "Inner", EffectKind::InnerGlow, ReadEffect(note.GetInnerGlow()), [this](const EffectSettings& innerGlow)
    {
        forEachPreviewText([&innerGlow](WidgetText& text) { ApplyInnerGlow(text.GetInnerGlow(), innerGlow); });
    });
}

void DemoApp::TextScene::addFogAndGlassPage(ControlPage& page, const RetroFuturaGUI::WidgetText& note)
{
    using RetroFuturaGUI::WidgetText;

    AddFogControls(page, ReadFog(note), [this](const FogSettings& fog)
    {
        forEachPreviewText([&fog](WidgetText& text) { ApplyFog(text, fog); });
    });

#if !defined(TARGET_PLATFORM_GAMECUBE)
    page.SkipRow();

    //The glass shows the window's backdrop through the glyphs, so the fill turns see-through with it
    page.AddCheckBox("Glass", 0 != note.GetWindowBackgroundImageTextureID(), [this](const bool isOn)
    {
        setFillOpacity(isOn ? GlassFillOpacity : 1.0f);
        forEachPreviewText([isOn](WidgetText& text)
        {
            if(isOn)
                text.SetWindowBackgroundImage(GlassBackdrop);
            else
                text.SetWindowBackgroundImageTextureID(0);
        });
    });

    const RetroFuturaGUI::GlassNoise& noise { note.GetGlassNoise() };
    page.AddSlider("Glass cells", 8.0f, 512.0f, noise._CellSize, 0, [this](const f32 value) { editGlassNoise([value](RetroFuturaGUI::GlassNoise& edited) { edited._CellSize = value; }); });
    page.AddSlider("Glass distortion", 0.0f, 48.0f, noise._Distortion, 1, [this](const f32 value) { editGlassNoise([value](RetroFuturaGUI::GlassNoise& edited) { edited._Distortion = value; }); });
    page.AddSlider("Glass seed", 0.0f, 16.0f, static_cast<f32>(noise._Seed), 0, [this](const f32 value)
    {
        editGlassNoise([value](RetroFuturaGUI::GlassNoise& edited) { edited._Seed = static_cast<u32>(value); });
    });
#endif
}

void DemoApp::TextScene::addTexturePage(ControlPage& page, const RetroFuturaGUI::WidgetText& note)
{
    using RetroFuturaGUI::WidgetText;

    _fillOpacitySlider = page.AddSlider("Fill opacity", 0.0f, 1.0f, _fillOpacity, 2, [this](const f32 value) { _fillOpacity = value; applyFill(); });

    //An image shows alone at first, the fill cleared over it. The opacity brings the fill back as a tint
    _imageChoice = page.AddComboBox("Image", ImageLabels, TextureChoiceIndex(ImageChoices, note.GetImageTextureID()), [this](const uSize index)
    {
        if(!_noteTextBox)
            return;

        const RetroFuturaGUI::WidgetText& shown { _noteTextBox->GetText() };
        const std::string_view path { choicePath(ImageChoices, index) };

        if(0 == shown.GetImageTextureID() && !path.empty())
            setFillOpacity(0.0f);
        else if(path.empty())
            setFillOpacity(0 != shown.GetWindowBackgroundImageTextureID() ? GlassFillOpacity : 1.0f);

        forEachPreviewText([path](WidgetText& text) { showImage(text, path); });
    });
    page.AddComboBox("Image fit", ImageFitNames, static_cast<uSize>(note.GetImageFit()), onPreviews<uSize>([](WidgetText& text, const uSize index)
    {
        text.SetImageFit(choiceAt<RetroFuturaGUI::ImageFit>(index, ImageFitNames));
    }));
    page.AddSlider("Image padding", 0.0f, 32.0f, note.GetImagePadding(), 0, onPreviews<f32>([](WidgetText& text, const f32 padding) { text.SetImagePadding(padding); }));
    page.SkipRow();
    _maskChoice = page.AddComboBox("Mask", MaskLabels, TextureChoiceIndex(MaskChoices, note.GetMaskTextureID()), onPreviews<uSize>([](WidgetText& text, const uSize index)
    {
        const std::string_view path { choicePath(MaskChoices, index) };

        if(path.empty())
            text.SetMaskTextureID(0);
        else
            text.SetMask(path);
    }));
    page.AddComboBox("Mask mode", MaskModeNames, static_cast<uSize>(note.GetMaskMode()), onPreviews<uSize>([](WidgetText& text, const uSize index)
    {
        text.SetMaskMode(choiceAt<RetroFuturaGUI::MaskMode>(index, MaskModeNames));
    }));
    page.AddComboBox("Mask fit", ImageFitNames, static_cast<uSize>(note.GetMaskFit()), onPreviews<uSize>([](WidgetText& text, const uSize index)
    {
        text.SetMaskFit(choiceAt<RetroFuturaGUI::ImageFit>(index, ImageFitNames));
    }));
    page.AddComboBox("Mask span", MaskSpanNames, static_cast<uSize>(note.GetMaskSpan()), onPreviews<uSize>([](WidgetText& text, const uSize index)
    {
        text.SetMaskSpan(choiceAt<RetroFuturaGUI::MaskSpan>(index, MaskSpanNames));
    }));
    page.SkipRow();

    //What the Note scene's Metal button did... the metal image under the chrome mask. With the fit, mask mode and span the
    //markup starts with (Fill, Shade, Each line), the metal keeps its proportions and each line is shaded into chrome
    page.AddButton("Chrome preset", [this]()
    {
        if(_imageChoice)
            _imageChoice->SetIndex(1, true);

        if(_maskChoice)
            _maskChoice->SetIndex(1, true);
    });
}

void DemoApp::TextScene::addGlyphJitterPage(ControlPage& page)
{
    using RetroFuturaGUI::GlyphJitter;
    using RetroFuturaGUI::JitterModes;
    const GlyphJitter& shown { _glyphJitters[_jitterState] };

    //A state the page hasn't edited yet jitters as Enabled does. editing it gives it its own jitter
    page.AddComboBox("State", JitterStateNames, _jitterState, [this](const uSize index)
    {
        _jitterState = std::min(index, JitterStateNames.size() - 1);
        showGlyphJitter();
    });
    _jitterMoveCheckBox = page.AddCheckBox("Move", RetroFuturaGUI::HasJitterMode(shown._Modes, JitterModes::Move), [this](const bool isOn)
    {
        editGlyphJitter([isOn](GlyphJitter& jitter) { jitter._Modes = RetroFuturaGUI::WithJitterMode(jitter._Modes, JitterModes::Move, isOn); });
    });
    _jitterMoveAxesChoice = page.AddComboBox("Move axes", AxesNames, axesIndex(shown._AxisMovement), [this](const uSize index)
    {
        editGlyphJitter([index](GlyphJitter& jitter) { jitter._AxisMovement = AxesChoices[std::min(index, AxesChoices.size() - 1)]; });
    });
    _jitterMoveRangeSlider = page.AddSlider("Move range", 0.0f, 12.0f, shown._MoveRange, 1, [this](const f32 range)
    {
        editGlyphJitter([range](GlyphJitter& jitter) { jitter._MoveRange = range; });
    });
    _jitterScaleCheckBox = page.AddCheckBox("Scale", RetroFuturaGUI::HasJitterMode(shown._Modes, JitterModes::Scale), [this](const bool isOn)
    {
        editGlyphJitter([isOn](GlyphJitter& jitter) { jitter._Modes = RetroFuturaGUI::WithJitterMode(jitter._Modes, JitterModes::Scale, isOn); });
    });
    _jitterScaleAxesChoice = page.AddComboBox("Scale axes", AxesNames, axesIndex(shown._AxisScale), [this](const uSize index)
    {
        editGlyphJitter([index](GlyphJitter& jitter) { jitter._AxisScale = AxesChoices[std::min(index, AxesChoices.size() - 1)]; });
    });
    _jitterScaleXYIndividuallyCheckBox = page.AddCheckBox("Scale X and Y individually", shown._ScaleXYIndividually, [this](const bool isOn)
    {
        editGlyphJitter([isOn](GlyphJitter& jitter) { jitter._ScaleXYIndividually = isOn; });
    });
    _jitterScaleRangeSlider = page.AddSlider("Scale range", 0.0f, 0.5f, shown._ScaleRange, 2, [this](const f32 range)
    {
        editGlyphJitter([range](GlyphJitter& jitter) { jitter._ScaleRange = range; });
    });
    _jitterRotateCheckBox = page.AddCheckBox("Rotate", RetroFuturaGUI::HasJitterMode(shown._Modes, JitterModes::Rotate), [this](const bool isOn)
    {
        editGlyphJitter([isOn](GlyphJitter& jitter) { jitter._Modes = RetroFuturaGUI::WithJitterMode(jitter._Modes, JitterModes::Rotate, isOn); });
    });
    _jitterRotateRangeSlider = page.AddSlider("Rotate range", 0.0f, 45.0f, shown._RotateRange, 1, [this](const f32 degrees)
    {
        editGlyphJitter([degrees](GlyphJitter& jitter) { jitter._RotateRange = degrees; });
    });
    _jitterIntervalSlider = page.AddSlider("Interval (ms)", 16.0f, 1000.0f, static_cast<f32>(shown._Interval.count()), 0, [this](const f32 milliseconds)
    {
        editGlyphJitter([milliseconds](GlyphJitter& jitter) { jitter._Interval = std::chrono::milliseconds(std::lround(milliseconds)); });
    });
    _jitterSmoothCheckBox = page.AddCheckBox("Smooth", shown._IsSmooth, [this](const bool isOn)
    {
        editGlyphJitter([isOn](GlyphJitter& jitter) { jitter._IsSmooth = isOn; });
    });
    _jitterEasingChoice = page.AddComboBox("Easing", EasingNames, static_cast<uSize>(shown._Easing), [this](const uSize index)
    {
        editGlyphJitter([index](GlyphJitter& jitter) { jitter._Easing = choiceAt<RetroFuturaGUI::Easing>(index, EasingNames); });
    });
    page.SkipRow();

    //The reference video's hand-drawn captions: every glyph moves, scales and turns a little, snapping to a new pose about six times a second
    page.AddButton("Caption preset", [this]()
    {
        editGlyphJitter([](GlyphJitter& jitter)
        {
            jitter = GlyphJitter
            {
                ._Modes = JitterModes::Move | JitterModes::Scale | JitterModes::Rotate,
                ._AxisMovement = RetroFuturaGUI::Axis::X | RetroFuturaGUI::Axis::Y,
                ._AxisScale = RetroFuturaGUI::Axis::X | RetroFuturaGUI::Axis::Y,
                ._ScaleXYIndividually = false,
                ._MoveRange = 1.5f,
                ._ScaleRange = 0.04f,
                ._RotateRange = 4.0f,
                ._Interval = std::chrono::milliseconds(166),
                ._IsSmooth = false,
                ._Easing = RetroFuturaGUI::Easing::EaseInOut
            };
        });
        showGlyphJitter();
    });
}

template<class Edit> void DemoApp::TextScene::editGlyphJitter(Edit&& edit)
{
    RetroFuturaGUI::GlyphJitter& jitter { _glyphJitters[_jitterState] };
    edit(jitter);

    const RetroFuturaGUI::ColorState state { JitterStates[_jitterState] };
    forEachPreviewText([&jitter, state](RetroFuturaGUI::WidgetText& text) { text.SetGlyphJitter(jitter, state); });
}

void DemoApp::TextScene::showGlyphJitter()
{
    using RetroFuturaGUI::JitterModes;
    const RetroFuturaGUI::GlyphJitter& jitter { _glyphJitters[_jitterState] };

    if(_jitterMoveCheckBox)
        _jitterMoveCheckBox->SetValue(RetroFuturaGUI::HasJitterMode(jitter._Modes, JitterModes::Move), false);

    if(_jitterScaleCheckBox)
        _jitterScaleCheckBox->SetValue(RetroFuturaGUI::HasJitterMode(jitter._Modes, JitterModes::Scale), false);

    if(_jitterRotateCheckBox)
        _jitterRotateCheckBox->SetValue(RetroFuturaGUI::HasJitterMode(jitter._Modes, JitterModes::Rotate), false);

    if(_jitterScaleXYIndividuallyCheckBox)
        _jitterScaleXYIndividuallyCheckBox->SetValue(jitter._ScaleXYIndividually, false);

    if(_jitterSmoothCheckBox)
        _jitterSmoothCheckBox->SetValue(jitter._IsSmooth, false);

    if(_jitterMoveAxesChoice)
        _jitterMoveAxesChoice->SetIndex(axesIndex(jitter._AxisMovement), false);

    if(_jitterScaleAxesChoice)
        _jitterScaleAxesChoice->SetIndex(axesIndex(jitter._AxisScale), false);

    if(_jitterEasingChoice)
        _jitterEasingChoice->SetIndex(static_cast<uSize>(jitter._Easing), false);

    if(_jitterMoveRangeSlider)
        _jitterMoveRangeSlider->SetValue<f32>(jitter._MoveRange, false);

    if(_jitterScaleRangeSlider)
        _jitterScaleRangeSlider->SetValue<f32>(jitter._ScaleRange, false);

    if(_jitterRotateRangeSlider)
        _jitterRotateRangeSlider->SetValue<f32>(jitter._RotateRange, false);

    if(_jitterIntervalSlider)
        _jitterIntervalSlider->SetValue<f32>(static_cast<f32>(jitter._Interval.count()), false);
}

void DemoApp::TextScene::showSample(const TextSample sample)
{
    if(!_noteTextBox)
        return;

    //Columns run right to left, so they start at the box's right edge, and Hebrew and Arabic are set against it too. Every other sample reads from the left
    const bool
        isVertical { TextSample::Vertical == sample },
        isRightAligned { isVertical || TextSample::RightToLeft == sample };

    _noteTextBox->GetText().SetString(getSampleText(sample), false);
    showLayout(isVertical ? RetroFuturaGUI::TextFlow::VerticalRightToLeft : RetroFuturaGUI::TextFlow::Horizontal,
               isRightAligned ? RetroFuturaGUI::TextAlignment::Right : RetroFuturaGUI::TextAlignment::Left);
}

void DemoApp::TextScene::showLayout(const RetroFuturaGUI::TextFlow flow, const RetroFuturaGUI::TextAlignment alignment)
{
    if(!_noteTextBox)
        return;

    _noteTextBox->GetText().SetFlow(flow);
    _noteTextBox->GetText().SetAlignment(alignment);

    if(_flowChoice)
        _flowChoice->SetIndex(static_cast<uSize>(flow), false);

    if(_alignmentChoice)
        _alignmentChoice->SetIndex(static_cast<uSize>(alignment), false);
}

void DemoApp::TextScene::setFontSize(const f32 size)
{
    forEachPreviewText([this, size](RetroFuturaGUI::WidgetText& text) { text.SetFontSize(size, _fontUnit); });
}

void DemoApp::TextScene::setFontFamily(const uSize index)
{
    forEachPreviewText([this, index](RetroFuturaGUI::WidgetText& text)
    {
        if(0 == index)
            text.ResetSetting(RetroFuturaGUI::StyleSetting::FontFamily); //back to the Aesthetic's
        else
            text.SetFontFamily(FontFamilies[std::min(index, FontFamilies.size() - 1)], text.GetFontSize(_fontUnit), _fontUnit, text.GetFontSlant(), text.GetFontWeight());
    });
}

template<class Edit> void DemoApp::TextScene::editGlassNoise(Edit&& edit)
{
    if(!_noteTextBox)
        return;

    RetroFuturaGUI::GlassNoise noise { _noteTextBox->GetText().GetGlassNoise() };
    edit(noise);
    forEachPreviewText([&noise](RetroFuturaGUI::WidgetText& text) { text.SetGlassNoise(noise); });
}

void DemoApp::TextScene::applyFill()
{
    forEachPreviewText([this](RetroFuturaGUI::WidgetText& text) { ApplyFill(text, _fill, _fillOpacity); });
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
#if defined(TARGET_PLATFORM_GAMECUBE)
            return "RetroFuturaGUI\nText effects\nFill, raster, fog\nMetal, outline";
#else
            return "RetroFuturaGUI\nText effects\nFill, raster, fog\nGlass, metal, outline";
#endif
    }
}