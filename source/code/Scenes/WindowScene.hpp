#pragma once
#include "WindowScene_p.hpp"
#include "ControlPanel.hpp"
#include "IncludeHelper.hpp"
#include "OrientationLayout.hpp"
#include "StyleSettings.hpp"
#include "Window.hpp"
#include <array>
#include <optional>
#include <string_view>

namespace DemoApp
{
    /// @brief The window test, desktop only
    class WindowScene final : public WindowScene_p
    {
    public:
        explicit WindowScene(RetroFuturaGUI::Window* parentWindow) : WindowScene_p(parentWindow) {}

        /// @brief Gives the window back its look and docking, and closes the side window
        ~WindowScene() override;
        WindowScene(const WindowScene&) = delete;
        WindowScene(WindowScene&&) = delete;
        auto operator =(const WindowScene&) = delete;
        auto operator =(WindowScene&&) = delete;

    privateSlots:
        /// @brief Builds the controls from the window's current frame
        void SetUp() override;

        /// @brief Follows the orientation, docks the side window once it opened if a dock button asked for it, and shows the docking state
        void Tick() override;

    private:
        void addCornersPage(ControlPage& page);
        void addDockingPage(ControlPage& page);
        void addGlowPage(ControlPage& page);

        /// @brief Docks the side window to an edge of this window, opening it first when it isn't open
        void dockSideWindow(const RetroFuturaGUI::DockEdge edge);

        /// @brief Docks the side window to the edge a dock button asked for, once it is open
        void dockPendingSideWindow();

        /// @brief Takes the side window out of its docking group, when it is open
        void undockSideWindow();

        //Apply what the controls set to the window
        void applyShape();
        void applyFrame();
        void applyFills();
        void applyGlows();
        void applySquaringTime();

        OrientationLayout _layout { 0.55f, 0.35f, 0.02f };
        ControlPanel _controlPanel {};

        //Corners and frame
        RetroFuturaGUI::Vector4 _cornerRadii { 0.0f };
        bool
            _areRadiiLinked { true },
            _isLinkingRadii { false };
        u32 _cutCorners { 0 };
        f32
            _skew { 0.0f },
            _frameWidth { 0.0f },
            _frameGap { 0.0f };
        std::array<RetroFuturaGUI::Slider*, 4> _radiusSliders {};

    //Colors
        FillSettings
            _backgroundFill { FillSettings::Uniform(RetroFuturaGUI::Vector4(0.12f, 0.16f, 0.21f, 1.0f)) },
            _frameFill { FillSettings::Uniform(RetroFuturaGUI::Vector4(0.36f, 0.68f, 0.89f, 1.0f)) };
        bool
            _isBackgroundEdited { false },
            _isFrameEdited { false };

    //Frame glow
        EffectSettings
            _frameGlow { ._Color = RetroFuturaGUI::Vector4(0.36f, 0.68f, 0.89f, 0.7f), ._Width = 10.0f },
            _frameInnerGlow { ._Color = RetroFuturaGUI::Vector4(1.0f, 1.0f, 1.0f, 0.4f), ._Width = 3.0f, ._Distance = 1.0f };
        bool _isGlowOverBackground { false };

    //Docking
        f32
            _dockingPadding { 0.0f },
            _squaringTime { 0.0f }; //in milliseconds
        bool _squaresDockedCorners { true };
        std::optional<RetroFuturaGUI::DockEdge> _pendingDock {};

        static constexpr std::string_view SideWindowName { "SideWindow" };
    };
}