#pragma once
#include "Y2KFuturismScene_p.hpp"
#include "IncludeHelper.hpp"
#include "SvgImage.hpp"
#include <array>
#include <chrono>
#include <string>
#include <string_view>
#include <vector>

namespace DemoApp
{
    /// @brief The Y2KFuturism scene
    class Y2KFuturismScene final : public Y2KFuturismScene_p
    {
    public:
        explicit Y2KFuturismScene(RetroFuturaGUI::Window* parentWindow) : Y2KFuturismScene_p(parentWindow) {}

    privateSlots:
        void SetUpWidgets() override;

        /// @brief Moves every outline of the backdrop, hexagons and frames, toward the viewer by the time since the last frame.
        ///        One that left the view goes back to the far end, behind the last one of its kind
        void FlyBackdrop() override;

        /// @brief Lets each of the histogram's bars bounce at its own pace, between a tenth of its height and the top
        void MoveBars() override;

    private:
        /// @brief One outline of the backdrop, a hexagon or a frame. Its name in the Environment, where its center lies across
        ///        the view and how deep it lies now
        struct FlyingOutline
        {
            std::string _Name {};
            RetroFuturaGUI::WidgetReference<RetroFuturaGUI::SvgImage> _Widget { nullptr };
            RetroFuturaGUI::Vector2 _Center { 0.0f };
            f32 _Depth { 0.0f };
        };

        /// @brief Shows the sample values in the line diagram
        void showSamples();

        /// @brief Fills the backdrop with rows of outlines along the z-axis: a hexagon in each corner, and a frame around the
        ///        view halfway between two rows. The farthest are added first, so they draw first
        void addBackdropOutlines();

        /// @brief Adds a hexagon to the backdrop in the given corner at the given depth
        void addHexagon(const RetroFuturaGUI::Vector2& corner, const f32 depth);

        /// @brief Adds a frame around the view to the backdrop at the given depth
        void addFrame(const f32 depth);

        /// @brief Adds the SVG at the path to the backdrop under the name, its named path recolored to the outline color
        /// @return The new widget, or nullptr when it couldn't be added
        RetroFuturaGUI::SvgImage* addOutline(std::string_view name, std::string_view svgPath, std::string_view svgPathName, const RetroFuturaGUI::EnvironmentPlacement& placement);

        /// @brief Moves the hexagon on by the given seconds, back to the far end once it left the view
        void flyHexagon(FlyingOutline& hexagon, const f32 seconds);

        /// @brief Moves the frame on by the given seconds, back to the far end once it left the view
        void flyFrame(FlyingOutline& frame, const f32 seconds);

        /// @brief Returns whether a hexagon in the given corner at the given depth lies outside the view, as the backdrop's
        ///        perspective shows it: past the view's edge on either axis, or past the eye's near plane
        bool isHexagonOutOfView(const RetroFuturaGUI::Vector2& corner, const f32 depth) const;

        /// @brief Returns whether a frame at the given depth lies outside the view. Grown so far that the view's corners lie
        ///        inside its rounded outline, or past the eye's near plane
        bool isFrameOutOfView(const f32 depth) const;

        /// @brief Returns how far the eye sits in front of the backdrop's center, 0 before the backdrop is laid out
        f32 getEyeDistance() const;

        /// @brief Returns half the view's size, in the backdrop's units
        RetroFuturaGUI::Vector2 getViewHalfSize() const;

        /// @brief Returns the frames' size: the view's at the backdrop's center, the room the markup gives the backdrop
        RetroFuturaGUI::Vector2 getFrameSize() const;

        /// @brief Return the frames' corner radius and line width, as bgframe.svg draws them, scaled to the frames' size
        f32 getFrameCornerRadius() const;
        f32 getFrameLineWidth() const;

        /// @brief Returns where an outline with the given center, size and depth sits in the backdrop.
        static RetroFuturaGUI::EnvironmentPlacement getOutlinePlacement(const RetroFuturaGUI::Vector2& center, const RetroFuturaGUI::Vector2& size, const f32 depth);

        /// @brief Returns how opaque an outline is at the given depth, up to its full opacity. It fades in at the far end rather than popping up there
        static f32 getOutlineOpacity(const f32 depth, const f32 fullOpacity);

        //The diagrams read these every frame without copying them, so they have to outlive the scene
        static constexpr std::array<f32, 12> _speedSamples { 0.2f, 0.35f, 0.3f, 0.55f, 0.5f, 0.7f, 0.65f, 0.85f, 0.8f, 0.9f, 0.75f, 0.95f };
        std::array<f32, 10> _histogramValues {};

        std::chrono::steady_clock::time_point _start { std::chrono::steady_clock::now() }; //the bars' bouncing counts from it

    //Backdrop: rows of outlines flying toward the viewer, a hexagon in each corner and a frame around the view between two
    //rows. Lengths are in the backdrop's environment units. Its room and perspective come from the markup
        std::vector<FlyingOutline>
            _hexagons {},
            _frames {};
        std::chrono::steady_clock::time_point _lastFlight {};
        static constexpr uSize _backdropRowCount { 10 };
        static constexpr RetroFuturaGUI::Vector4 _outlineColor { 0.6f, 0.92f, 1.0f, 1.0f };
        static constexpr f32
            _backdropNearPlane { 0.75f }, //of the viewing distance toward the eye, where the projection cuts off
            _backdropSpacing { 1.2f }, //between two rows
            _backdropCycleLength { static_cast<f32>(_backdropRowCount) * _backdropSpacing }, //an outline that left goes back this far
            _backdropSpeed { 1.5f }, //per second
            _backdropFrontDepth { 1.0f }, //of the nearest row as the scene starts
            _backdropFadeLength { 3.0f }, //from the far end, over which the outlines fade in
            _longestFlightStep { 0.1f }; //seconds, so a stalled frame doesn't make them leap

        static constexpr std::string_view _hexagonPath { "Resources/Images/hexagon.svg" };
        static constexpr std::array<RetroFuturaGUI::Vector2, 4> _hexagonCorners
        {
            RetroFuturaGUI::Vector2(-1.45f, 0.72f), RetroFuturaGUI::Vector2(1.45f, 0.72f), RetroFuturaGUI::Vector2(-1.45f, -0.72f), RetroFuturaGUI::Vector2(1.45f, -0.72f)
        };
        static constexpr RetroFuturaGUI::Vector2 _hexagonSize { 0.9f, 0.9f };
        static constexpr f32 _hexagonOpacity { 0.55f };

        static constexpr std::string_view _framePath { "Resources/Images/bgframe.svg" };
        static constexpr f32
            _frameCornerShare { 35.22007f / 338.66666f }, //of the frame's width, as bgframe.svg draws its corner radius
            _frameLineShare { 1.5875f / 338.66666f }, //of the frame's width, as bgframe.svg draws its line
            _frameOpacity { 0.4f };
    };
}