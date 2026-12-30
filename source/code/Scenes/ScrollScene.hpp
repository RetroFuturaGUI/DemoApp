#pragma once
#include "ScrollScene_p.hpp"
#include "ControlPanel.hpp"
#include "IncludeHelper.hpp"
#include "OrientationLayout.hpp"
#include "ScrollView.hpp"
#include <array>
#include <string>
#include <vector>

namespace DemoApp
{
    /// @brief The scroll view test
    class ScrollScene final : public ScrollScene_p
    {
    public:
        explicit ScrollScene(RetroFuturaGUI::Window* parentWindow) : ScrollScene_p(parentWindow) {}

    privateSlots:
        /// @brief Fills the view, builds the controls and connects the bars to the view
        void SetUp() override;

        /// @brief Follows the orientation, and shows the scroll positions and which bars can scroll
        void Tick() override;

        //A bar dragged, or the knob turned, scrolls the view along its axis, its 0 to 1 spread over how far the view can scroll
        void ScrollFromXBar() override;
        void ScrollFromYBar() override;
        void ScrollFromZKnob() override;

    private:
        using ScrollAxis = RetroFuturaGUI::ScrollView::ScrollAxis;
        using ScrollEnable = RetroFuturaGUI::ScrollView::ScrollEnable;

        void addAxesPage(ControlPage& page);
        void addContentPage(ControlPage& page);

        /// @brief Takes the layers out of the view and builds them anew, stacked along the chosen axis
        void rebuildContent();

        /// @brief Adds one layer: a Lasagna of buttons, the third with a ScrollView in its middle
        void addLayer(RetroFuturaGUI::ScrollView& viewport, const uSize layer);

        /// @brief Switches the view's axes as the check boxes say, and the bars with them
        void applyScrollAxes();

        /// @brief Scrolls the view along an axis to a bar's or the knob's value
        void scrollFromBar(RetroFuturaGUI::IRangedSingleValue* bar, const ScrollAxis axis);

        /// @brief Shows the view's scroll position along an axis on its bar or the knob, without it scrolling the view again
        void followOnBar(RetroFuturaGUI::IRangedSingleValue* bar, const ScrollAxis axis);

        /// @brief The X and Y bars, or the Z knob
        RetroFuturaGUI::IRangedSingleValue* getBar(const ScrollAxis axis) const;

#if defined(TARGET_PLATFORM_GAMECUBE) //a television has fewer pixels and hides some at its edges
        OrientationLayout _layout { 0.48f, 0.42f, 0.04f };
#else
        OrientationLayout _layout { 0.64f, 0.5f, 0.02f };
#endif

        ControlPanel _controlPanel {};

        //The axes the view scrolls along, X, Y and Z
        std::array<bool, 3> _isAxisOn { true, true, true };
        ScrollAxis _stackAxis { ScrollAxis::Z };
        f32 _wheelStep { 20.0f };

        //The content: how many layers, how many buttons along each side of a layer, and how big each is
#if defined(TARGET_PLATFORM_GAMECUBE) //a smaller view, and less memory for buttons
        u32
            _layerCount { 3 },
            _cellsPerSide { 4 };
        f32 _cellSize { 140.0f };
#else
        u32
            _layerCount { 4 },
            _cellsPerSide { 6 };
        f32 _cellSize { 220.0f };
#endif

        u32 _layerNumber { 0 }; //counts every layer built, so a rebuilt layer takes a name of its own
        std::vector<std::string> _layerNames {}; //the layers the view holds
        f32 _layerDepth { 150.0f };

        static constexpr f32 ViewDepth { 300.0f };
    };
}