#include "WindowScene.hpp"
#include "Background.hpp"
#include "Border.hpp"
#include "IRectangle.hpp"
#include <array>
#include <format>
#include <string>
#include <string_view>

namespace
{
    constexpr std::array<std::string_view, 5> PageNames { "Corners & frame", "Background colors", "Frame colors", "Frame glow", "Docking" };
    constexpr u32 RowsPerPage { 15 };
    constexpr std::array<std::string_view, 4> CornerNames { "Top left", "Top right", "Bottom right", "Bottom left" };
    constexpr std::array<std::string_view, 4> CutNames { "Cut top left", "Cut top right", "Cut bottom right", "Cut bottom left" };
    constexpr std::array CornerBits { RetroFuturaGUI::CutCorners::TopLeft, RetroFuturaGUI::CutCorners::TopRight, RetroFuturaGUI::CutCorners::BottomRight, RetroFuturaGUI::CutCorners::BottomLeft };
    constexpr std::array<std::string_view, 4> EdgeNames { "top", "right", "bottom", "left" };
    constexpr std::array Edges { RetroFuturaGUI::DockEdge::Top, RetroFuturaGUI::DockEdge::Right, RetroFuturaGUI::DockEdge::Bottom, RetroFuturaGUI::DockEdge::Left };

    template<class Part> void resetPart(Part& part)
    {
        for(const RetroFuturaGUI::StyleSetting setting : { RetroFuturaGUI::StyleSetting::CornerRadii, RetroFuturaGUI::StyleSetting::CutCorners, RetroFuturaGUI::StyleSetting::Skew,
            RetroFuturaGUI::StyleSetting::FillType, RetroFuturaGUI::StyleSetting::GradientDegree, RetroFuturaGUI::StyleSetting::GradientOffset,
            RetroFuturaGUI::StyleSetting::GradientAnimationSpeed, RetroFuturaGUI::StyleSetting::GradientRotationSpeed })
            part.ResetSetting(setting);

        for(const RetroFuturaGUI::ColorState state : DemoApp::EditedColorStates)
            part.SetColors(std::span<const glm::vec4> {}, state); //no colors of its own. the Aesthetic's again
    }

    template<class Effect> void resetEffect(Effect& effect)
    {
        for(const RetroFuturaGUI::EffectSetting setting : { RetroFuturaGUI::EffectSetting::Shown, RetroFuturaGUI::EffectSetting::Width,
            RetroFuturaGUI::EffectSetting::Degree, RetroFuturaGUI::EffectSetting::Distance })
            effect.ResetSetting(setting);

        DemoApp::ForEachInteractiveState([&](const RetroFuturaGUI::ColorState state) { effect.SetColors(std::span<const glm::vec4> {}, state); });
    }
}

DemoApp::WindowScene::~WindowScene()
{
    _pendingDock.reset();
    undockSideWindow();
    CloseWindow(SideWindowName);
    RetroFuturaGUI::Window::EnableSquaredCornersWhenDocked(true);

    if(!_parentWindow)
        return;

    _parentWindow->SetDockingPadding(0.0f);
    _parentWindow->ResetTransition(RetroFuturaGUI::TransitionProperty::CornerRadii);
    resetPart(_parentWindow->GetBackground());
    resetPart(_parentWindow->GetBorder());
    resetEffect(_parentWindow->GetBorder().GetGlow());
    resetEffect(_parentWindow->GetBorder().GetInnerGlow());
    _parentWindow->GetBorder().EnableGlowOverBackground(false);
    _parentWindow->GetBorder().ResetSetting(RetroFuturaGUI::StyleSetting::Width);
    _parentWindow->SetBorderGap(0.0f); //lays the scenes out again inside the frame's width as it is now
}

void DemoApp::WindowScene::SetUp()
{
    if(_parentWindow)
    {
        _frameWidth = _parentWindow->GetBorder().GetWidth();
        _frameGap = _parentWindow->GetBorderGap();
        _squaringTime = static_cast<f32>(_parentWindow->GetTransition(RetroFuturaGUI::TransitionProperty::CornerRadii)._Duration.count());
    }

    _controlPanel.Build(_controls.Get(), PageNames, RowsPerPage);
    addCornersPage(_controlPanel.GetPage(0));
    AddFillControls(_controlPanel.GetPage(1), _backgroundFill, [this]() { _isBackgroundEdited = true; applyFills(); });
    AddFillControls(_controlPanel.GetPage(2), _frameFill, [this]() { _isFrameEdited = true; applyFills(); });
    addGlowPage(_controlPanel.GetPage(3));
    addDockingPage(_controlPanel.GetPage(4));

    Tick();
}

void DemoApp::WindowScene::Tick()
{
    if(!_scene)
        return;

    _layout.Update(_rootLasagna.Get(), glm::vec2(_scene->GetSize()));

    dockPendingSideWindow();

    if(!_stateLabel)
        return;

    const RetroFuturaGUI::Window* sideWindow { GetOpenWindow(SideWindowName) };
    const std::string state
    {
        !sideWindow ? std::string("Side window closed") :
        sideWindow->IsDocked() ? std::string("Side window docked") : std::string("Side window open, not docked")
    };

    _stateLabel->GetText().SetString(std::format("{}   Frame {:.0f} px   Gap {:.0f} px", state, _frameWidth, _frameGap), false);
}

void DemoApp::WindowScene::addCornersPage(ControlPage& page)
{
    //Linked, a radius slider moves the others along with it
    for(uSize corner = 0; corner < CornerNames.size(); ++corner)
    {
        _radiusSliders[corner] = page.AddSlider(std::format("{} radius", CornerNames[corner]), 0.0f, 64.0f, _cornerRadii[static_cast<glm::length_t>(corner)], 0, [this, corner](const f32 value)
        {
            _cornerRadii[static_cast<glm::length_t>(corner)] = value;

            if(_isLinkingRadii)
                return;

            if(_areRadiiLinked)
            {
                _isLinkingRadii = true;

                for(uSize other = 0; other < _radiusSliders.size(); ++other)
                    if(other != corner && _radiusSliders[other])
                        _radiusSliders[other]->SetValue<f32>(value, true);

                _isLinkingRadii = false;
            }

            applyShape();
        });
    }

    page.AddCheckBox("Link radii", _areRadiiLinked, [this](const bool isOn) { _areRadiiLinked = isOn; });

    for(uSize corner = 0; corner < CornerNames.size(); ++corner)
    {
        page.AddCheckBox(CutNames[corner], false, [this, corner](const bool isOn)
        {
            const u32 bit { static_cast<u32>(CornerBits[corner]) };
            _cutCorners = isOn ? (_cutCorners | bit) : (_cutCorners & ~bit);
            applyShape();
        });
    }

    page.AddSlider("Skew", -30.0f, 30.0f, _skew, 1, [this](const f32 value) { _skew = value; applyShape(); });
    page.AddSlider("Frame width", 0.0f, 24.0f, _frameWidth, 1, [this](const f32 value) { _frameWidth = value; applyFrame(); });
    page.AddSlider("Frame gap", 0.0f, 48.0f, _frameGap, 1, [this](const f32 value) { _frameGap = value; applyFrame(); });
}

void DemoApp::WindowScene::addDockingPage(ControlPage& page)
{
    page.AddButton("Open side window", [this]() { OpenWindow(SideWindowName); });
    page.AddButton("Close side window", [this]()
    {
        _pendingDock.reset();
        CloseWindow(SideWindowName);
    });
    page.SkipRow();

    for(uSize edge = 0; edge < Edges.size(); ++edge)
        page.AddButton(std::format("Dock to the {}", EdgeNames[edge]), [this, edge]() { dockSideWindow(Edges[edge]); });

    page.AddButton("Undock", [this]()
    {
        _pendingDock.reset();
        undockSideWindow();
    });
    page.SkipRow();
    page.AddSlider("Docking padding", 0.0f, 32.0f, _dockingPadding, 0, [this](const f32 value)
    {
        _dockingPadding = value;

        if(!_parentWindow)
            return;

        _parentWindow->SetDockingPadding(value);
    });
    page.AddCheckBox("Square when docked", _squaresDockedCorners, [this](const bool isOn)
    {
        _squaresDockedCorners = isOn;
        RetroFuturaGUI::Window::EnableSquaredCornersWhenDocked(isOn);
        applyShape(); //the corners are worked out again
    });

    page.AddSlider("Squaring time (ms)", 0.0f, 1000.0f, _squaringTime, 0, [this](const f32 value) { _squaringTime = value; applySquaringTime(); });
}

void DemoApp::WindowScene::addGlowPage(ControlPage& page)
{
    AddEffectControls(page, "Glow", EffectKind::Glow, _frameGlow, [this]() { applyGlows(); });
    page.AddCheckBox("Glow over background", _isGlowOverBackground, [this](const bool isOn) { _isGlowOverBackground = isOn; applyGlows(); });
    AddEffectControls(page, "Inner", EffectKind::InnerGlow, _frameInnerGlow, [this]() { applyGlows(); });
}

void DemoApp::WindowScene::dockSideWindow(const RetroFuturaGUI::DockEdge edge)
{
    _pendingDock = edge;

    if(GetOpenWindow(SideWindowName))
        return;

    OpenWindow(SideWindowName);
}

void DemoApp::WindowScene::dockPendingSideWindow()
{
    if(!_pendingDock)
        return;

    if(!_parentWindow)
        return;

    RetroFuturaGUI::Window* sideWindow { GetOpenWindow(SideWindowName) };

    if(!sideWindow)
        return; //a later frame docks it

    sideWindow->Undock(); //from wherever it was docked before, so it can go to the edge asked for
    _parentWindow->DockWindow(sideWindow, *_pendingDock);
    _pendingDock.reset();
}

void DemoApp::WindowScene::undockSideWindow()
{
    RetroFuturaGUI::Window* sideWindow { GetOpenWindow(SideWindowName) };

    if(!sideWindow)
        return;

    sideWindow->Undock();
}

void DemoApp::WindowScene::applyShape()
{
    if(!_parentWindow)
        return;

    const RetroFuturaGUI::CutCorners cutCorners { static_cast<RetroFuturaGUI::CutCorners>(_cutCorners) };
    RetroFuturaGUI::Background& background { _parentWindow->GetBackground() };
    RetroFuturaGUI::Border& border { _parentWindow->GetBorder() };

    background.SetCornerRadii(_cornerRadii);
    border.SetCornerRadii(_cornerRadii);
    background.SetCutCorners(cutCorners);
    border.SetCutCorners(cutCorners);
    background.SetSkew(_skew);
    border.SetSkew(_skew);
}

void DemoApp::WindowScene::applyFrame()
{
    if(!_parentWindow)
        return;

    _parentWindow->GetBorder().SetWidth(_frameWidth);
    _parentWindow->SetBorderGap(_frameGap); //lays the scenes out again, inside the new width too
}

void DemoApp::WindowScene::applyGlows()
{
    if(!_parentWindow)
        return;

    RetroFuturaGUI::Border& border { _parentWindow->GetBorder() };
    ApplyGlow(border.GetGlow(), _frameGlow);
    ApplyInnerGlow(border.GetInnerGlow(), _frameInnerGlow);
    border.EnableGlowOverBackground(_isGlowOverBackground); //the glow from the frame's inner edge, while there is a gap
}

void DemoApp::WindowScene::applySquaringTime()
{
    if(!_parentWindow)
        return;

    RetroFuturaGUI::Transition transition { _parentWindow->GetTransition(RetroFuturaGUI::TransitionProperty::CornerRadii) };
    transition._Duration = std::chrono::milliseconds(static_cast<i64>(_squaringTime));
    _parentWindow->SetTransition(RetroFuturaGUI::TransitionProperty::CornerRadii, transition);
}

void DemoApp::WindowScene::applyFills()
{
    if(!_parentWindow)
        return;

    if(_isBackgroundEdited)
        ApplyFill(_parentWindow->GetBackground(), _backgroundFill);

    if(_isFrameEdited)
        ApplyFill(_parentWindow->GetBorder(), _frameFill);
}