#include "ScrollScene.hpp"
#include "Button.hpp"
#include "Lasagna.hpp"
#include <array>
#include <cmath>
#include <format>
#include <string>
#include <string_view>

namespace
{
    constexpr std::array<std::string_view, 2> PageNames { "Axes", "Content" };
    constexpr u32 RowsPerPage { 12 };

    //The most layers and buttons along a layer's sides the sliders offer
#if defined(TARGET_PLATFORM_GAMECUBE) //eight layers of a hundred buttons don't fit into its memory
    constexpr f32
        MaxLayerCount { 4.0f },
        MaxCellsPerSide { 6.0f };
#else
    constexpr f32
        MaxLayerCount { 8.0f },
        MaxCellsPerSide { 10.0f };
#endif

    constexpr std::array<std::string_view, 3> AxisNames { "X", "Y", "Z" };

    //The layer whose middle holds a ScrollView of its own, and its cells there
    constexpr uSize
        NestedLayer { 2 },
        NestedButtonCount { 12 };

    //A hue per layer, so the stack shows which layer is in front
    RetroFuturaGUI::Vector4 layerColor(const uSize layer, const f32 lightness)
    {
        constexpr std::array hues
        {
            RetroFuturaGUI::Vector3(0.86f, 0.30f, 0.36f),
            RetroFuturaGUI::Vector3(0.28f, 0.62f, 0.86f),
            RetroFuturaGUI::Vector3(0.36f, 0.76f, 0.45f),
            RetroFuturaGUI::Vector3(0.93f, 0.70f, 0.25f),
            RetroFuturaGUI::Vector3(0.62f, 0.42f, 0.86f),
            RetroFuturaGUI::Vector3(0.30f, 0.78f, 0.76f),
            RetroFuturaGUI::Vector3(0.90f, 0.48f, 0.72f),
            RetroFuturaGUI::Vector3(0.60f, 0.62f, 0.66f)
        };

        return RetroFuturaGUI::Vector4(hues[layer % hues.size()] * lightness, 1.0f);
    }

    void colorButton(RetroFuturaGUI::Button& button, const uSize layer)
    {
        button.GetBackground().SetColors(std::array { layerColor(layer, 0.75f) }, RetroFuturaGUI::ColorState::Enabled);
        button.GetBackground().SetColors(std::array { layerColor(layer, 0.95f) }, RetroFuturaGUI::ColorState::Hover);
        button.GetBackground().SetColors(std::array { layerColor(layer, 0.55f) }, RetroFuturaGUI::ColorState::Clicked);
        button.GetText().SetFontSize(14.0f, RetroFuturaGUI::FontSizeUnit::Points);
    }
}

void DemoApp::ScrollScene::SetUp()
{
    if(_viewport)
        _viewport->SetSize(RetroFuturaGUI::Vector3(_viewport->GetSize()._X, _viewport->GetSize()._Y, ViewDepth)); //a scene lies flat; the layers need depth to stack in

    _controlPanel.Build(_controls.Get(), PageNames, RowsPerPage);
    addAxesPage(_controlPanel.GetPage(0));
    addContentPage(_controlPanel.GetPage(1));

    if(_viewport)
    {
        _viewport->Connect_OnXScrolled([this]() { followOnBar(_xBar.Get(), ScrollAxis::X); }, false);
        _viewport->Connect_OnYScrolled([this]() { followOnBar(_yBar.Get(), ScrollAxis::Y); }, false);
        _viewport->Connect_OnZScrolled([this]() { followOnBar(_zKnob.Get(), ScrollAxis::Z); }, false);
        _viewport->SetWheelScrollStep(_wheelStep);
    }

    rebuildContent();
    applyScrollAxes();
    Tick();
}

void DemoApp::ScrollScene::Tick()
{
    if(!_scene)
        return;

    _layout.Update(_rootLasagna.Get(), _scene->GetSize().GetXY());

    if(!_viewport)
        return;

    //A bar can only scroll while its axis is on and the content reaches past the view along it, which changes as the view resizes
    for(const ScrollAxis axis : { ScrollAxis::X, ScrollAxis::Y, ScrollAxis::Z })
    {
        RetroFuturaGUI::IRangedSingleValue* bar { getBar(axis) };

        if(!bar)
            continue;

        const bool canScroll { _isAxisOn[static_cast<uSize>(axis)] && 0.0f < _viewport->GetMaxScrollPosition(axis) };

        if(canScroll != bar->IsEnabled())
            bar->SetEnabled(canScroll, false);
    }

    if(!_positions)
        return;

    _positions->SetItem(0, "X {:.0f} / {:.0f}", _viewport->GetScrollPosition(ScrollAxis::X), _viewport->GetMaxScrollPosition(ScrollAxis::X));
    _positions->SetItem(1, "Y {:.0f} / {:.0f}", _viewport->GetScrollPosition(ScrollAxis::Y), _viewport->GetMaxScrollPosition(ScrollAxis::Y));
    _positions->SetItem(2, "Z {:.0f} / {:.0f}", _viewport->GetScrollPosition(ScrollAxis::Z), _viewport->GetMaxScrollPosition(ScrollAxis::Z));
}

void DemoApp::ScrollScene::ScrollFromXBar()
{
    scrollFromBar(_xBar.Get(), ScrollAxis::X);
}

void DemoApp::ScrollScene::ScrollFromYBar()
{
    scrollFromBar(_yBar.Get(), ScrollAxis::Y);
}

void DemoApp::ScrollScene::ScrollFromZKnob()
{
    scrollFromBar(_zKnob.Get(), ScrollAxis::Z);
}

void DemoApp::ScrollScene::addAxesPage(ControlPage& page)
{
    for(uSize axis { 0 }; axis < AxisNames.size(); ++axis)
    {
        page.AddCheckBox(std::format("Scroll {}", AxisNames[axis]), _isAxisOn[axis], [this, axis](const bool isOn)
        {
            _isAxisOn[axis] = isOn;
            applyScrollAxes();
        });
    }

    page.AddComboBox("Stack along", AxisNames, static_cast<uSize>(_stackAxis), [this](const uSize index)
    {
        _stackAxis = static_cast<ScrollAxis>(std::min<uSize>(index, AxisNames.size() - 1));
        rebuildContent();
    });
#if !defined(TARGET_PLATFORM_GAMECUBE) //it has no wheel
    page.AddSlider("Wheel step", 5.0f, 200.0f, _wheelStep, 0, [this](const f32 value)
    {
        _wheelStep = value;

        if(_viewport)
            _viewport->SetWheelScrollStep(value);
    });
#endif

    page.SkipRow();
    page.AddButton("Back to the origin", [this]()
    {
        if(!_viewport)
            return;

        for(const ScrollAxis axis : { ScrollAxis::X, ScrollAxis::Y, ScrollAxis::Z })
            _viewport->SetScrollPosition(axis, 0.0f);
    });
    page.AddButton("To the far corner", [this]()
    {
        if(!_viewport)
            return;

        for(const ScrollAxis axis : { ScrollAxis::X, ScrollAxis::Y, ScrollAxis::Z })
            _viewport->SetScrollPosition(axis, _viewport->GetMaxScrollPosition(axis));
    });
}

void DemoApp::ScrollScene::addContentPage(ControlPage& page)
{
    page.AddSlider("Layers", 1.0f, MaxLayerCount, static_cast<f32>(_layerCount), 0, [this](const f32 value)
    {
        _layerCount = static_cast<u32>(std::lround(value));
        rebuildContent();
    });
    page.AddSlider("Buttons per side", 2.0f, MaxCellsPerSide, static_cast<f32>(_cellsPerSide), 0, [this](const f32 value)
    {
        _cellsPerSide = static_cast<u32>(std::lround(value));
        rebuildContent();
    });

    RetroFuturaGUI::Slider* cellSizeSlider { page.AddSlider("Button size", 60.0f, 400.0f, _cellSize, 0, [this](const f32 value)
    {
        _cellSize = value;
        rebuildContent();
    }) };

    if(cellSizeSlider)
        cellSizeSlider->SetStepSize<f32>(20.0f); //for the keys and controllers

    RetroFuturaGUI::Slider* layerDepthSlider { page.AddSlider("Layer depth", 20.0f, 300.0f, _layerDepth, 0, [this](const f32 value)
    {
        _layerDepth = value;
        rebuildContent();
    }) };

    if(layerDepthSlider)
        layerDepthSlider->SetStepSize<f32>(10.0f); //for the keys and controllers
}

void DemoApp::ScrollScene::rebuildContent()
{
    if(!_viewport)
        return;

    for(const std::string& name : _layerNames)
        _viewport->RemoveWidget(name);

    _layerNames.clear();

    for(uSize layer { 0 }; layer < _layerCount; ++layer)
        addLayer(*_viewport, layer);

    //Set after the layers took their sizes, so they are laid out with them
    _viewport->SetAlignmentDirection(_stackAxis);

    for(const ScrollAxis axis : { ScrollAxis::X, ScrollAxis::Y, ScrollAxis::Z })
        followOnBar(getBar(axis), axis);
}

void DemoApp::ScrollScene::addLayer(RetroFuturaGUI::ScrollView& viewport, const uSize layer)
{
    const u32 cells { _cellsPerSide };
    const RetroFuturaGUI::AxisDefinition layerAxis
    {
        ._RowDefinition = std::vector<f32>(cells, 1.0f / static_cast<f32>(cells)),
        ._ColumnDefinition = std::vector<f32>(cells, 1.0f / static_cast<f32>(cells)),
        ._LayerDefinition = { 1.0f }
    };
    std::string name { std::format("Layer{}", _layerNumber++) };
    RetroFuturaGUI::Lasagna* lasagna { viewport.AddWidget<RetroFuturaGUI::Lasagna>(name, layerAxis) };

    if(!lasagna)
        return;

    _layerNames.push_back(std::move(name));

    const f32 side { _cellSize * static_cast<f32>(cells) };
    lasagna->SetSize(RetroFuturaGUI::Vector3(side, side * 0.75f, _layerDepth));

    //The nested ScrollView takes the middle two by two cells of its layer, when the layer has room around them
    const bool hasNestedView { NestedLayer == layer && 4 <= cells };
    const u32 nestedFirst { cells / 2 - 1 };

    for(uSize row { 0 }; row < cells; ++row)
    {
        for(uSize column { 0 }; column < cells; ++column)
        {
            const bool isNestedCell { hasNestedView && row >= nestedFirst && row < nestedFirst + 2 && column >= nestedFirst && column < nestedFirst + 2 };

            if(isNestedCell)
                continue;

            RetroFuturaGUI::Button* button { lasagna->AddWidget<RetroFuturaGUI::Button>(std::format("Cell{}_{}", row, column), RetroFuturaGUI::CellPlacement { ._Row = static_cast<u32>(row), ._Column = static_cast<u32>(column), ._Padding = 6.0f }) };

            if(!button)
                continue;

            colorButton(*button, layer);
            button->GetText().SetString(std::format("L{} R{} C{}", layer + 1, row + 1, column + 1), false);
        }
    }

    if(!hasNestedView)
        return;

    RetroFuturaGUI::ScrollView* nested { lasagna->AddWidget<RetroFuturaGUI::ScrollView>("NestedView", RetroFuturaGUI::CellPlacement { ._Row = nestedFirst, ._Column = nestedFirst, ._RowSpan = 2, ._ColSpan = 2, ._Padding = 6.0f }) };

    if(!nested)
        return;

    nested->EnableBorder(true);
    nested->GetBorder().SetWidth(2.0f);
    nested->EnableScrolling(ScrollEnable::Y);

    for(uSize index { 0 }; index < NestedButtonCount; ++index)
    {
        RetroFuturaGUI::Button* button { nested->AddWidget<RetroFuturaGUI::Button>(std::format("Nested{}", index)) };

        if(!button)
            continue;

        button->SetSize(RetroFuturaGUI::Vector3(_cellSize * 1.6f, 48.0f, 0.01f));
        colorButton(*button, layer + 1);
        button->GetText().SetString(std::format("Nested {}", index + 1), false);
    }
}

void DemoApp::ScrollScene::applyScrollAxes()
{
    if(!_viewport)
        return;

    u32 mask { 0 };

    for(uSize axis { 0 }; axis < _isAxisOn.size(); ++axis)
        if(_isAxisOn[axis])
            mask |= 1u << axis; //ScrollEnable's X, Y and Z bits

    _viewport->EnableScrolling(static_cast<ScrollEnable>(mask));
    Tick(); //the bars follow at once
}

void DemoApp::ScrollScene::scrollFromBar(RetroFuturaGUI::IRangedSingleValue* bar, const ScrollAxis axis)
{
    if(!bar)
        return;

    if(!_viewport)
        return;

    _viewport->SetScrollPosition(axis, bar->GetValue<f32>() * _viewport->GetMaxScrollPosition(axis));
}

void DemoApp::ScrollScene::followOnBar(RetroFuturaGUI::IRangedSingleValue* bar, const ScrollAxis axis)
{
    if(!bar)
        return;

    if(!_viewport)
        return;

    const f32 maxPosition { _viewport->GetMaxScrollPosition(axis) };
    bar->SetValue<f32>(0.0f < maxPosition ? _viewport->GetScrollPosition(axis) / maxPosition : 0.0f, false);
}

RetroFuturaGUI::IRangedSingleValue* DemoApp::ScrollScene::getBar(const ScrollAxis axis) const
{
    switch(axis)
    {
        case ScrollAxis::Y:
            return _yBar.Get();
        case ScrollAxis::Z:
            return _zKnob.Get();
        default:
            return _xBar.Get();
    }
}