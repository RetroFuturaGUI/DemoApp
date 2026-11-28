#include "Y2KFuturismScene.hpp"
#include "SceneLoader.hpp"
#include <algorithm>
#include <cmath>
#include <format>
#include <span>

void DemoApp::Y2KFuturismScene::SetUpWidgets()
{
    showSamples();
    addBackdropOutlines();
}

void DemoApp::Y2KFuturismScene::FlyBackdrop()
{
    const std::chrono::steady_clock::time_point now { std::chrono::steady_clock::now() };
    const f32 seconds { std::min(std::chrono::duration<f32>(now - _lastFlight).count(), _longestFlightStep) };
    _lastFlight = now;

    for(FlyingOutline& frame : _frames)
        flyFrame(frame, seconds);

    for(FlyingOutline& hexagon : _hexagons)
        flyHexagon(hexagon, seconds);
}

void DemoApp::Y2KFuturismScene::MoveBars()
{
    if(!_boost)
        return;

    //Each bar bounces at its own pace, between a tenth of the height and the top
    const f32 seconds { std::chrono::duration<f32>(std::chrono::steady_clock::now() - _start).count() };

    for(uSize index { 0 }; _histogramValues.size() > index; ++index)
    {
        const f32 bar { static_cast<f32>(index) };
        _histogramValues[index] = 0.55f + 0.45f * std::sin(seconds * (1.6f + 0.23f * bar) + bar);
    }

    _boost->SetData(std::span<const f32>(_histogramValues), false);
}

void DemoApp::Y2KFuturismScene::addBackdropOutlines()
{
    if(!_backdrop)
        return;

    if(!_scene)
        return;

    const RetroFuturaGUI::SceneLoader::AssetScope assets { *_scene }; //the SVGs count as the scene's, so they go with it
    _hexagons.reserve(_hexagonCorners.size() * _backdropRowCount);
    _frames.reserve(_backdropRowCount);
    _lastFlight = std::chrono::steady_clock::now();

    for(uSize row { _backdropRowCount }; 0 < row; --row)
    {
        const f32 depth { _backdropFrontDepth - static_cast<f32>(row - 1) * _backdropSpacing };
        addFrame(depth - 0.5f * _backdropSpacing); //halfway to the row behind

        for(const glm::vec2& corner : _hexagonCorners)
            addHexagon(corner, depth);
    }
}

void DemoApp::Y2KFuturismScene::addHexagon(const glm::vec2& corner, const f32 depth)
{
    const std::string name { std::format("Hexagon{}", _hexagons.size()) };
    RetroFuturaGUI::SvgImage* image { addOutline(name, _hexagonPath, "hexagon", getOutlinePlacement(corner, _hexagonSize, depth)) };

    if(!image)
        return;

    image->SetOpacity(getOutlineOpacity(depth, _hexagonOpacity));
    _hexagons.push_back(FlyingOutline { ._Name = name, ._Widget = image, ._Center = corner, ._Depth = depth });
}

void DemoApp::Y2KFuturismScene::addFrame(const f32 depth)
{
    const std::string name { std::format("Frame{}", _frames.size()) };
    RetroFuturaGUI::SvgImage* image { addOutline(name, _framePath, "bgframe", getOutlinePlacement(glm::vec2(0.0f), getFrameSize(), depth)) };

    if(!image)
        return;

    image->SetOpacity(getOutlineOpacity(depth, _frameOpacity));
    _frames.push_back(FlyingOutline { ._Name = name, ._Widget = image, ._Center = glm::vec2(0.0f), ._Depth = depth });
}

RetroFuturaGUI::SvgImage* DemoApp::Y2KFuturismScene::addOutline(std::string_view name, std::string_view svgPath, std::string_view svgPathName, const RetroFuturaGUI::EnvironmentPlacement& placement)
{
    if(!_backdrop)
        return nullptr;

    RetroFuturaGUI::SvgImage* image { _backdrop->AddWidget<RetroFuturaGUI::SvgImage>(name, placement, svgPath, RetroFuturaGUI::SvgDrawMode::Mesh) };

    if(!image)
        return nullptr;

    image->SetPathFill(svgPathName, RetroFuturaGUI::SvgPathFill
    {
        ._FillType = RetroFuturaGUI::FillType::Solid,
        ._Colors = { _outlineColor },
        ._GradientDegree = 0.0f,
        ._GradientOffset = 0.0f,
        ._GradientAnimationSpeed = 0.0f,
        ._GradientRotationSpeed = 0.0f
    });
    return image;
}

void DemoApp::Y2KFuturismScene::flyHexagon(FlyingOutline& hexagon, const f32 seconds)
{
    if(!_backdrop)
        return;

    if(!hexagon._Widget)
        return;

    hexagon._Depth += _backdropSpeed * seconds;

    if(isHexagonOutOfView(hexagon._Center, hexagon._Depth))
        hexagon._Depth -= _backdropCycleLength; //behind the last one of its corner.

    _backdrop->SetPlacement(hexagon._Name, getOutlinePlacement(hexagon._Center, _hexagonSize, hexagon._Depth));
    hexagon._Widget->SetOpacity(getOutlineOpacity(hexagon._Depth, _hexagonOpacity));
}

void DemoApp::Y2KFuturismScene::flyFrame(FlyingOutline& frame, const f32 seconds)
{
    if(!_backdrop)
        return;

    if(!frame._Widget)
        return;

    frame._Depth += _backdropSpeed * seconds;

    if(isFrameOutOfView(frame._Depth))
        frame._Depth -= _backdropCycleLength; //behind the last frame.

    _backdrop->SetPlacement(frame._Name, getOutlinePlacement(frame._Center, getFrameSize(), frame._Depth));
    frame._Widget->SetOpacity(getOutlineOpacity(frame._Depth, _frameOpacity));
}

bool DemoApp::Y2KFuturismScene::isHexagonOutOfView(const glm::vec2& corner, const f32 depth) const
{
    const f32 eyeDistance { getEyeDistance() };

    if(0.0f >= eyeDistance)
        return false;

    if(_backdropNearPlane * eyeDistance <= depth)
        return true;

    const f32 magnification { eyeDistance / (eyeDistance - depth) };
    const glm::vec2 innerEdge { (glm::abs(corner) - _hexagonSize * 0.5f) * magnification }; //the edge toward the view's center.
    return glm::any(glm::greaterThan(innerEdge, getViewHalfSize()));
}

bool DemoApp::Y2KFuturismScene::isFrameOutOfView(const f32 depth) const
{
    const f32 eyeDistance { getEyeDistance() };

    if(0.0f >= eyeDistance)
        return false;

    if(_backdropNearPlane * eyeDistance <= depth)
        return true;

    //The view's corner has to lie inside the line's inner edge, the corner's rounding included.
    const f32 magnification { eyeDistance / (eyeDistance - depth) };
    const f32 lineWidth { getFrameLineWidth() };
    const glm::vec2 innerHalfSize { (getFrameSize() * 0.5f - lineWidth) * magnification };
    const f32 innerRadius { (getFrameCornerRadius() - lineWidth) * magnification };
    const glm::vec2 viewHalfSize { getViewHalfSize() };

    if(glm::any(glm::greaterThan(viewHalfSize, innerHalfSize)))
        return false;

    const glm::vec2 pastRoundingCenter { glm::max(viewHalfSize - (innerHalfSize - glm::vec2(innerRadius)), glm::vec2(0.0f)) };
    return innerRadius >= glm::length(pastRoundingCenter);
}

f32 DemoApp::Y2KFuturismScene::getEyeDistance() const
{
    if(!_backdrop)
        return 0.0f;

    const f32 scale { _backdrop->GetScale() };

    if(0.0f >= scale)
        return 0.0f;

    return _backdrop->GetPerspective() / scale;
}

glm::vec2 DemoApp::Y2KFuturismScene::getViewHalfSize() const
{
    if(!_backdrop)
        return glm::vec2(0.0f);

    const f32 scale { _backdrop->GetScale() };

    if(0.0f >= scale)
        return glm::vec2(0.0f);

    return glm::vec2(_backdrop->GetSize()) * 0.5f / scale;
}

glm::vec2 DemoApp::Y2KFuturismScene::getFrameSize() const
{
    if(!_backdrop)
        return glm::vec2(0.0f);

    return 2.0f * glm::vec2(_backdrop->GetExtent());
}

f32 DemoApp::Y2KFuturismScene::getFrameCornerRadius() const
{
    return _frameCornerShare * getFrameSize().x;
}

f32 DemoApp::Y2KFuturismScene::getFrameLineWidth() const
{
    return _frameLineShare * getFrameSize().x;
}

RetroFuturaGUI::EnvironmentPlacement DemoApp::Y2KFuturismScene::getOutlinePlacement(const glm::vec2& center, const glm::vec2& size, const f32 depth)
{
    return RetroFuturaGUI::EnvironmentPlacement
    {
        ._Position = glm::vec3(center, depth),
        ._Size = glm::vec3(size, 0.0f),
        ._Rotation = glm::vec3(0.0f)
    };
}

f32 DemoApp::Y2KFuturismScene::getOutlineOpacity(const f32 depth, const f32 fullOpacity)
{
    const f32 farEnd { _backdropFrontDepth - _backdropCycleLength };
    return fullOpacity * glm::clamp((depth - farEnd) / _backdropFadeLength, 0.0f, 1.0f);
}

void DemoApp::Y2KFuturismScene::showSamples()
{
    if(!_speed)
        return;

    _speed->SetData(0, std::span<const f32>(_speedSamples), false);
}