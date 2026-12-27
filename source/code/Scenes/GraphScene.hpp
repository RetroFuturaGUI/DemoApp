#pragma once
#include "GraphScene_p.hpp"
#include "ControlPanel.hpp"
#include "IncludeHelper.hpp"
#include "OrientationLayout.hpp"
#include "StyleSettings.hpp"
#include <array>
#include <chrono>
#include <random>
#include <vector>

namespace DemoApp
{
    /// @brief The graph test
    class GraphScene final : public GraphScene_p
    {
    public:
        explicit GraphScene(RetroFuturaGUI::Window* parentWindow) : GraphScene_p(parentWindow) {}

    privateSlots:
        /// @brief Builds the controls, generates the data and binds it to the graphs
        void SetUp() override;

        /// @brief Follows the orientation, streams the lines and accumulates the Histogram while they are live
        void Tick() override;

    private:
        /// @brief What makes a line's samples
        enum class Generator : u32
        {
            Sine,
            Square,
            Sawtooth,
            RandomWalk,
            Noise
        };

        /// @brief Where the Histogram's bars come from
        enum class BarSource : u32
        {
            Normal,
            Uniform,
            Exponential,
            FirstLine
        };

        struct Series
        {
            Generator _Generator { Generator::Sine };
            RetroFuturaGUI::Vector4 _Color { 1.0f };
            std::vector<f32> _Samples {};
            f32 _WalkValue { 0.0f };
        };

        static constexpr uSize MaxSeries { 3 };

        void addLineDataPage(ControlPage& page);
        void addLineLookPage(ControlPage& page);
        void addHistogramPage(ControlPage& page);

        /// @brief The sample a series' generator gives at the sample counter's step
        f32 sampleAt(Series& series, const u64 step);

        /// @brief Fills every series anew from the current step, sized to the point count, and binds them
        void regenerateLines();

        /// @brief Moves every series one sample on: the oldest drops off the front, a new one comes at the back
        void streamLines();

        /// @brief Binds the shown series to the LineDiagram, and the range if it follows the data
        void bindLines();

        /// @brief Bins samples anew, or takes the first line, and binds the bars
        void regenerateBars();

        /// @brief Adds samples to the bins
        void addBarSamples(const u32 count);

        /// @brief Binds the bins to the Histogram, and the range if it follows the data
        void bindBars();

        /// @brief Draws a sample from the chosen distribution, from 0 to 1 when it falls inside
        f32 drawBarSample();

        void applyLineLook();
        void applyBarLook();

        OrientationLayout _layout { 0.6f, 0.45f, 0.02f };
        ControlPanel _controlPanel {};

        //Lines
        std::array<Series, MaxSeries> _series {};
        uSize
            _seriesCount { 2 },
            _editedSeries { 0 },
            _pointCount { 128 };
        f32
            _amplitude { 0.8f },
            _frequency { 2.0f },
            _stepsPerSecond { 60.0f },
            _lineMin { -1.0f },
            _lineMax { 1.0f },
            _lineThickness { 3.0f },
            _stepBacklog { 0.0f };
        u64 _step { 0 };
        bool
            _isLineLive { true },
            _isLineAutoRange { false },
            _showsHoverValue { true },
            _isLineGlowing { false },
            _clampsToLastValue { false },
            _showsLineAxes { true },
            _showsLineRangeLines { true };
        uSize
            _graphMaskChoice { 0 },
            _lineLabelMaskChoice { 2 }; //on hover.
        RetroFuturaGUI::PointMarkerShape _pointMarkerShape { RetroFuturaGUI::PointMarkerShape::Cross };
        RetroFuturaGUI::LineSpacing _lineSpacing { RetroFuturaGUI::LineSpacing::ByIndex };
        RetroFuturaGUI::IRangedValue::Orientation _lineOrientation { RetroFuturaGUI::IRangedValue::Orientation::Horizontal };
        RetroFuturaGUI::IRangedValue::TrackDirection _lineDirection { RetroFuturaGUI::IRangedValue::TrackDirection::Normal };
        RetroFuturaGUI::ComboBox* _generatorChoice { nullptr };
        RetroFuturaGUI::ColorPicker* _seriesColorPicker { nullptr };
        RetroFuturaGUI::Slider
            * _lineMinSlider { nullptr },
            * _lineMaxSlider { nullptr };

        //Bars
        std::vector<f32> _bins {};
        BarSource _barSource { BarSource::Normal };
        u32
            _binCount { 24 },
            _sampleCount { 4000 };
        f32
            _spread { 0.15f },
            _barInterstice { 3.0f };
        bool
            _isBarLive { false },
            _isBarAutoRange { true },
            _showsBarAxes { true },
            _showsBarRangeLines { true };
        RetroFuturaGUI::IRangedValue::Orientation _barOrientation { RetroFuturaGUI::IRangedValue::Orientation::Horizontal };
        FillSettings _barFill {};
        RasterSettings _barRaster {};

        std::mt19937 _random { 1234u };
        std::chrono::steady_clock::time_point _lastTick { std::chrono::steady_clock::now() };
    };
}