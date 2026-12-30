#include "GraphScene.hpp"
#include "Graph.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <limits>
#include <numbers>
#include <span>
#include <string_view>

namespace
{
    constexpr std::array<std::string_view, 4> PageNames { "Line data", "Line look", "Histogram", "Bar colors" };
    constexpr u32 RowsPerPage { 15 };

    constexpr std::array<std::string_view, 3> SeriesNames { "Line 1", "Line 2", "Line 3" };
    constexpr std::array<std::string_view, 5> GeneratorNames { "Sine", "Square", "Sawtooth", "Random walk", "Noise" };
    constexpr std::array<std::string_view, 4> BarSourceNames { "Normal", "Uniform", "Exponential", "First line" };
    constexpr std::array<std::string_view, 2> SpacingNames { "By index", "Stretched" };
    constexpr std::array<std::string_view, 2> OrientationNames { "Horizontal", "Vertical" };
    constexpr std::array<std::string_view, 2> DirectionNames { "Normal", "Inverted" };
    constexpr std::array<std::string_view, 4> LineLabelMaskNames { "None", "Always", "On hover", "Always and on hover" };
    constexpr std::array LineLabelMasks //in LineLabelMaskNames' order.
    {
        RetroFuturaGUI::LineLabelMask::None,
        RetroFuturaGUI::LineLabelMask::Always,
        RetroFuturaGUI::LineLabelMask::OnHover,
        RetroFuturaGUI::LineLabelMask::Always | RetroFuturaGUI::LineLabelMask::OnHover
    };
    constexpr std::array<std::string_view, 3> GraphMaskNames { "Lines", "Scatter", "Lines and scatter" };
    constexpr std::array GraphMasks //in GraphMaskNames' order
    {
        RetroFuturaGUI::LineGraphMask::Line,
        RetroFuturaGUI::LineGraphMask::Scatter,
        RetroFuturaGUI::LineGraphMask::Line | RetroFuturaGUI::LineGraphMask::Scatter
    };
    constexpr std::array<std::string_view, 8> PointMarkerNames { "Cross", "Circle", "Square", "Diamond", "Triangle left", "Triangle right", "Triangle up", "Triangle down" }; //in PointMarkerShape's order

    constexpr std::array StartingColors
    {
        RetroFuturaGUI::Vector4(0.36f, 0.88f, 1.0f, 1.0f),
        RetroFuturaGUI::Vector4(1.0f, 0.42f, 0.62f, 1.0f),
        RetroFuturaGUI::Vector4(0.98f, 0.82f, 0.30f, 1.0f)
    };

    template<class Enum, uSize N> Enum choiceAt(const uSize index, const std::array<std::string_view, N>&)
    {
        return static_cast<Enum>(std::min(index, N - 1));
    }

    /// @brief The lowest and highest value, a little apart when they are equal so the range never closes
    std::pair<f32, f32> rangeOf(std::span<const f32> values)
    {
        if(values.empty())
            return { 0.0f, 1.0f };

        const auto [lowest, highest] { std::minmax_element(values.begin(), values.end()) };

        if(*highest - *lowest < 0.0001f)
            return { *lowest - 0.5f, *highest + 0.5f };

        return { *lowest, *highest };
    }
}

void DemoApp::GraphScene::SetUp()
{
    for(uSize index { 0 }; index < _series.size(); ++index)
    {
        _series[index]._Color = StartingColors[index];
        _series[index]._Generator = static_cast<Generator>(index); //sine, square, sawtooth to start
    }

    _barFill = FillSettings::Uniform(RetroFuturaGUI::Vector4(0.36f, 0.68f, 0.89f, 1.0f));
    _controlPanel.Build(_controls.Get(), PageNames, RowsPerPage);
    addLineDataPage(_controlPanel.GetPage(0));
    addLineLookPage(_controlPanel.GetPage(1));
    addHistogramPage(_controlPanel.GetPage(2));
    AddFillControls(_controlPanel.GetPage(3), _barFill, [this]() { applyBarLook(); });

    if(_lines)
    {
        //The hovered or clicked point, read from the series it lies on
        _lines->Connect_OnHoverChanged([this](const uSize line, const uSize point)
        {
            if(!_hoverLabel)
                return;

            if(line >= _seriesCount || point >= _series[line]._Samples.size())
                return;

            _hoverLabel->GetText().SetString(std::format("Hovering {}, point {}: {:.3f}", SeriesNames[line], point, _series[line]._Samples[point]), false);
        }, false);
        _lines->Connect_OnPointClicked([this](const uSize line, const uSize point)
        {
            if(!_hoverLabel)
                return;

            if(line >= _seriesCount || point >= _series[line]._Samples.size())
                return;

            _hoverLabel->GetText().SetString(std::format("Clicked {}, point {}: {:.3f}", SeriesNames[line], point, _series[line]._Samples[point]), false);
        }, false);
        _lines->Connect_OnHoverEnded([this]()
        {
            if(_hoverLabel)
                _hoverLabel->GetText().SetString("Hover or click a point of a line", false);
        }, false);
    }

    regenerateLines();
    regenerateBars();
    applyLineLook();
    applyBarLook();
    _lastTick = std::chrono::steady_clock::now();
    Tick();
}

void DemoApp::GraphScene::Tick()
{
    if(!_scene)
        return;

    _layout.Update(_rootLasagna.Get(), _scene->GetSize().GetXY());

    const std::chrono::steady_clock::time_point now { std::chrono::steady_clock::now() };
    const f32 seconds { std::min(std::chrono::duration<f32>(now - _lastTick).count(), 0.25f) }; //a stalled frame doesn't flood the lines
    _lastTick = now;

    if(_isLineLive)
    {
        _stepBacklog += seconds * _stepsPerSecond;

        if(1.0f <= _stepBacklog)
        {
            while(1.0f <= _stepBacklog)
            {
                streamLines();
                _stepBacklog -= 1.0f;
            }

            bindLines();

            if(BarSource::FirstLine == _barSource)
                regenerateBars();
        }
    }

    if(_isBarLive && BarSource::FirstLine != _barSource)
    {
        addBarSamples(std::max<u32>(1, _sampleCount / 120)); //about two seconds to add a full count
        bindBars();
    }
}

void DemoApp::GraphScene::addLineDataPage(ControlPage& page)
{
    page.AddSlider("Lines", 1.0f, static_cast<f32>(MaxSeries), static_cast<f32>(_seriesCount), 0, [this](const f32 value)
    {
        _seriesCount = std::clamp<uSize>(static_cast<uSize>(std::lround(value)), 1, MaxSeries);
        bindLines();
    });

    //The series the generator and color below edit
    page.AddComboBox("Edited line", SeriesNames, _editedSeries, [this](const uSize index)
    {
        _editedSeries = std::min(index, MaxSeries - 1);

        if(_generatorChoice)
            _generatorChoice->SetIndex(static_cast<uSize>(_series[_editedSeries]._Generator), false);

        if(_seriesColorPicker)
            _seriesColorPicker->SetColor(_series[_editedSeries]._Color, true); //also shows it in the preview; writes back the same color
    });
    _generatorChoice = page.AddComboBox("Generator", GeneratorNames, static_cast<uSize>(_series[0]._Generator), [this](const uSize index)
    {
        _series[_editedSeries]._Generator = choiceAt<Generator>(index, GeneratorNames);
        regenerateLines();
    });
    _seriesColorPicker = page.AddColorPicker("Line color", _series[0]._Color, 3, [this](const RetroFuturaGUI::Vector4& color)
    {
        _series[_editedSeries]._Color = color;
        applyLineLook();
    });
    page.AddSlider("Points", 16.0f, 512.0f, static_cast<f32>(_pointCount), 0, [this](const f32 value)
    {
        _pointCount = static_cast<uSize>(std::lround(value));
        regenerateLines();
    });
    page.AddSlider("Amplitude", 0.0f, 1.0f, _amplitude, 2, [this](const f32 value) { _amplitude = value; regenerateLines(); });
    page.AddSlider("Cycles", 0.25f, 12.0f, _frequency, 2, [this](const f32 value) { _frequency = value; regenerateLines(); });
    page.AddCheckBox("Live", _isLineLive, [this](const bool isOn) { _isLineLive = isOn; });
    page.AddSlider("Steps/s", 1.0f, 480.0f, _stepsPerSecond, 0, [this](const f32 value) { _stepsPerSecond = value; });
    page.AddCheckBox("Auto range", _isLineAutoRange, [this](const bool isOn)
    {
        _isLineAutoRange = isOn;

        if(_lineMinSlider)
            _lineMinSlider->SetEnabled(!isOn, false);

        if(_lineMaxSlider)
            _lineMaxSlider->SetEnabled(!isOn, false);

        bindLines();
    });
    _lineMinSlider = page.AddSlider("Min", -2.0f, 0.0f, _lineMin, 2, [this](const f32 value) { _lineMin = value; bindLines(); });
    _lineMaxSlider = page.AddSlider("Max", 0.0f, 2.0f, _lineMax, 2, [this](const f32 value) { _lineMax = value; bindLines(); });
}

void DemoApp::GraphScene::addLineLookPage(ControlPage& page)
{
    page.AddSlider("Thickness", 1.0f, 16.0f, _lineThickness, 1, [this](const f32 value) { _lineThickness = value; applyLineLook(); });
    page.AddComboBox("Spacing", SpacingNames, static_cast<uSize>(_lineSpacing), [this](const uSize index) { _lineSpacing = choiceAt<RetroFuturaGUI::LineSpacing>(index, SpacingNames); applyLineLook(); });
    page.AddComboBox("Line labels", LineLabelMaskNames, _lineLabelMaskChoice, [this](const uSize index)
    {
        _lineLabelMaskChoice = std::min(index, LineLabelMaskNames.size() - 1);
        applyLineLook();
    });
    page.AddCheckBox("Hover value", _showsHoverValue, [this](const bool isOn) { _showsHoverValue = isOn; applyLineLook(); });
    page.AddCheckBox("Glow", _isLineGlowing, [this](const bool isOn) { _isLineGlowing = isOn; applyLineLook(); });
    page.AddCheckBox("Clamp to last value", _clampsToLastValue, [this](const bool isOn) { _clampsToLastValue = isOn; applyLineLook(); });
    page.AddComboBox("Orientation", OrientationNames, static_cast<uSize>(_lineOrientation), [this](const uSize index)
    {
        _lineOrientation = choiceAt<RetroFuturaGUI::IRangedValue::Orientation>(index, OrientationNames);
        applyLineLook();
    });
    page.AddComboBox("Direction", DirectionNames, static_cast<uSize>(_lineDirection), [this](const uSize index)
    {
        _lineDirection = choiceAt<RetroFuturaGUI::IRangedValue::TrackDirection>(index, DirectionNames);
        applyLineLook();
    });
    page.AddCheckBox("Axes", _showsLineAxes, [this](const bool isOn) { _showsLineAxes = isOn; applyLineLook(); });
    page.AddCheckBox("Range lines", _showsLineRangeLines, [this](const bool isOn) { _showsLineRangeLines = isOn; applyLineLook(); });
    page.AddComboBox("Graph", GraphMaskNames, _graphMaskChoice, [this](const uSize index)
    {
        _graphMaskChoice = std::min(index, GraphMaskNames.size() - 1);
        applyLineLook();
    });
    page.AddComboBox("Point markers", PointMarkerNames, static_cast<uSize>(_pointMarkerShape), [this](const uSize index)
    {
        _pointMarkerShape = choiceAt<RetroFuturaGUI::PointMarkerShape>(index, PointMarkerNames);
        applyLineLook();
    });
}

void DemoApp::GraphScene::addHistogramPage(ControlPage& page)
{
    page.AddComboBox("Source", BarSourceNames, static_cast<uSize>(_barSource), [this](const uSize index)
    {
        _barSource = choiceAt<BarSource>(index, BarSourceNames);
        regenerateBars();
    });
    page.AddSlider("Bins", 4.0f, 64.0f, static_cast<f32>(_binCount), 0, [this](const f32 value)
    {
        _binCount = static_cast<u32>(std::lround(value));
        regenerateBars();
    });
    page.AddSlider("Samples", 100.0f, 20000.0f, static_cast<f32>(_sampleCount), 0, [this](const f32 value)
    {
        _sampleCount = static_cast<u32>(std::lround(value));
        regenerateBars();
    });
    page.AddSlider("Spread", 0.02f, 0.5f, _spread, 2, [this](const f32 value) { _spread = value; regenerateBars(); });
    page.AddCheckBox("Live accumulate", _isBarLive, [this](const bool isOn) { _isBarLive = isOn; });
    page.AddButton("Clear and bin again", [this]() { regenerateBars(); });
    page.AddCheckBox("Auto range", _isBarAutoRange, [this](const bool isOn) { _isBarAutoRange = isOn; bindBars(); });
    page.AddSlider("Bar gap", 0.0f, 16.0f, _barInterstice, 1, [this](const f32 value) { _barInterstice = value; applyBarLook(); });
    page.AddComboBox("Orientation", OrientationNames, static_cast<uSize>(_barOrientation), [this](const uSize index)
    {
        _barOrientation = choiceAt<RetroFuturaGUI::IRangedValue::Orientation>(index, OrientationNames);
        applyBarLook();
    });
    page.AddCheckBox("Raster on bars", _barRaster._IsOn, [this](const bool isOn)
    {
        _barRaster._IsOn = isOn;
        _barRaster._Spacing = 5.0f;
        applyBarLook();
    });
    page.AddCheckBox("Axes", _showsBarAxes, [this](const bool isOn) { _showsBarAxes = isOn; applyBarLook(); });
    page.AddCheckBox("Range lines", _showsBarRangeLines, [this](const bool isOn) { _showsBarRangeLines = isOn; applyBarLook(); });
}

f32 DemoApp::GraphScene::sampleAt(Series& series, const u64 step)
{
    //One cycle every point count / cycles steps
    const f32 phase { static_cast<f32>(step) * _frequency / static_cast<f32>(std::max<uSize>(_pointCount, 1)) };
    const f32 cycle { phase - std::floor(phase) };

    switch(series._Generator)
    {
        case Generator::Square:
            return (0.5f > cycle ? 1.0f : -1.0f) * _amplitude;
        case Generator::Sawtooth:
            return (cycle * 2.0f - 1.0f) * _amplitude;
        case Generator::RandomWalk:
        {
            std::normal_distribution<f32> stride { 0.0f, 0.06f };
            series._WalkValue = std::clamp(series._WalkValue + stride(_random), -1.0f, 1.0f);
            return series._WalkValue * _amplitude;
        }
        case Generator::Noise:
        {
            std::uniform_real_distribution<f32> noise { -1.0f, 1.0f };
            return noise(_random) * _amplitude;
        }
        default: //Sine
            return std::sin(2.0f * std::numbers::pi_v<f32> * cycle) * _amplitude;
    }
}

void DemoApp::GraphScene::regenerateLines()
{
    for(Series& series : _series)
    {
        series._Samples.resize(_pointCount);
        series._WalkValue = 0.0f;

        for(uSize index { 0 }; index < _pointCount; ++index)
            series._Samples[index] = sampleAt(series, _step + index);
    }

    bindLines();

    if(BarSource::FirstLine == _barSource)
        regenerateBars();
}

void DemoApp::GraphScene::streamLines()
{
    ++_step;

    for(Series& series : _series)
    {
        if(series._Samples.empty())
            continue;

        std::shift_left(series._Samples.begin(), series._Samples.end(), 1);
        series._Samples.back() = sampleAt(series, _step + series._Samples.size() - 1);
    }
}

void DemoApp::GraphScene::bindLines()
{
    if(!_lines)
        return;

    f32
        lowest { _lineMin },
        highest { _lineMax };

    if(_isLineAutoRange)
    {
        lowest = std::numeric_limits<f32>::max();
        highest = std::numeric_limits<f32>::lowest();

        for(uSize index { 0 }; index < _seriesCount; ++index)
        {
            const auto [seriesLowest, seriesHighest] { rangeOf(_series[index]._Samples) };
            lowest = std::min(lowest, seriesLowest);
            highest = std::max(highest, seriesHighest);
        }
    }

    _lines->SetMinValue<f32>(lowest);
    _lines->SetMaxValue<f32>(std::max(highest, lowest + 0.001f));

    //The shown series bound, the others unbound by an empty span
    for(uSize index { 0 }; index < MaxSeries; ++index)
        _lines->SetData<f32>(index, index < _seriesCount ? std::span<const f32>(_series[index]._Samples) : std::span<const f32>(), false);
}

void DemoApp::GraphScene::regenerateBars()
{
    if(BarSource::FirstLine == _barSource)
    {
        _bins = _series[0]._Samples;
        bindBars();
        return;
    }

    _bins.assign(_binCount, 0.0f);
    addBarSamples(_isBarLive ? 0 : _sampleCount); //live, the bins fill from empty
    bindBars();
}

void DemoApp::GraphScene::addBarSamples(const u32 count)
{
    if(_bins.empty())
        return;

    for(uSize sample { 0 }; sample < count; ++sample)
    {
        const f32 value { drawBarSample() };

        if(0.0f > value || 1.0f <= value)
            continue; //outside the bins

        ++_bins[static_cast<uSize>(value * static_cast<f32>(_bins.size()))];
    }
}

void DemoApp::GraphScene::bindBars()
{
    if(!_bars)
        return;

    const auto [lowest, highest] { rangeOf(_bins) };
    const bool isCount { BarSource::FirstLine != _barSource };

    //Counts start at 0; the mirrored line keeps its own range unless the range follows the data
    if(_isBarAutoRange)
    {
        _bars->SetMinValue<f32>(isCount ? 0.0f : lowest);
        _bars->SetMaxValue<f32>(std::max(highest, (isCount ? 0.0f : lowest) + 1.0f));
    }
    else
    {
        _bars->SetMinValue<f32>(isCount ? 0.0f : -1.0f);
        _bars->SetMaxValue<f32>(isCount ? static_cast<f32>(_sampleCount) / static_cast<f32>(std::max<uSize>(_bins.size(), 1)) * 3.0f : 1.0f);
    }

    _bars->SetData<f32>(std::span<const f32>(_bins), false);
}

f32 DemoApp::GraphScene::drawBarSample()
{
    switch(_barSource)
    {
        case BarSource::Uniform:
        {
            std::uniform_real_distribution<f32> uniform { 0.0f, 1.0f };
            return uniform(_random);
        }
        case BarSource::Exponential:
        {
            std::exponential_distribution<f32> exponential { 1.0f / std::max(_spread, 0.01f) };
            return exponential(_random);
        }
        default: //Normal
        {
            std::normal_distribution<f32> normal { 0.5f, _spread };
            return normal(_random);
        }
    }
}

void DemoApp::GraphScene::applyLineLook()
{
    if(!_lines)
        return;

    for(uSize index { 0 }; index < MaxSeries; ++index)
    {
        _lines->SetLineColor(index, _series[index]._Color);
        _lines->SetLabel(index, SeriesNames[index]);
    }

    _lines->SetLineThickness(_lineThickness);
    _lines->SetLineSpacing(_lineSpacing);
    _lines->SetLineLabelMask(LineLabelMasks[_lineLabelMaskChoice]);
    _lines->EnableHoverValue(_showsHoverValue);
    _lines->GetLineGlow().Show(_isLineGlowing);
    _lines->EnableGlowLineColor(_isLineGlowing);
    _lines->EnableClampToLastValue(_clampsToLastValue);
    _lines->SetOrientation(_lineOrientation);
    _lines->SetTrackDirection(_lineDirection);

    for(RetroFuturaGUI::DiagramAxis* axis : { &_lines->GetHorizontalAxis(), &_lines->GetVerticalAxis() })
    {
        axis->Show(_showsLineAxes);
        axis->ShowRangeLines(_showsLineRangeLines);
    }

    _lines->SetGraphMask(GraphMasks[_graphMaskChoice]);
    _lines->GetPointMarker().SetShape(_pointMarkerShape);
}

void DemoApp::GraphScene::applyBarLook()
{
    if(!_bars)
        return;

    _bars->SetBarInterstice(_barInterstice);
    _bars->SetOrientation(_barOrientation);

    for(RetroFuturaGUI::DiagramAxis* axis : { &_bars->GetHorizontalAxis(), &_bars->GetVerticalAxis() })
    {
        axis->Show(_showsBarAxes);
        axis->ShowRangeLines(_showsBarRangeLines);
    }

    ApplyFill(_bars->GetGraph(), _barFill);
    ApplyRaster(_bars->GetGraph(), _barRaster);
}