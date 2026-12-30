#include "StyleSettings.hpp"
#include "ResourceManager.hpp"
#include <algorithm>
#include <cmath>
#include <format>
#include <memory>
#include <string>
#include <utility>

namespace
{
    constexpr std::array<std::string_view, 4> StateNames { "Enabled", "Hover", "Clicked", "Disabled" };
    constexpr std::array<std::string_view, 3> StopNames { "1st", "2nd", "3rd" };
    constexpr std::array<std::string_view, 2> RasterColorNames { "Primary", "Secondary" };

#if defined(TARGET_PLATFORM_GAMECUBE) //its bitmap font has no degree sign
    constexpr std::string_view RotationSpeedCaption { "Turn deg/s" };
#else
    constexpr std::string_view RotationSpeedCaption { "Turn °/s" };
#endif

    constexpr std::array<f32, 3> EvenWidths { 3.0f, 1.0f, 3.0f };
    constexpr std::array<f32, 6> FadeInWidths { 0.0f, 0.0f, 0.0f, 3.0f, 9.0f, 16.0f };
    constexpr std::array<f32, 1> BoldWidths { 6.0f };
    constexpr std::array<f32, 5> WaveWidths { 1.0f, 4.0f, 8.0f, 4.0f, 1.0f };

    constexpr std::array<f32, 4> ThinningFog { 1.0f, 0.55f, 0.3f, 0.15f };
    constexpr std::array<f32, 1> EvenFog { 0.6f };
    constexpr std::array<f32, 4> ThickeningFog { 0.15f, 0.3f, 0.55f, 1.0f };

    std::string prefixed(std::string_view prefix, std::string_view caption)
    {
        if(prefix.empty())
            return std::string(caption);

        return std::format("{} {}", prefix, caption);
    }

    /// @brief The index of the preset holding these values, or fallback
    template<uSize N> uSize presetIndex(std::span<const f32> values, std::span<const f32> (*preset)(const uSize), const uSize fallback)
    {
        for(uSize index { 0 }; index < N; ++index)
            if(std::ranges::equal(values, preset(index)))
                return index;

        return fallback;
    }
}

uSize DemoApp::TextureChoiceIndex(std::span<const TextureChoice> choices, const u32 textureID)
{
    if(0 == textureID)
        return 0;

    for(uSize index { 0 }; index < choices.size(); ++index)
    {
        const std::string_view path { choices[index]._Path };

        if(!path.empty() && RetroFuturaGUI::ResourceManager::IsLoaded(path) && textureID == RetroFuturaGUI::ResourceManager::GetTextureID(path))
            return index;
    }

    return 0;
}

DemoApp::FillSettings DemoApp::FillSettings::Uniform(const RetroFuturaGUI::Vector4& color)
{
    FillSettings settings {};

    for(std::array<RetroFuturaGUI::Vector4, 3>& stops : settings._Colors)
        stops.fill(color);

    return settings;
}

std::span<const f32> DemoApp::RasterWidthPreset(const uSize preset)
{
    switch(preset)
    {
        case 1:
            return FadeInWidths;
        case 2:
            return BoldWidths;
        case 3:
            return WaveWidths;
        default:
            return EvenWidths;
    }
}

uSize DemoApp::RasterWidthPresetIndex(std::span<const f32> widths, const uSize fallback)
{
    return presetIndex<RasterWidthPresetNames.size()>(widths, &RasterWidthPreset, fallback);
}

std::span<const f32> DemoApp::FogDensityPreset(const uSize preset)
{
    switch(preset)
    {
        case 1:
            return EvenFog;
        case 2:
            return ThickeningFog;
        default:
            return ThinningFog;
    }
}

uSize DemoApp::FogDensityPresetIndex(std::span<const f32> density, const uSize fallback)
{
    return presetIndex<FogDensityPresetNames.size()>(density, &FogDensityPreset, fallback);
}

void DemoApp::AddFillControls(ControlPage& page, FillSettings& settings, std::function<void()> apply)
{
    //Which state and stop the picker edits. Shared by the controls' slots, which outlive this call
    struct Editor
    {
        uSize
            _State { 0 },
            _Stop { 0 };
        bool
            _AllStates { true },
            _IsSyncing { false }; //while the picker is shown the edited color, which it then mustn't write back
        RetroFuturaGUI::ColorPicker* _Picker { nullptr };
    };

    std::shared_ptr<Editor> editor { std::make_shared<Editor>() };

    //Shows the edited stop's color in the picker, and its preview through the picker's signal
    const auto showEdited = [editor, &settings]()
    {
        if(!editor->_Picker)
            return;

        editor->_IsSyncing = true;
        editor->_Picker->SetColor(settings._Colors[editor->_State][editor->_Stop], true);
        editor->_IsSyncing = false;
    };

    page.AddComboBox("State", StateNames, 0, [editor, showEdited](const uSize index)
    {
        editor->_State = std::min(index, StateNames.size() - 1);
        showEdited();
    });
    page.AddCheckBox("All states", true, [editor](const bool isOn) { editor->_AllStates = isOn; });
    page.AddSlider("Color stops", 1.0f, 3.0f, static_cast<f32>(settings._StopCount), 0, [&settings, apply](const f32 value)
    {
        settings._StopCount = static_cast<u32>(std::lround(value));
        apply();
    });
    page.AddComboBox("Edited stop", StopNames, 0, [editor, showEdited](const uSize index)
    {
        editor->_Stop = std::min(index, StopNames.size() - 1);
        showEdited();
    });
    editor->_Picker = page.AddColorPicker("Color", settings._Colors[0][0], 3, [editor, &settings, apply](const RetroFuturaGUI::Vector4& color)
    {
        if(editor->_IsSyncing)
            return;

        for(uSize state { 0 }; state < settings._Colors.size(); ++state)
            if(editor->_AllStates || state == editor->_State)
                settings._Colors[state][editor->_Stop] = color;

        apply();
    });
    page.AddComboBox("Fill type", FillTypeNames, static_cast<uSize>(settings._FillType), [&settings, apply](const uSize index)
    {
        settings._FillType = static_cast<RetroFuturaGUI::FillType>(std::min(index, FillTypeNames.size() - 1));
        apply();
    });
    page.AddSlider("Degree", 0.0f, 360.0f, settings._Degree, 0, [&settings, apply](const f32 value) { settings._Degree = value; apply(); });
    page.AddSlider("Offset", 0.0f, 1.0f, settings._Offset, 2, [&settings, apply](const f32 value) { settings._Offset = value; apply(); });
    page.AddSlider("Runs/s", -2.0f, 2.0f, settings._AnimationSpeed, 2, [&settings, apply](const f32 value) { settings._AnimationSpeed = value; apply(); });
    page.AddSlider(RotationSpeedCaption, -180.0f, 180.0f, settings._RotationSpeed, 0, [&settings, apply](const f32 value) { settings._RotationSpeed = value; apply(); });
}

void DemoApp::AddRasterControls(ControlPage& page, RasterSettings& settings, std::function<void()> apply)
{
    std::shared_ptr<bool> isEditingSecondary { std::make_shared<bool>(false) };
    std::shared_ptr<RetroFuturaGUI::ColorPicker*> picker { std::make_shared<RetroFuturaGUI::ColorPicker*>(nullptr) };

    page.AddCheckBox("Raster", settings._IsOn, [&settings, apply](const bool isOn) { settings._IsOn = isOn; apply(); });
    page.AddComboBox("Pattern", RasterPatternNames, static_cast<uSize>(settings._Pattern), [&settings, apply](const uSize index)
    {
        settings._Pattern = static_cast<RetroFuturaGUI::RasterPattern>(std::min(index, RasterPatternNames.size() - 1));
        apply();
    });
    page.AddSlider("Spacing", 1.0f, 16.0f, settings._Spacing, 1, [&settings, apply](const f32 value) { settings._Spacing = value; apply(); });
    page.AddSlider("Degree", 0.0f, 360.0f, settings._Degree, 0, [&settings, apply](const f32 value) { settings._Degree = value; apply(); });
    page.AddSlider("Speed px/s", -20.0f, 20.0f, settings._AnimationSpeed, 1, [&settings, apply](const f32 value) { settings._AnimationSpeed = value; apply(); });
    page.AddSlider("Dot fade", 0.0f, 1.0f, settings._DotTransparency, 2, [&settings, apply](const f32 value) { settings._DotTransparency = value; apply(); });
    page.AddComboBox("Dot widths", RasterWidthPresetNames, settings._WidthPreset, [&settings, apply](const uSize index) { settings._WidthPreset = index; apply(); });
    page.AddComboBox("Edited color", RasterColorNames, 0, [&settings, isEditingSecondary, picker](const uSize index)
    {
        *isEditingSecondary = 1 == index;

        if(!*picker)
            return;

        (*picker)->SetColor(*isEditingSecondary ? settings._SecondaryColor : settings._PrimaryColor, true); //emitted, so its value and alpha sliders follow; writes back the same color
    });
    *picker = page.AddColorPicker("Raster color", settings._PrimaryColor, 3, [&settings, apply, isEditingSecondary](const RetroFuturaGUI::Vector4& color)
    {
        (*isEditingSecondary ? settings._SecondaryColor : settings._PrimaryColor) = color;
        apply();
    });
}

void DemoApp::AddFogControls(ControlPage& page, FogSettings& settings, std::function<void()> apply)
{
    page.AddCheckBox("Fog", settings._IsOn, [&settings, apply](const bool isOn) { settings._IsOn = isOn; apply(); });
    page.AddSlider("Fog alpha", 0.0f, 1.0f, settings._Alpha, 2, [&settings, apply](const f32 value) { settings._Alpha = value; apply(); });
    page.AddSlider("Fog speed", 0.0f, 30.0f, settings._Speed, 1, [&settings, apply](const f32 value) { settings._Speed = value; apply(); });
    page.AddSlider("Clearing", 0.0f, 1.0f, settings._Clearing, 2, [&settings, apply](const f32 value) { settings._Clearing = value; apply(); });
    page.AddComboBox("Density", FogDensityPresetNames, settings._DensityPreset, [&settings, apply](const uSize index) { settings._DensityPreset = index; apply(); });
}

void DemoApp::AddEffectControls(ControlPage& page, std::string_view prefix, const EffectKind kind, EffectSettings& settings, std::function<void()> apply)
{
    page.AddCheckBox(prefixed(prefix, "shown"), settings._IsShown, [&settings, apply](const bool isOn) { settings._IsShown = isOn; apply(); });
    page.AddColorPicker(prefixed(prefix, "color"), settings._Color, 3, [&settings, apply](const RetroFuturaGUI::Vector4& color) { settings._Color = color; apply(); });

    if(EffectKind::DropShadow != kind)
        page.AddSlider(prefixed(prefix, "width"), 0.0f, 32.0f, settings._Width, 1, [&settings, apply](const f32 value) { settings._Width = value; apply(); });

    if(EffectKind::Glow == kind)
        return;

    page.AddSlider(prefixed(prefix, "degree"), -180.0f, 180.0f, settings._Degree, 0, [&settings, apply](const f32 value) { settings._Degree = value; apply(); });
    page.AddSlider(prefixed(prefix, "distance"), 0.0f, 24.0f, settings._Distance, 1, [&settings, apply](const f32 value) { settings._Distance = value; apply(); });

    if(EffectKind::DropShadow != kind)
        return;

    page.AddSlider(prefixed(prefix, "blur"), 0.0f, 8.0f, settings._Blur, 2, [&settings, apply](const f32 value) { settings._Blur = value; apply(); });
    page.AddSlider(prefixed(prefix, "scale"), 0.5f, 1.5f, settings._Scale, 2, [&settings, apply](const f32 value) { settings._Scale = value; apply(); });
}

//The owning controls' settings live as long as the controls. Every control's slot holds the apply, which holds them
void DemoApp::AddFillControls(ControlPage& page, const FillSettings& start, std::function<void(const FillSettings&)> apply)
{
    const std::shared_ptr<FillSettings> settings { std::make_shared<FillSettings>(start) };
    AddFillControls(page, *settings, [settings, apply]() { apply(*settings); });
}

void DemoApp::AddRasterControls(ControlPage& page, const RasterSettings& start, std::function<void(const RasterSettings&)> apply)
{
    const std::shared_ptr<RasterSettings> settings { std::make_shared<RasterSettings>(start) };
    AddRasterControls(page, *settings, [settings, apply]() { apply(*settings); });
}

void DemoApp::AddFogControls(ControlPage& page, const FogSettings& start, std::function<void(const FogSettings&)> apply)
{
    const std::shared_ptr<FogSettings> settings { std::make_shared<FogSettings>(start) };
    AddFogControls(page, *settings, [settings, apply]() { apply(*settings); });
}

void DemoApp::AddEffectControls(ControlPage& page, std::string_view prefix, const EffectKind kind, const EffectSettings& start, std::function<void(const EffectSettings&)> apply)
{
    const std::shared_ptr<EffectSettings> settings { std::make_shared<EffectSettings>(start) };
    AddEffectControls(page, prefix, kind, *settings, [settings, apply]() { apply(*settings); });
}