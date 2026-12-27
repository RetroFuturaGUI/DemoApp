#pragma once
#include "Graph3dScene_p.hpp"
#include "ControlPanel.hpp"
#include "GraphHolder.hpp"
#include "IncludeHelper.hpp"
#include "Line3dGraph.hpp"
#include "Surface3dGraph.hpp"
#include "OrientationLayout.hpp"
#include <array>
#include <chrono>
#include <random>
#include <vector>

namespace DemoApp
{
    /// @brief The 3D graph test: two curves and a cloud of points in one GraphHolder's box, the cloud's graph lying over the
    ///        curves' for a combined view
    class Graph3dScene final : public Graph3dScene_p
    {
    public:
        explicit Graph3dScene(RetroFuturaGUI::Window* parentWindow) : Graph3dScene_p(parentWindow) {}

    privateSlots:
        /// @brief Shows the play/pause button's pause icon while the track plays, its play icon otherwise
        void ShowPlayPause(bool isPlaying) override;

        /// @brief Builds the controls, sets up the graphs the markup builds, and binds the data
        void SetUp() override;

        /// @brief Follows the orientation and the room's size, and turns the curves while they are live
        void Tick() override;

    private:
        static constexpr uSize CurveCount { 2 };

        void addGraphPage(ControlPage& page);
        void addSurfacePage(ControlPage& page);
        void addModelPage(ControlPage& page);
        void addAudioPage(ControlPage& page);

        /// @brief The graphs of the helix and the Lissajous figure, in CurveNames' order. Each draws its curve as its one line
        std::array<RetroFuturaGUI::Line3dGraph*, CurveCount> getCurveGraphs() const;

        /// @brief Turns the holder the markup builds to its starting view, and gives its two graphs their colors, labels and slots
        void setUpHolder();

        /// @brief Fills the curves anew from the phase, sized to the point count, and binds them
        void regenerateCurves();

        /// @brief Fills the floor's heights anew from the phase, sized to its resolution, and binds them
        void regenerateFloor();

        /// @brief Fills the cloud anew around the curves' middle, and binds it
        void regenerateCloud();

        void applyLook();

        /// @brief Shows the hovered or clicked point above the box
        void showPoint(std::string_view action, std::string_view lineName, const RetroFuturaGUI::Vector3& point);

        OrientationLayout _layout { 0.6f, 0.45f, 0.02f };
        ControlPanel _controlPanel {};

        std::array<std::vector<RetroFuturaGUI::Vector3>, CurveCount> _curvePoints {};
        std::vector<RetroFuturaGUI::Vector3> _cloudPoints {};
        std::vector<f32> _floorHeights {};
        uSize
            _graphMaskChoice { 0 },
            _lineLabelMaskChoice { 3 }, //always and on hover.
            _colorMapChoice { 0 },
            _modelColorChoice { 0 },
            _floorResolution { 32 },
            _pointCount { 160 };
        RetroFuturaGUI::PointMarkerShape _pointMarkerShape { RetroFuturaGUI::PointMarkerShape::Circle };
        f32
            _phase { 0.0f },
            _lineThickness { 3.0f },
            _floorAmplitude { 0.25f },
            _floorGridWidth { 1.0f },
            _modelHeight { 0.2f };
        RetroFuturaGUI::WireframeEdges _wireframeEdges { RetroFuturaGUI::WireframeEdges::Visible };
        bool
            _isLive { true },
            _isGlowing { false },
            _showsAxes { true },
            _showsBoxFaces { true },
            _showsCloud { true },
            _turnsByDrag { true },
            _zoomsByWheel { true },
            _isPerspective { true },
            _showsFloor { true },
            _showsFloorGrid { true },
            _fixesColorRange { false },
            _showsModel { true },
            _modelUsesTexture { true },
            _modelUsesColor { false },
            _modelUsesWireframe { false },
            _colorsReels { false },
            _showsAudioGraphs { false },
            _showsWaterfall { true },
            _showsRidges { true },
            _audioMovesGraphs { false };
        std::mt19937 _random { 1234u };
        std::chrono::steady_clock::time_point _lastTick {};
    };
}