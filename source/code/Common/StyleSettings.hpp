#pragma once
#include "ControlPanel.hpp"
#include "FillStyle.hpp"
#include "IncludeHelper.hpp"
#include <algorithm>
#include <array>
#include <functional>
#include <span>
#include <string_view>
#include <vector>

//What the Text and Shape test scenes set on a text, background, border or outline, and the controls that edit it. Those parts
//share the setters' names but no base class, so the Apply functions are templates over the part
namespace DemoApp
{
    /// @brief The states the colors are edited for, in the order of the state choice
    inline constexpr std::array EditedColorStates
    {
        RetroFuturaGUI::ColorState::Enabled,
        RetroFuturaGUI::ColorState::Hover,
        RetroFuturaGUI::ColorState::Clicked,
        RetroFuturaGUI::ColorState::Disabled
    };

    inline constexpr std::array<std::string_view, 4> FillTypeNames { "Solid", "Linear shift", "Radial shift", "Conic shift" };
    inline constexpr std::array<std::string_view, 4> ImageFitNames { "Stretch", "Fill", "Fit", "Repeat" };
    inline constexpr std::array<std::string_view, 4> RasterPatternNames { "Dotted", "Checkered", "Striped", "Grid" };

    /// @brief An image to pick for a texture: what the choice says and the file, empty for none
    struct TextureChoice
    {
        std::string_view
            _Label {},
            _Path {};
    };

    inline constexpr std::array ImageChoices
    {
        TextureChoice { ._Label = "None", ._Path = "" },
#if defined(TARGET_PLATFORM_GAMECUBE) //only pictures a .bechaml file names are built in there. The Effects scene names these.
        TextureChoice { ._Label = "Metal bright", ._Path = "Resources/Images/metal128_bright.png" },
        TextureChoice { ._Label = "Metal radial", ._Path = "Resources/Images/metal_radial128.png" },
        TextureChoice { ._Label = "Backdrop", ._Path = "Resources/Images/BG.jpg" }
#else
        TextureChoice { ._Label = "Metal", ._Path = "Resources/Images/metal.jpg" },
        TextureChoice { ._Label = "Metal 128", ._Path = "Resources/Images/metal128.png" },
        TextureChoice { ._Label = "Metal bright", ._Path = "Resources/Images/metal128_bright.png" },
        TextureChoice { ._Label = "Metal dark", ._Path = "Resources/Images/metal128_dark.png" },
        TextureChoice { ._Label = "Metal radial", ._Path = "Resources/Images/metal_radial128.png" },
        TextureChoice { ._Label = "Koblenz", ._Path = "Resources/Images/Koblenz.png" },
        TextureChoice { ._Label = "Backdrop", ._Path = "Resources/Images/BG.jpg" },
        TextureChoice { ._Label = "Frutiger Aero", ._Path = "Resources/Images/FrutigerAero.png" }
#endif
    };

    inline constexpr std::array MaskChoices
    {
        TextureChoice { ._Label = "None", ._Path = "" },
        TextureChoice { ._Label = "Chrome", ._Path = "Resources/Images/chrome_mask.png" },
        TextureChoice { ._Label = "Alpha test", ._Path = "Resources/Images/AlphaTest.png" }
    };

    /// @brief The labels of a texture list, for a combo box
    template<uSize N> constexpr std::array<std::string_view, N> TextureLabels(const std::array<TextureChoice, N>& choices)
    {
        std::array<std::string_view, N> labels {};

        for(uSize index { 0 }; index < N; ++index)
            labels[index] = choices[index]._Label;

        return labels;
    }

    /// @brief The index of the choice whose image the texture is, 0 (None) for no texture or one that isn't among them. Only
    ///        loaded choices are compared: a texture that shows was loaded, so finding it loads no other
    uSize TextureChoiceIndex(std::span<const TextureChoice> choices, const u32 textureID);

    /// @brief Colors per state, up to three of them making a gradient, and how the gradient moves
    struct FillSettings
    {
        std::array<std::array<RetroFuturaGUI::Vector4, 3>, EditedColorStates.size()> _Colors {};
        u32 _StopCount { 1 };
        RetroFuturaGUI::FillType _FillType { RetroFuturaGUI::FillType::Solid };
        f32
            _Degree { 0.0f },
            _Offset { 0.0f },
            _AnimationSpeed { 0.0f },
            _RotationSpeed { 0.0f };

        /// @brief Every state and stop the same color
        static FillSettings Uniform(const RetroFuturaGUI::Vector4& color);
    };

    /// @brief Sets the colors of every edited state and the gradient on a part. alphaScale scales every color's alpha
    template<class Part> void ApplyFill(Part& part, const FillSettings& settings, const f32 alphaScale = 1.0f)
    {
        const uSize stopCount { std::clamp<uSize>(settings._StopCount, 1, 3) };

        for(uSize state { 0 }; state < EditedColorStates.size(); ++state)
        {
            std::array<RetroFuturaGUI::Vector4, 3> colors { settings._Colors[state] };

            for(RetroFuturaGUI::Vector4& color : colors)
                color._A *= alphaScale;

            part.SetColors(std::span<const RetroFuturaGUI::Vector4>(colors.data(), stopCount), EditedColorStates[state]);
        }

        part.SetFillType(settings._FillType);
        part.SetGradientDegree(settings._Degree);
        part.SetGradientOffset(settings._Offset);
        part.SetGradientAnimationSpeed(settings._AnimationSpeed);
        part.SetGradientRotationSpeed(settings._RotationSpeed);
    }

    /// @brief The colors a part shows in a state, its flavors' among them. A part that can't tell those, its own, else its Enabled ones
    template<class Part> const std::vector<RetroFuturaGUI::Vector4>& ShownColors(const Part& part, const RetroFuturaGUI::ColorState state)
    {
        if constexpr (requires { part.GetShownColors(state); })
            return part.GetShownColors(state);
        else
            return part.GetColors(state).empty() ? part.GetColors(RetroFuturaGUI::ColorState::Enabled) : part.GetColors(state);
    }

    /// @brief A part's colors and gradient as the settings, so its controls start from what the markup gave it. Up to three
    ///        stops, a state with fewer repeating its last
    template<class Part> FillSettings ReadFill(const Part& part)
    {
        FillSettings settings {};
        uSize stopCount { 0 };

        for(uSize state { 0 }; state < EditedColorStates.size(); ++state)
        {
            const std::vector<RetroFuturaGUI::Vector4>& colors { ShownColors(part, EditedColorStates[state]) };

            if(colors.empty())
                continue;

            stopCount = std::max(stopCount, std::min<uSize>(colors.size(), 3));

            for(uSize stop { 0 }; stop < settings._Colors[state].size(); ++stop)
                settings._Colors[state][stop] = colors[std::min(stop, colors.size() - 1)];
        }

        if(0 != stopCount)
            settings._StopCount = static_cast<u32>(stopCount);

        settings._FillType = part.GetFillType();
        settings._Degree = part.GetGradientDegree();
        settings._Offset = part.GetGradientOffset();
        settings._AnimationSpeed = part.GetGradientAnimationSpeed();
        settings._RotationSpeed = part.GetGradientRotationSpeed();
        return settings;
    }

    /// @brief A raster laid over a part: its pattern, where it lies, how its dots grow and move, and its colors
    struct RasterSettings
    {
        bool _IsOn { false };
        RetroFuturaGUI::RasterPattern _Pattern { RetroFuturaGUI::RasterPattern::Dotted };
        f32
            _Spacing { 2.0f },
            _Degree { 35.0f },
            _AnimationSpeed { -3.0f },
            _DotTransparency { 0.4f };
        uSize _WidthPreset { 0 };
        RetroFuturaGUI::Vector4
            _PrimaryColor { 0.05f, 0.05f, 0.1f, 0.9f },
            _SecondaryColor { 0.85f, 0.9f, 1.0f, 0.7f }; //seen from the start: the Grid pattern's lines along the degree, and every other stripe or square, take it
    };

    /// @brief The width transfers the raster's width choice offers, and their names
    inline constexpr std::array<std::string_view, 4> RasterWidthPresetNames { "Even", "Fade in", "Bold", "Wave" };
    std::span<const f32> RasterWidthPreset(const uSize preset);

    /// @brief The preset whose widths these are, or fallback when none is
    uSize RasterWidthPresetIndex(std::span<const f32> widths, const uSize fallback);

    template<class Part> void ApplyRaster(Part& part, const RasterSettings& settings)
    {
        part.SetRasterPattern(settings._Pattern);
        part.SetRasterSpacing(settings._Spacing);
        part.SetRasterDegree(settings._Degree);
        part.SetRasterAnimationSpeed(settings._AnimationSpeed);
        part.SetDotTransparencyTransfer(settings._DotTransparency);
        part.SetPrimaryRasterColor(settings._PrimaryColor);
        part.SetSecondaryRasterColor(settings._SecondaryColor);
        part.SetPrimaryRasterWidthTransfer(settings._IsOn ? RasterWidthPreset(settings._WidthPreset) : std::span<const f32>()); //none turns it off
    }

    /// @brief A part's raster as the settings. Widths that are none of the presets show as the first
    template<class Part> RasterSettings ReadRaster(const Part& part)
    {
        RasterSettings settings {};
        const std::span<const f32> widths { part.GetPrimaryRasterWidthTransfer() };
        settings._IsOn = !widths.empty();
        settings._WidthPreset = RasterWidthPresetIndex(widths, 0);
        settings._Pattern = part.GetRasterPattern();
        settings._Spacing = part.GetRasterSpacing();
        settings._Degree = part.GetRasterDegree();
        settings._AnimationSpeed = part.GetRasterAnimationSpeed();
        settings._DotTransparency = part.GetDotTransparencyTransfer();
        settings._PrimaryColor = part.GetPrimaryRasterColor();
        settings._SecondaryColor = part.GetSecondaryRasterColor();
        return settings;
    }

    /// @brief Fog drifting over a part
    struct FogSettings
    {
        bool _IsOn { false };
        f32
            _Alpha { 0.8f },
            _Speed { 7.2f },
            _Clearing { 0.1f };
        uSize _DensityPreset { 0 };
    };

    inline constexpr std::array<std::string_view, 3> FogDensityPresetNames { "Thinning", "Even", "Thickening" };
    std::span<const f32> FogDensityPreset(const uSize preset);

    /// @brief The preset whose density this is, or fallback when none is
    uSize FogDensityPresetIndex(std::span<const f32> density, const uSize fallback);

    template<class Part> void ApplyFog(Part& part, const FogSettings& settings)
    {
        part.SetFogAlpha(settings._Alpha);
        part.SetFogSpeed(settings._Speed);
        part.SetFogClearing(settings._Clearing);
        part.SetFogDensity(settings._IsOn ? FogDensityPreset(settings._DensityPreset) : std::span<const f32>()); //none turns it off
    }

    /// @brief A part's fog as the settings. A density that is none of the presets shows as the first
    template<class Part> FogSettings ReadFog(const Part& part)
    {
        FogSettings settings {};
        const std::span<const f32> density { part.GetFogDensity() };
        settings._IsOn = !density.empty();
        settings._DensityPreset = FogDensityPresetIndex(density, 0);
        settings._Alpha = part.GetFogAlpha();
        settings._Speed = part.GetFogSpeed();
        settings._Clearing = part.GetFogClearing();
        return settings;
    }

    /// @brief A drop shadow, glow or inner glow. whether it shows, its color and its numbers (each effect uses some)
    struct EffectSettings
    {
        bool _IsShown { false };
        RetroFuturaGUI::Vector4 _Color { 0.0f, 0.0f, 0.0f, 0.6f };
        f32
            _Width { 6.0f },
            _Degree { -45.0f },
            _Distance { 4.0f },
            _Blur { 1.0f },
            _Scale { 1.0f };
    };

    template<class Shadow> void ApplyDropShadow(Shadow& shadow, const EffectSettings& settings)
    {
        ForEachInteractiveState([&](const RetroFuturaGUI::ColorState state) { shadow.SetColors(std::span<const RetroFuturaGUI::Vector4>(&settings._Color, 1), state); });
        shadow.SetDegree(settings._Degree);
        shadow.SetDistance(settings._Distance);
        shadow.SetBlur(settings._Blur);
        shadow.SetScale(settings._Scale);
        shadow.Show(settings._IsShown);
    }

    template<class Glow> void ApplyGlow(Glow& glow, const EffectSettings& settings)
    {
        ForEachInteractiveState([&](const RetroFuturaGUI::ColorState state) { glow.SetColors(std::span<const RetroFuturaGUI::Vector4>(&settings._Color, 1), state); });
        glow.SetWidth(settings._Width);
        glow.Show(settings._IsShown);
    }

    template<class InnerGlow> void ApplyInnerGlow(InnerGlow& innerGlow, const EffectSettings& settings)
    {
        ForEachInteractiveState([&](const RetroFuturaGUI::ColorState state) { innerGlow.SetColors(std::span<const RetroFuturaGUI::Vector4>(&settings._Color, 1), state); });
        innerGlow.SetWidth(settings._Width);
        innerGlow.SetDegree(settings._Degree);
        innerGlow.SetDistance(settings._Distance);
        innerGlow.Show(settings._IsShown);
    }

    /// @brief A drop shadow, glow or inner glow as the settings. Whether it shows, its Enabled color and the numbers it has.
    ///        What it has none of stays as EffectSettings starts it
    template<class Effect> EffectSettings ReadEffect(const Effect& effect)
    {
        EffectSettings settings {};
        settings._IsShown = effect.IsShown();

        if(const std::vector<RetroFuturaGUI::Vector4>& colors { ShownColors(effect, RetroFuturaGUI::ColorState::Enabled) }; !colors.empty())
            settings._Color = colors.front();

        if constexpr (requires { effect.GetWidth(); })
            settings._Width = effect.GetWidth();

        if constexpr (requires { effect.GetDegree(); })
            settings._Degree = effect.GetDegree();

        if constexpr (requires { effect.GetDistance(); })
            settings._Distance = effect.GetDistance();

        if constexpr (requires { effect.GetBlur(); })
            settings._Blur = effect.GetBlur();

        if constexpr (requires { effect.GetScale(); })
            settings._Scale = effect.GetScale();

        return settings;
    }

    //The controls that edit the settings above, added to a page. Each calls apply after it changed the settings, which must outlive the page's widgets (members of the scene)

    /// @brief State, "all states", stop count, edited stop, color (3 rows), fill type and the gradient's four numbers. 12 rows
    void AddFillControls(ControlPage& page, FillSettings& settings, std::function<void()> apply);

    /// @brief On, pattern, spacing, degree, speed, dot transparency, widths, edited color and color. 11 rows
    void AddRasterControls(ControlPage& page, RasterSettings& settings, std::function<void()> apply);

    /// @brief On, alpha, speed, clearing and density. 5 rows
    void AddFogControls(ControlPage& page, FogSettings& settings, std::function<void()> apply);

    /// @brief Which of an effect's numbers its controls show
    enum class EffectKind : u32
    {
        DropShadow,
        Glow,
        InnerGlow
    };

    /// @brief Shown, color and the effect's numbers, each caption prefixed. 5 to 8 rows
    void AddEffectControls(ControlPage& page, std::string_view prefix, const EffectKind kind, EffectSettings& settings, std::function<void()> apply);

    //The same controls holding their settings themselves, for a scene that keeps none. They start as start, and apply gets
    //the settings after every change

    void AddFillControls(ControlPage& page, const FillSettings& start, std::function<void(const FillSettings&)> apply);
    void AddRasterControls(ControlPage& page, const RasterSettings& start, std::function<void(const RasterSettings&)> apply);
    void AddFogControls(ControlPage& page, const FogSettings& start, std::function<void(const FogSettings&)> apply);
    void AddEffectControls(ControlPage& page, std::string_view prefix, const EffectKind kind, const EffectSettings& start, std::function<void(const EffectSettings&)> apply);
}