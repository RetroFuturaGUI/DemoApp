#include "Graph3dScene.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <numbers>
#include <span>
#include <string_view>

namespace
{
    constexpr std::array<std::string_view, 4> PageNames { "3D lines", "Surface", "Model", "Waterfall" };
    constexpr u32 RowsPerPage { 15 };
    constexpr std::array<std::string_view, 2> CurveNames { "Helix", "Lissajous" };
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

    constexpr std::array CurveColors
    {
        RetroFuturaGUI::Vector4(0.36f, 0.88f, 1.0f, 1.0f),
        RetroFuturaGUI::Vector4(1.0f, 0.42f, 0.62f, 1.0f)
    };

    constexpr RetroFuturaGUI::Vector4 CloudColor { 0.98f, 0.82f, 0.30f, 0.9f };
    constexpr std::array<std::string_view, 3> ColorMapNames { "Built-in", "Sunset", "Ice" };

    constexpr std::array SunsetColors //from the lows' deep violet to the highs' warm orange.
    {
        RetroFuturaGUI::Vector4(0.14f, 0.05f, 0.25f, 1.0f),
        RetroFuturaGUI::Vector4(0.55f, 0.10f, 0.60f, 1.0f),
        RetroFuturaGUI::Vector4(1.0f, 0.18f, 0.53f, 1.0f),
        RetroFuturaGUI::Vector4(1.0f, 0.75f, 0.40f, 1.0f)
    };

    constexpr std::array IceColors
    {
        RetroFuturaGUI::Vector4(0.04f, 0.10f, 0.22f, 1.0f),
        RetroFuturaGUI::Vector4(0.20f, 0.50f, 0.80f, 1.0f),
        RetroFuturaGUI::Vector4(0.85f, 0.95f, 1.0f, 1.0f)
    };

    constexpr f32 FloorHeight { -0.7f }; //the floor's middle, under the curves.
    constexpr std::array<std::string_view, 3> ModelColorNames { "Gray", "Cyan", "Pink" };

    constexpr std::array ModelColors //in ModelColorNames' order.
    {
        RetroFuturaGUI::Vector4(0.55f, 0.55f, 0.55f, 1.0f),
        RetroFuturaGUI::Vector4(0.36f, 0.88f, 1.0f, 1.0f),
        RetroFuturaGUI::Vector4(1.0f, 0.42f, 0.62f, 1.0f)
    };
    
    constexpr std::array<std::string_view, 2> WireframeEdgeNames { "Visible", "All" }; //in WireframeEdges' order.
    constexpr RetroFuturaGUI::Vector4 ReelColor { 0.98f, 0.82f, 0.30f, 1.0f };
    constexpr RetroFuturaGUI::Vector3 CassetteSize { 0.35f };
    constexpr std::string_view
        PlayIconPath { "Assets/Images/play.svg" },
        PauseIconPath { "Assets/Images/pause.svg" };
    constexpr RetroFuturaGUI::Vector2 StartingView { 22.0f, -35.0f }; //tilted to show the floor, turned to show the depth
    constexpr uSize CloudPointCount { 120 };
    constexpr f32
        PhasePerSecond { 0.6f },
        RoomEyeDistance { 4.0f }; //in the room's units, as the room grows with the window

    template<class Enum, uSize N> Enum choiceAt(const uSize index, const std::array<std::string_view, N>&)
    {
        return static_cast<Enum>(std::min(index, N - 1));
    }
}

void DemoApp::Graph3dScene::SetUp()
{
    _controlPanel.Build(_controls.Get(), PageNames, RowsPerPage);
    addGraphPage(_controlPanel.GetPage(0));
    addSurfacePage(_controlPanel.GetPage(1));
    addModelPage(_controlPanel.GetPage(2));
    addAudioPage(_controlPanel.GetPage(3));
    setUpHolder();
    regenerateCurves();
    regenerateFloor();
    regenerateCloud();
    applyLook();
    _lastTick = std::chrono::steady_clock::now();
    Tick();
}

void DemoApp::Graph3dScene::Tick()
{
    if(!_scene)
        return;

    _layout.Update(_rootLasagna.Get(), _scene->GetSize().GetXY());

    const std::chrono::steady_clock::time_point now { std::chrono::steady_clock::now() };
    const f32 seconds { std::min(std::chrono::duration<f32>(now - _lastTick).count(), 0.25f) };
    _lastTick = now;

    //The room's perspective is in pixels, so it follows the room's size
    if(_room && _isPerspective)
        _room->SetPerspective(RoomEyeDistance * _room->GetScale());
    else if(_room && !_room->IsOrthographic())
        _room->SetOrthographic();

    if(!_isLive)
        return;

    _phase = std::remainder(_phase + seconds * PhasePerSecond, 2.0f * std::numbers::pi_v<f32>);
    regenerateCurves();
    regenerateFloor();
}

void DemoApp::Graph3dScene::addGraphPage(ControlPage& page)
{
    page.AddComboBox("Graph", GraphMaskNames, _graphMaskChoice, [this](const uSize index)
    {
        _graphMaskChoice = std::min(index, GraphMaskNames.size() - 1);
        applyLook();
    });
    page.AddComboBox("Point markers", PointMarkerNames, static_cast<uSize>(_pointMarkerShape), [this](const uSize index)
    {
        _pointMarkerShape = choiceAt<RetroFuturaGUI::PointMarkerShape>(index, PointMarkerNames);
        applyLook();
    });
    page.AddSlider("Thickness", 1.0f, 12.0f, _lineThickness, 1, [this](const f32 value) { _lineThickness = value; applyLook(); });
    page.AddSlider("Points", 8.0f, 400.0f, static_cast<f32>(_pointCount), 0, [this](const f32 value)
    {
        _pointCount = static_cast<uSize>(std::lround(value));
        regenerateCurves();
    });
    page.AddComboBox("Line labels", LineLabelMaskNames, _lineLabelMaskChoice, [this](const uSize index)
    {
        _lineLabelMaskChoice = std::min(index, LineLabelMaskNames.size() - 1);
        applyLook();
    });
    page.AddCheckBox("Live", _isLive, [this](const bool isOn) { _isLive = isOn; });
    page.AddCheckBox("Glow", _isGlowing, [this](const bool isOn) { _isGlowing = isOn; applyLook(); });
    page.AddCheckBox("Audio moves the graphs", _audioMovesGraphs, [this](const bool isOn)
    {
        _audioMovesGraphs = isOn;
        regenerateFloor(); //flat while the history raises it
        applyLook();
    });
    page.AddCheckBox("Cloud", _showsCloud, [this](const bool isOn) { _showsCloud = isOn; applyLook(); });
    page.AddCheckBox("Axes", _showsAxes, [this](const bool isOn) { _showsAxes = isOn; applyLook(); });
    page.AddCheckBox("Box faces", _showsBoxFaces, [this](const bool isOn) { _showsBoxFaces = isOn; applyLook(); });
    page.AddCheckBox("Drag to turn", _turnsByDrag, [this](const bool isOn) { _turnsByDrag = isOn; applyLook(); });
    page.AddCheckBox("Wheel and pinch zoom", _zoomsByWheel, [this](const bool isOn) { _zoomsByWheel = isOn; applyLook(); });
    page.AddCheckBox("Perspective", _isPerspective, [this](const bool isOn) { _isPerspective = isOn; }); //Tick switches the room
    page.AddButton("Reset view", [this]()
    {
        if(!_box)
            return;

        _box->SetViewRotation(StartingView);
        _box->SetZoom(1.0f, true);
    });
    page.AddButton("New cloud", [this]() { regenerateCloud(); });
}

void DemoApp::Graph3dScene::addSurfacePage(ControlPage& page)
{
    page.AddCheckBox("Surface", _showsFloor, [this](const bool isOn) { _showsFloor = isOn; applyLook(); });
    page.AddCheckBox("Grid lines", _showsFloorGrid, [this](const bool isOn) { _showsFloorGrid = isOn; applyLook(); });
    page.AddSlider("Grid width", 0.5f, 6.0f, _floorGridWidth, 1, [this](const f32 value) { _floorGridWidth = value; applyLook(); });
    page.AddSlider("Resolution", 4.0f, 80.0f, static_cast<f32>(_floorResolution), 0, [this](const f32 value)
    {
        _floorResolution = static_cast<uSize>(std::lround(value));
        regenerateFloor();
    });
    page.AddSlider("Wave height", 0.0f, 0.8f, _floorAmplitude, 2, [this](const f32 value)
    {
        _floorAmplitude = value;
        regenerateFloor();
    });
    page.AddComboBox("Color map", ColorMapNames, _colorMapChoice, [this](const uSize index)
    {
        _colorMapChoice = std::min(index, ColorMapNames.size() - 1);
        applyLook();
    });
    page.AddCheckBox("Fixed color range", _fixesColorRange, [this](const bool isOn) { _fixesColorRange = isOn; applyLook(); });
}

void DemoApp::Graph3dScene::addModelPage(ControlPage& page)
{
    page.AddCheckBox("Model", _showsModel, [this](const bool isOn) { _showsModel = isOn; applyLook(); });
    page.AddCheckBox("Texture", _modelUsesTexture, [this](const bool isOn) { _modelUsesTexture = isOn; applyLook(); });
    page.AddCheckBox("Color", _modelUsesColor, [this](const bool isOn) { _modelUsesColor = isOn; applyLook(); });
    page.AddCheckBox("Wireframe", _modelUsesWireframe, [this](const bool isOn) { _modelUsesWireframe = isOn; applyLook(); });
    page.AddComboBox("Model color", ModelColorNames, _modelColorChoice, [this](const uSize index)
    {
        _modelColorChoice = std::min(index, ModelColorNames.size() - 1);
        applyLook();
    });
    page.AddComboBox("Wireframe edges", WireframeEdgeNames, static_cast<uSize>(_wireframeEdges), [this](const uSize index)
    {
        _wireframeEdges = choiceAt<RetroFuturaGUI::WireframeEdges>(index, WireframeEdgeNames);
        applyLook();
    });
    page.AddCheckBox("Reels in color", _colorsReels, [this](const bool isOn) { _colorsReels = isOn; applyLook(); });
    page.AddSlider("Height", -0.8f, 0.8f, _modelHeight, 2, [this](const f32 value) { _modelHeight = value; applyLook(); });
}

void DemoApp::Graph3dScene::addAudioPage(ControlPage& page)
{
    page.AddCheckBox("Audio graphs", _showsAudioGraphs, [this](const bool isOn) { _showsAudioGraphs = isOn; applyLook(); });
    page.AddCheckBox("Waterfall", _showsWaterfall, [this](const bool isOn) { _showsWaterfall = isOn; applyLook(); });
    page.AddCheckBox("Ridges", _showsRidges, [this](const bool isOn) { _showsRidges = isOn; applyLook(); });
}

std::array<RetroFuturaGUI::Line3dGraph*, DemoApp::Graph3dScene::CurveCount> DemoApp::Graph3dScene::getCurveGraphs() const
{
    return { _helix.Get(), _lissajous.Get() };
}

void DemoApp::Graph3dScene::setUpHolder()
{
    if(!_box)
        return;

    _box->SetViewRotation(StartingView);

    for(RetroFuturaGUI::Line3dGraph* graph : { _helix.Get(), _lissajous.Get(), _cloud.Get() })
    {
        if(!graph)
            continue;

        graph->EnableHoverValue(true);
    }

    //A graph per curve, its one line
    const std::array<RetroFuturaGUI::Line3dGraph*, CurveCount> curveGraphs { getCurveGraphs() };

    for(uSize curve { 0 }; curve < CurveCount; ++curve)
    {
        RetroFuturaGUI::Line3dGraph* graph { curveGraphs[curve] };

        if(!graph)
            continue;

        graph->SetLineColor(0, CurveColors[curve]);
        graph->SetLabel(0, CurveNames[curve]);
        graph->Connect_OnHoverChanged([this, curve](const uSize, const uSize point)
        {
            if(point < _curvePoints[curve].size())
                showPoint("Hovering", CurveNames[curve], _curvePoints[curve][point]);
        }, false);
        graph->Connect_OnPointClicked([this, curve](const uSize, const uSize point)
        {
            if(point < _curvePoints[curve].size())
                showPoint("Clicked", CurveNames[curve], _curvePoints[curve][point]);
        }, false);
    }

    if(_cloud)
    {
        _cloud->SetLineColor(0, CloudColor);
        _cloud->SetLabel(0, "Cloud");
        _cloud->Connect_OnHoverChanged([this](const uSize, const uSize point)
        {
            if(point < _cloudPoints.size())
                showPoint("Hovering", "Cloud", _cloudPoints[point]);
        }, false);
        _cloud->Connect_OnPointClicked([this](const uSize, const uSize point)
        {
            if(point < _cloudPoints.size())
                showPoint("Clicked", "Cloud", _cloudPoints[point]);
        }, false);
    }
}

void DemoApp::Graph3dScene::regenerateCurves()
{
    const uSize pointCount { std::max<uSize>(_pointCount, 2) };
    constexpr f32 turn { 2.0f * std::numbers::pi_v<f32> };

    for(std::vector<RetroFuturaGUI::Vector3>& points : _curvePoints)
        points.resize(pointCount);

    for(uSize index { 0 }; index < pointCount; ++index)
    {
        const f32 along { static_cast<f32>(index) / static_cast<f32>(pointCount - 1) };

        //A helix rising through the box, turning with the phase
        const f32 helixAngle { along * turn * 2.5f + _phase };
        _curvePoints[0][index] = RetroFuturaGUI::Vector3(0.75f * std::cos(helixAngle), along * 1.8f - 0.9f, 0.75f * std::sin(helixAngle));

        //A closed Lissajous figure through all three axes, drifting with the phase
        const f32 figureAngle { along * turn };
        _curvePoints[1][index] = RetroFuturaGUI::Vector3(0.8f * std::sin(3.0f * figureAngle + _phase), 0.8f * std::sin(2.0f * figureAngle), 0.8f * std::cos(figureAngle + _phase * 0.5f));
    }

    const std::array<RetroFuturaGUI::Line3dGraph*, CurveCount> curveGraphs { getCurveGraphs() };

    for(uSize curve { 0 }; curve < CurveCount; ++curve)
    {
        if(!curveGraphs[curve])
            continue;

        curveGraphs[curve]->SetData(0, _curvePoints[curve]); //bound again, as resizing may have moved the points
    }
}

void DemoApp::Graph3dScene::regenerateCloud()
{
    std::normal_distribution<f32> spread { 0.0f, 0.35f };
    _cloudPoints.resize(CloudPointCount);

    for(RetroFuturaGUI::Vector3& point : _cloudPoints)
        point = RetroFuturaGUI::Vector3::Clamp(RetroFuturaGUI::Vector3(spread(_random), spread(_random), spread(_random)), RetroFuturaGUI::Vector3(-1.0f), RetroFuturaGUI::Vector3(1.0f));

    if(_cloud)
        _cloud->SetData(0, _cloudPoints);
}

void DemoApp::Graph3dScene::regenerateFloor()
{
    const uSize resolution { std::max<uSize>(_floorResolution, 2) };
    const f32 amplitude { _audioMovesGraphs ? 0.0f : _floorAmplitude }; //flat while the track's history raises it.
    _floorHeights.resize(resolution * resolution);

    //Rings spreading from the middle, fading toward the edges, moving with the phase
    for(uSize row { 0 }; row < resolution; ++row)
    {
        for(uSize column { 0 }; column < resolution; ++column)
        {
            const RetroFuturaGUI::Vector2 place { RetroFuturaGUI::Vector2(static_cast<f32>(column), static_cast<f32>(row)) / static_cast<f32>(resolution - 1) * 2.0f - 1.0f };
            const f32 distance { place.GetLength() };
            _floorHeights[row * resolution + column] = FloorHeight + amplitude * std::cos(6.0f * distance - 2.0f * _phase) * std::exp(-1.5f * distance);
        }
    }

    if(_floor)
        _floor->SetData(_floorHeights, resolution); //bound again, as resizing may have moved the heights
}

void DemoApp::Graph3dScene::applyLook()
{
    if(!_box)
        return;

    const RetroFuturaGUI::GraphInteractionMask turning { RetroFuturaGUI::WithGraphInteraction(_box->GetInteractionMask(), RetroFuturaGUI::GraphInteractionMask::DragRotation, _turnsByDrag) };
    _box->SetInteractionMask(RetroFuturaGUI::WithGraphInteraction(turning, RetroFuturaGUI::GraphInteractionMask::Zoom, _zoomsByWheel));
    _box->ShowBoxFaces(_showsBoxFaces);
    _box->GetXAxis().Show(_showsAxes);
    _box->GetYAxis().Show(_showsAxes);
    _box->GetZAxis().Show(_showsAxes);

    //The audio graphs take the box over: the band levels run from 0 to 1 up the Y axis
    _box->SetAxisRange(RetroFuturaGUI::GraphAxis::Y, _showsAudioGraphs ? 0.0f : -1.0f, 1.0f, true);
    _box->ShowWidget("Waterfall", _showsAudioGraphs && _showsWaterfall);
    _box->ShowWidget("Ridges", _showsAudioGraphs && _showsRidges);
    _box->ShowWidget("Helix", !_showsAudioGraphs);
    _box->ShowWidget("Lissajous", !_showsAudioGraphs);
    _box->ShowWidget("Cloud", !_showsAudioGraphs && _showsCloud);
    _box->ShowWidget("Floor", !_showsAudioGraphs && _showsFloor);
    _box->ShowWidget("Cassette", !_showsAudioGraphs && _showsModel);
    _box->SetPlacement("Cassette", RetroFuturaGUI::EnvironmentPlacement { ._Position = RetroFuturaGUI::Vector3(0.0f, _modelHeight, 0.0f), ._Size = CassetteSize, ._Rotation = RetroFuturaGUI::Vector3(0.0f) }); //at a point of the data.

    if(_cassette)
    {
        RetroFuturaGUI::ModelDrawMask mask { RetroFuturaGUI::ModelDrawMask::Texture };
        mask = RetroFuturaGUI::WithModelDrawMode(mask, RetroFuturaGUI::ModelDrawMask::Texture, _modelUsesTexture);
        mask = RetroFuturaGUI::WithModelDrawMode(mask, RetroFuturaGUI::ModelDrawMask::Color, _modelUsesColor);
        mask = RetroFuturaGUI::WithModelDrawMode(mask, RetroFuturaGUI::ModelDrawMask::Wireframe, _modelUsesWireframe);
        _cassette->SetDrawMask(mask);
        _cassette->SetColor(ModelColors[_modelColorChoice]);
        _cassette->GetWireframe().SetEdges(_wireframeEdges);
    }

    //The reels' own mask and color win over the model's
    for(const RetroFuturaGUI::ModelMeshReference& reel : { _cassetteReelLeft, _cassetteReelRight })
    {
        if(!reel)
            continue;

        if(_colorsReels)
        {
            reel->SetDrawMask(RetroFuturaGUI::ModelDrawMask::Color);
            reel->SetColor(ReelColor);
        }
        else
        {
            reel->FollowModelDrawMask();
            reel->FollowModelColor();
        }
    }

    if(_cloud)
        _cloud->SetLineLabelMask(LineLabelMasks[_lineLabelMaskChoice]);

    if(_floor)
    {
        constexpr std::array<std::span<const RetroFuturaGUI::Vector4>, 3> colorMaps { std::span<const RetroFuturaGUI::Vector4> {}, SunsetColors, IceColors }; //in ColorMapNames' order; none is the built-in map
        _floor->GetColorMap().SetColors(colorMaps[_colorMapChoice]);
        _floor->GetGridLines().Show(_showsFloorGrid);
        _floor->GetGridLines().SetWidth(_floorGridWidth);
        _floor->GetDisplacement().Show(_audioMovesGraphs);

        if(_fixesColorRange)
            _floor->SetColorRange(RetroFuturaGUI::Vector2(-1.0f, 1.0f)); //the whole Y axis.
        else
            _floor->FollowDataColorRange();
    }

    for(RetroFuturaGUI::Line3dGraph* graph : getCurveGraphs())
    {
        if(!graph)
            continue;

        graph->SetGraphMask(GraphMasks[_graphMaskChoice]);
        graph->GetPointMarker().SetShape(_pointMarkerShape);
        graph->SetLineThickness(_lineThickness);
        graph->SetLineLabelMask(LineLabelMasks[_lineLabelMaskChoice]);
        graph->GetLineGlow().Show(_isGlowing);
    }

    //The track moves the helix, and the Lissajous figure's glow grows with its loudness
    if(_lissajous)
        _lissajous->GetLineGlow().Show(_isGlowing || _audioMovesGraphs);

    if(!_helix)
        return;

    _helix->GetDisplacement().Show(_audioMovesGraphs);
    _helix->GetPulse().Show(_audioMovesGraphs);
}

void DemoApp::Graph3dScene::showPoint(std::string_view action, std::string_view lineName, const RetroFuturaGUI::Vector3& point)
{
    if(!_hoverLabel)
        return;

    _hoverLabel->GetText().SetString(std::format("{} {}: ({:.2f}, {:.2f}, {:.2f})", action, lineName, point._X, point._Y, point._Z), false);
}

void DemoApp::Graph3dScene::ShowPlayPause(bool isPlaying)
{
    if(!_playPauseButton)
        return;

    _playPauseButton->SetIconPath(isPlaying ? PauseIconPath : PlayIconPath);
}
