#include "ControllerScene.hpp"
#include "Math.hpp"
#include <algorithm>
#include <cmath>
#include <format>
#include <optional>
#include <print>
#include <span>
#include <string>
#include <string_view>

namespace
{
    using PlatformBridge::ControllerAxis;
    using PlatformBridge::ControllerButton;

    constexpr uSize AxisCount { static_cast<uSize>(ControllerAxis::Count) };

    //In ControllerAxis' order
    constexpr std::array<std::string_view, AxisCount> AxisNames
    {
        "Left stick X",
        "Left stick Y",
        "Right stick X",
        "Right stick Y",
        "Left trigger",
        "Right trigger"
    };

    constexpr std::array<std::string_view, 6> KindNames { "Unknown", "Xbox", "PlayStation", "Nintendo", "Wii Remote", "GameCube" }; //in ControllerKind's order.
    constexpr std::array<std::string_view, 6> BatteryNames { "Unknown", "Wired", "Empty", "Low", "Medium", "Full" }; //in ControllerBattery's order

    constexpr std::array LineColors //a stick's X, then Y, then a Wii Remote's Z.
    {
        RetroFuturaGUI::Vector4(0.36f, 0.88f, 1.0f, 1.0f),
        RetroFuturaGUI::Vector4(1.0f, 0.42f, 0.62f, 1.0f),
        RetroFuturaGUI::Vector4(1.0f, 0.82f, 0.29f, 1.0f)
    };

    constexpr std::array<std::string_view, 4> DotNames { "Dot0", "Dot1", "Dot2", "Dot3" }; //the InfraredView's cubes, one per dot
    constexpr f32
        DotSize { 0.04f }, //of a dot whose size the camera doesn't report, in the InfraredView's units
        DotGrowth { 0.08f }, //added for a dot of the largest size
        InfraredViewHeight { 0.75f }; //half the InfraredView's height. The camera's view is 4:3

    //The WiiSpace counts millimetres: x right, y up and z out of the screen, the sensor bar's centre at 0. Every axis spans
    //the same length, so the Wii Remote keeps its shape
    constexpr f32
        WiiSpaceHalfSize { 800.0f }, //mm from the box's middle to each side
        WiiSpaceDepthStart { -100.0f }, //mm, the box's back. It reaches 1.5 m toward the Wii Remote
        SensorBarWidth { 200.0f }, //mm between the centres of the bar's two LED groups
        CameraFieldOfView { 0.7156f }, //radians across the camera's view, 41 degrees
        CameraAspect { 0.75f }; //the view's height to its width
    constexpr RetroFuturaGUI::Vector3
        WiiRemoteHalfSize { 18.0f, 15.5f, 74.0f }, //mm: half its width, thickness and length. It lies along z, pointing at the bar
        SensorBarHalfSize { 115.0f, 10.0f, 10.0f };

    constexpr uSize FirstAxisDetail { 6 }; //the Details' place of the first axis, after the count and the five about the controller
    constexpr f32
        DeadZone { 0.15f }, //of a stick's or trigger's travel, which moves nothing, so a resting stick doesn't drift
        CubeSize { 0.25f },
        CubeReach { 1.0f - CubeSize }, //the cube stays inside the room
        MoveSpeed { 0.8f }, //environment units per second
        TurnSpeed { 120.0f },
        ZoomSpeed { 3.0f },
        MinimumCameraDistance { 1.5f },
        MaximumCameraDistance { 10.0f },
        MaximumCameraRotationX { 80.0f };

    /// @brief value with the dead zone taken off, rescaled so it still reaches 1
    f32 beyondDeadZone(const f32 value)
    {
        const f32 size { std::abs(value) };

        if(DeadZone >= size)
            return 0.0f;

        return std::copysign((size - DeadZone) / (1.0f - DeadZone), value);
    }

    bool isDown(const PlatformBridge::Controller& controller, const ControllerButton button)
    {
        return 0 != (controller._Buttons & (1u << static_cast<u32>(button)));
    }

    f32 axisOf(const PlatformBridge::Controller& controller, const ControllerAxis axis)
    {
        return controller._Axes[static_cast<uSize>(axis)];
    }
}

DemoApp::ControllerScene::~ControllerScene()
{
    PlatformBridge::Controllers::SetRumble(_controllerId, {});
    PlatformBridge::Controllers::SetRumble(_wiiRemoteId, {});

//#if defined(DEMOAPP_RUMBLE_READBACK)
//    if(0 != _readbackPid)
//        RumbleReadback::Stop(_readbackPid);
//#endif
}

void DemoApp::ControllerScene::SetUp()
{
    for(std::vector<f32>& history : _stickHistories)
        history.assign(HistoryCount, 0.0f);

    for(std::vector<f32>& history : _gameCubeStickHistories)
        history.assign(HistoryCount, 0.0f);

    for(std::vector<f32>& history : _accelerationHistories)
        history.assign(HistoryCount, 0.0f);

    for(std::vector<f32>& history : _turningHistories)
        history.assign(HistoryCount, 0.0f);

    if(_cameraView && _room)
        _cameraView->SetWorld(_room.Get());

    if(_room)
        _room->ShowDebugBox(true); //the room's edges, so both views show where the cube is in it

    for(RetroFuturaGUI::LineDiagram* graph : { _leftStickGraph.Get(), _rightStickGraph.Get(), _controlStickGraph.Get(), _cStickGraph.Get() })
    {
        if(!graph)
            continue;

        graph->SetLineColor(0, LineColors[0]);
        graph->SetLineColor(1, LineColors[1]);
        graph->SetLabel(0, "X");
        graph->SetLabel(1, "Y");
    }

    for(RetroFuturaGUI::LineDiagram* graph : { _accelerationGraph.Get(), _turningGraph.Get() })
    {
        if(!graph)
            continue;

        graph->SetLineColor(0, LineColors[0]);
        graph->SetLineColor(1, LineColors[1]);
        graph->SetLineColor(2, LineColors[2]);
        graph->SetLabel(0, "X");
        graph->SetLabel(1, "Y");
        graph->SetLabel(2, "Z");
    }

    //The camera's view flat, its frame drawn, and no dot until one is seen
    if(_infraredView)
    {
        _infraredView->SetOrthographic();
        _infraredView->ShowDebugBox(true);

        for(const std::string_view dotName : DotNames)
            _infraredView->ShowWidget(dotName, false);
    }

    //The WiiSpace in millimetres, the bar at its centre, and no Wii Remote until the dots first show where it is
    _wiiRemotePath.assign(WiiRemotePathCount, RetroFuturaGUI::Vector3(0.0f));

    if(_wiiSpace)
    {
        _wiiSpace->SetAxisRange(RetroFuturaGUI::GraphAxis::X, -WiiSpaceHalfSize, WiiSpaceHalfSize, false);
        _wiiSpace->SetAxisRange(RetroFuturaGUI::GraphAxis::Y, -WiiSpaceHalfSize, WiiSpaceHalfSize, false);
        _wiiSpace->SetAxisRange(RetroFuturaGUI::GraphAxis::Z, WiiSpaceDepthStart, WiiSpaceDepthStart + 2.0f * WiiSpaceHalfSize, false);
        _wiiSpace->SetPlacement("SensorBar", RetroFuturaGUI::EnvironmentPlacement { ._Position = RetroFuturaGUI::Vector3(0.0f), ._Size = SensorBarHalfSize / WiiSpaceHalfSize, ._Rotation = RetroFuturaGUI::Vector3(0.0f) });
        _wiiSpace->ShowWidget("WiiRemoteBox", false);
    }

    if(_wiiPath)
        _wiiPath->SetLineColor(0, LineColors[2]);

    //The markup's texts. The buttons' names, and the details as they read without a controller
    _buttonNames = itemsOf(_buttons.Get());
    _detailsWithoutController = itemsOf(_details.Get());
    _wiiRemoteButtonNames = itemsOf(_wiiRemoteButtons.Get());
    _wiiRemoteDetailsWithoutController = itemsOf(_wiiRemoteDetails.Get());
    _gameCubeButtonNames = itemsOf(_gameCubeButtons.Get());
    _gameCubeDetailsWithoutController = itemsOf(_gameCubeDetails.Get());

    for(RetroFuturaGUI::Slider* slider : { _lowRumbleSlider.Get(), _highRumbleSlider.Get() })
    {
        if(!slider)
            continue;

        slider->Connect_OnValueChanged([this]() { applyRumble(); }, false);
    }

    if(_wiiRumbleCheck._Box)
        _wiiRumbleCheck._Box->Connect_OnValueChanged([this]() { applyWiiRumble(); }, false);

/*
#if defined(DEMOAPP_RUMBLE_READBACK)
    if(_readButton)
        _readButton->Connect_OnClick([this]() { startReadback(); }, false);

    if(_stopButton)
        _stopButton->Connect_OnClick([this]() { stopReadback(); }, false);
#else
    //The readback isn't built into this app, so the controls would do nothing. Say so and turn them off
    if(_readbackTitle)
        _readbackTitle->GetText().SetString("Rumble readback off (build with DEMOAPP_RUMBLE_READBACK)", false);

    if(_readbackStatus)
        _readbackStatus->GetText().SetString("Not built", false);

    for(RetroFuturaGUI::IWidget* widget : { static_cast<RetroFuturaGUI::IWidget*>(_pidBox.Get()), static_cast<RetroFuturaGUI::IWidget*>(_readButton.Get()), static_cast<RetroFuturaGUI::IWidget*>(_stopButton.Get()) })
    {
        if(widget)
            widget->SetEnabled(false, false);
    }
#endif
*/

    placeCubeAndCamera();
    _lastTick = std::chrono::steady_clock::now();
    Tick();
}

void DemoApp::ControllerScene::Tick()
{
    const std::chrono::steady_clock::time_point now { std::chrono::steady_clock::now() };
    const f32 seconds { std::min(std::chrono::duration<f32>(now - _lastTick).count(), 0.25f) }; //a stalled frame doesn't throw the cube away
    _lastTick = now;

    followConnections();
    const PlatformBridge::Controller* controller { PlatformBridge::Controllers::GetController(_controllerId) };

    if(controller)
    {
        printButtonChanges(_buttonNames, controller->_Buttons, controller->_PreviousButtons);
        moveCubeAndCamera(*controller, seconds);
    }

    if(_leftTriggerBar)
        _leftTriggerBar->SetValue<f32>(controller ? axisOf(*controller, ControllerAxis::LeftTrigger) : 0.0f, false);

    if(_rightTriggerBar)
        _rightTriggerBar->SetValue<f32>(controller ? axisOf(*controller, ControllerAxis::RightTrigger) : 0.0f, false);

    streamSticks(controller);
    showButtons(controller);
    showDetails(controller);

    followWiiRemote();
    const PlatformBridge::WiiRemote* wiiRemote { PlatformBridge::Controllers::GetWiiRemote(_wiiRemoteId) };

    if(wiiRemote)
        printButtonChanges(_wiiRemoteButtonNames, wiiRemote->_Buttons, wiiRemote->_PreviousButtons);

    streamWiiRemote(wiiRemote);
    showInfraredDots(wiiRemote);
    trackWiiRemote(wiiRemote);
    markHeldButtons(_wiiRemoteButtons.Get(), _wiiRemoteButtonNames, wiiRemote ? wiiRemote->_Buttons : 0);
    showWiiRemoteDetails(PlatformBridge::Controllers::GetController(_wiiRemoteId), wiiRemote);

    followGameCubeController();
    showGameCubeController(PlatformBridge::Controllers::GetController(_gameCubeControllerId), PlatformBridge::Controllers::GetGameCubeController(_gameCubeControllerId));

//#if defined(DEMOAPP_RUMBLE_READBACK)
//    updateReadback();
//#endif
}

void DemoApp::ControllerScene::followConnections()
{
    const std::vector<PlatformBridge::Controller>& controllers { PlatformBridge::Controllers::GetControllers() };

    if(controllers.size() != _controllerCount)
    {
        std::println("ControllerScene: {} controller(s) connected", controllers.size());
        _controllerCount = controllers.size();
    }

    if(PlatformBridge::Controllers::GetController(_controllerId))
        return;

    //Wii Remotes and GameCube controllers have the other page, since their buttons aren't ControllerButtons.
    const auto gamepad { std::ranges::find_if(controllers, [](const PlatformBridge::Controller& controller)
    {
        return PlatformBridge::ControllerKind::WiiRemote != controller._Kind && PlatformBridge::ControllerKind::GameCube != controller._Kind;
    }) };
    const bool hasGamepad { controllers.end() != gamepad };
    _controllerId = hasGamepad ? gamepad->_Id : 0;

    if(_statusLabel)
        _statusLabel->GetText().SetString(hasGamepad ? std::format("Showing {}", gamepad->_Name) : "No controller connected", false);

    if(!hasGamepad)
        return;

    std::println("ControllerScene: showing {} ({:04X}:{:04X})", gamepad->_Name, gamepad->_VendorId, gamepad->_ProductId);

    //A controller connected anew starts still, whatever the sliders say. Moving one sets it
    if(_lowRumbleSlider)
        _lowRumbleSlider->SetValue<f32>(0.0f, false);

    if(_highRumbleSlider)
        _highRumbleSlider->SetValue<f32>(0.0f, false);
}

void DemoApp::ControllerScene::printButtonChanges(const std::vector<std::string>& buttonNames, const u32 buttons, const u32 previousButtons)
{
    const u32 changed { buttons ^ previousButtons };

    if(0 == changed)
        return;

    for(uSize index { 0 }; buttonNames.size() > index; ++index)
    {
        const u32 bit { 1u << static_cast<u32>(index) };

        if(0 == (changed & bit))
            continue;

        std::println("ControllerScene: {} {}", buttonNames[index], 0 != (buttons & bit) ? "pressed" : "released");
    }
}

std::vector<std::string> DemoApp::ControllerScene::itemsOf(const RetroFuturaGUI::StringList* list)
{
    std::vector<std::string> items {};

    if(!list)
        return items;

    for(uSize index { 0 }; list->GetItemCount() > index; ++index)
        items.emplace_back(list->GetItem(index));

    return items;
}

void DemoApp::ControllerScene::addToHistory(std::vector<f32>& history, const f32 value)
{
    std::shift_left(history.begin(), history.end(), 1);
    history.back() = value;
}

void DemoApp::ControllerScene::markHeldButtons(RetroFuturaGUI::StringList* list, const std::vector<std::string>& buttonNames, const u32 buttons)
{
    if(!list)
        return;

    for(uSize index { 0 }; buttonNames.size() > index; ++index)
    {
        if(0 != (buttons & (1u << static_cast<u32>(index))))
            list->SetItem(index, "{}  X", buttonNames[index]);
        else
            list->SetItem(index, "{}", buttonNames[index]);
    }
}

void DemoApp::ControllerScene::streamSticks(const PlatformBridge::Controller* controller)
{
    constexpr std::array<ControllerAxis, 4> StickAxes { ControllerAxis::LeftStickX, ControllerAxis::LeftStickY, ControllerAxis::RightStickX, ControllerAxis::RightStickY };

    for(uSize index { 0 }; _stickHistories.size() > index; ++index)
        addToHistory(_stickHistories[index], controller ? axisOf(*controller, StickAxes[index]) : 0.0f);

    if(_leftStickGraph)
    {
        _leftStickGraph->SetData<f32>(0, std::span<const f32>(_stickHistories[0]), false);
        _leftStickGraph->SetData<f32>(1, std::span<const f32>(_stickHistories[1]), false);
    }

    if(_rightStickGraph)
    {
        _rightStickGraph->SetData<f32>(0, std::span<const f32>(_stickHistories[2]), false);
        _rightStickGraph->SetData<f32>(1, std::span<const f32>(_stickHistories[3]), false);
    }
}

void DemoApp::ControllerScene::moveCubeAndCamera(const PlatformBridge::Controller& controller, const f32 seconds)
{
    if(PlatformBridge::ControllerButtonState::Pressed == PlatformBridge::Controllers::GetButtonState(controller._Id, ControllerButton::South))
    {
        _cubePosition = RetroFuturaGUI::Vector3(0.0f);
        _cubeRotation = RetroFuturaGUI::Vector3(0.0f);
        _cameraRotationY = StartingCameraRotationY;
        _cameraRotationX = StartingCameraRotationX;
        _cameraDistance = StartingCameraDistance;
        placeCubeAndCamera();
        return;
    }

    const f32
        depth { (isDown(controller, ControllerButton::LeftShoulder) ? 1.0f : 0.0f) - (isDown(controller, ControllerButton::RightShoulder) ? 1.0f : 0.0f) },
        turnY { (isDown(controller, ControllerButton::DirectionalPadRight) ? 1.0f : 0.0f) - (isDown(controller, ControllerButton::DirectionalPadLeft) ? 1.0f : 0.0f) },
        turnX { (isDown(controller, ControllerButton::DirectionalPadDown) ? 1.0f : 0.0f) - (isDown(controller, ControllerButton::DirectionalPadUp) ? 1.0f : 0.0f) },
        zoom { beyondDeadZone(axisOf(controller, ControllerAxis::LeftTrigger)) - beyondDeadZone(axisOf(controller, ControllerAxis::RightTrigger)) };

    const RetroFuturaGUI::Vector3 move { beyondDeadZone(axisOf(controller, ControllerAxis::LeftStickX)), beyondDeadZone(axisOf(controller, ControllerAxis::LeftStickY)), depth };
    _cubePosition = RetroFuturaGUI::Vector3::Clamp(_cubePosition + move * MoveSpeed * seconds, RetroFuturaGUI::Vector3(-CubeReach), RetroFuturaGUI::Vector3(CubeReach));
    _cubeRotation += RetroFuturaGUI::Vector3(turnX, turnY, 0.0f) * TurnSpeed * seconds;

    _cameraRotationY += beyondDeadZone(axisOf(controller, ControllerAxis::RightStickX)) * TurnSpeed * seconds;
    _cameraRotationX = std::clamp(_cameraRotationX + beyondDeadZone(axisOf(controller, ControllerAxis::RightStickY)) * TurnSpeed * seconds, -MaximumCameraRotationX, MaximumCameraRotationX);
    _cameraDistance = std::clamp(_cameraDistance + zoom * ZoomSpeed * seconds, MinimumCameraDistance, MaximumCameraDistance);
    placeCubeAndCamera();
}

void DemoApp::ControllerScene::placeCubeAndCamera()
{
    if(_room)
        _room->SetPlacement("Cube", RetroFuturaGUI::EnvironmentPlacement { ._Position = _cubePosition, ._Size = RetroFuturaGUI::Vector3(CubeSize), ._Rotation = _cubeRotation });

    if(!_cameraView)
        return;

    const f32
        rotationY { RetroFuturaGUI::Math::DegreesToRadians(_cameraRotationY) },
        rotationX { RetroFuturaGUI::Math::DegreesToRadians(_cameraRotationX) };
    const RetroFuturaGUI::Vector3 eye { _cubePosition + RetroFuturaGUI::Vector3(std::cos(rotationX) * std::sin(rotationY), std::sin(rotationX), std::cos(rotationX) * std::cos(rotationY)) * _cameraDistance };
    _cameraView->SetCamera(eye, _cubePosition, RetroFuturaGUI::Vector3(0.0f, 1.0f, 0.0f));
}

void DemoApp::ControllerScene::showButtons(const PlatformBridge::Controller* controller)
{
    markHeldButtons(_buttons.Get(), _buttonNames, controller ? controller->_Buttons : 0);
}

void DemoApp::ControllerScene::showDetails(const PlatformBridge::Controller* controller)
{
    if(!_details)
        return;

    _details->SetItem(0, "Connected controllers: {}", _controllerCount);

    if(!controller)
    {
        for(uSize index { 1 }; _detailsWithoutController.size() > index; ++index)
            _details->SetItem(index, "{}", _detailsWithoutController[index]);

        return;
    }

    const bool canRumble { PlatformBridge::ControllerFeatures::None != (controller->_Features & PlatformBridge::ControllerFeatures::Rumble) };
    _details->SetItem(1, "Name: {}", controller->_Name);
    _details->SetItem(2, "Vendor and product: {:04X}:{:04X}", controller->_VendorId, controller->_ProductId);
    _details->SetItem(3, "Kind: {}", KindNames[static_cast<uSize>(controller->_Kind)]);

    if(0 == controller->_PlayerNumber)
        _details->SetItem(4, "Player: none");
    else
        _details->SetItem(4, "Player: {}", controller->_PlayerNumber);

    _details->SetItem(5, "Battery: {}", BatteryNames[static_cast<uSize>(controller->_Battery)]);

    for(uSize index { 0 }; AxisCount > index; ++index)
        _details->SetItem(FirstAxisDetail + index, "{}: {:+.3f}", AxisNames[index], controller->_Axes[index]);

    _details->SetItem(FirstAxisDetail + AxisCount, "Rumble: {}", canRumble ? "yes" : "no");
    _details->SetItem(FirstAxisDetail + AxisCount + 1, "Low-frequency rumble: {:.3f}", controller->_Rumble._LowFrequency);
    _details->SetItem(FirstAxisDetail + AxisCount + 2, "High-frequency rumble: {:.3f}", controller->_Rumble._HighFrequency);
}

void DemoApp::ControllerScene::applyRumble()
{
    if(!_lowRumbleSlider)
        return;

    if(!_highRumbleSlider)
        return;

    PlatformBridge::Controllers::SetRumble(_controllerId, PlatformBridge::ControllerRumble
    {
        ._LowFrequency = _lowRumbleSlider->GetValue<f32>(),
        ._HighFrequency = _highRumbleSlider->GetValue<f32>()
    });
}

void DemoApp::ControllerScene::followWiiRemote()
{
    if(PlatformBridge::Controllers::GetWiiRemote(_wiiRemoteId))
        return;

    const std::vector<PlatformBridge::Controller>& controllers { PlatformBridge::Controllers::GetControllers() };
    const auto wiiRemote { std::ranges::find(controllers, PlatformBridge::ControllerKind::WiiRemote, &PlatformBridge::Controller::_Kind) };
    const bool hasWiiRemote { controllers.end() != wiiRemote };
    _wiiRemoteId = hasWiiRemote ? wiiRemote->_Id : 0;

    if(_wiiRemoteStatusLabel)
        _wiiRemoteStatusLabel->GetText().SetString(hasWiiRemote ? std::format("Showing {}", wiiRemote->_Name) : "No Wii Remote connected", false);

    //A Wii Remote connected anew starts still, whatever the check box says. Checking it sets it
    if(_wiiRumbleCheck._Box)
        _wiiRumbleCheck._Box->SetValue(false, false);

    if(!hasWiiRemote)
        return;

    std::println("ControllerScene: showing {} ({:04X}:{:04X})", wiiRemote->_Name, wiiRemote->_VendorId, wiiRemote->_ProductId);
}

void DemoApp::ControllerScene::streamWiiRemote(const PlatformBridge::WiiRemote* wiiRemote)
{
    const PlatformBridge::WiiRemoteVector
        acceleration { wiiRemote ? wiiRemote->_Acceleration : PlatformBridge::WiiRemoteVector {} },
        turning { wiiRemote ? wiiRemote->_AngularVelocity : PlatformBridge::WiiRemoteVector {} };

    addToHistory(_accelerationHistories[0], acceleration._X);
    addToHistory(_accelerationHistories[1], acceleration._Y);
    addToHistory(_accelerationHistories[2], acceleration._Z);
    addToHistory(_turningHistories[0], turning._X);
    addToHistory(_turningHistories[1], turning._Y);
    addToHistory(_turningHistories[2], turning._Z);

    for(uSize index { 0 }; 3 > index; ++index)
    {
        if(_accelerationGraph)
            _accelerationGraph->SetData<f32>(index, std::span<const f32>(_accelerationHistories[index]), false);

        if(_turningGraph)
            _turningGraph->SetData<f32>(index, std::span<const f32>(_turningHistories[index]), false);
    }
}

void DemoApp::ControllerScene::showInfraredDots(const PlatformBridge::WiiRemote* wiiRemote)
{
    if(!_infraredView)
        return;

    for(uSize index { 0 }; DotNames.size() > index; ++index)
    {
        const bool isSeen { wiiRemote && wiiRemote->_InfraredDots[index]._IsSeen };
        _infraredView->ShowWidget(DotNames[index], isSeen);

        if(!isSeen)
            continue;

        //The camera's view spans the InfraredView from -1 to 1 across and from -0.75 to 0.75 up
        const PlatformBridge::WiiRemoteInfraredDot& dot { wiiRemote->_InfraredDots[index] };
        _infraredView->SetPlacement(DotNames[index], RetroFuturaGUI::EnvironmentPlacement
        {
            ._Position = RetroFuturaGUI::Vector3(dot._X * 2.0f - 1.0f, (dot._Y * 2.0f - 1.0f) * InfraredViewHeight, 0.0f),
            ._Size = RetroFuturaGUI::Vector3(DotSize + dot._Size * DotGrowth),
            ._Rotation = RetroFuturaGUI::Vector3(0.0f)
        });
    }
}

void DemoApp::ControllerScene::showWiiRemoteDetails(const PlatformBridge::Controller* controller, const PlatformBridge::WiiRemote* wiiRemote)
{
    if(!_wiiRemoteDetails)
        return;

    const auto& controllers { PlatformBridge::Controllers::GetControllers() };
    _wiiRemoteDetails->SetItem(0, "Wii Remotes connected: {}", std::ranges::count(controllers, PlatformBridge::ControllerKind::WiiRemote, &PlatformBridge::Controller::_Kind));

    if(!controller || !wiiRemote)
    {
        for(uSize index { 1 }; _wiiRemoteDetailsWithoutController.size() > index; ++index)
            _wiiRemoteDetails->SetItem(index, "{}", _wiiRemoteDetailsWithoutController[index]);

        return;
    }

    const PlatformBridge::WiiRemoteVector& acceleration { wiiRemote->_Acceleration };
    const PlatformBridge::WiiRemoteVector& turning { wiiRemote->_AngularVelocity };
    const PlatformBridge::WiiRemoteVector& turned { wiiRemote->_Turned };
    _wiiRemoteDetails->SetItem(1, "Name: {} ({:04X}:{:04X})", controller->_Name, controller->_VendorId, controller->_ProductId);
    _wiiRemoteDetails->SetItem(2, "Player: {}", controller->_PlayerNumber);
    _wiiRemoteDetails->SetItem(3, "Battery: {}", BatteryNames[static_cast<uSize>(controller->_Battery)]);
    _wiiRemoteDetails->SetItem(4, "MotionPlus: {}", wiiRemote->_HasMotionPlus ? "yes" : "no");
    _wiiRemoteDetails->SetItem(5, "Acceleration: {:+.2f} {:+.2f} {:+.2f}", acceleration._X, acceleration._Y, acceleration._Z);
    _wiiRemoteDetails->SetItem(6, "Turning: {:+.1f} {:+.1f} {:+.1f}", turning._X, turning._Y, turning._Z);
    _wiiRemoteDetails->SetItem(7, "Turned since the frame before: {:+.2f} {:+.2f} {:+.2f}", turned._X, turned._Y, turned._Z);

    for(uSize index { 0 }; wiiRemote->_InfraredDots.size() > index; ++index)
    {
        const PlatformBridge::WiiRemoteInfraredDot& dot { wiiRemote->_InfraredDots[index] };

        if(dot._IsSeen)
            _wiiRemoteDetails->SetItem(8 + index, "Dot {}: {:.3f} {:.3f}, size {:.2f}", index + 1, dot._X, dot._Y, dot._Size);
        else
            _wiiRemoteDetails->SetItem(8 + index, "Dot {}: not seen", index + 1);
    }

    if(_isWiiRemoteTracked)
        _wiiRemoteDetails->SetItem(12, "Position: {:+.0f} {:+.0f} {:+.0f} mm, {:.0f} mm away", _wiiRemotePosition._X, _wiiRemotePosition._Y, _wiiRemotePosition._Z, _wiiRemotePosition.GetLength());
    else
        _wiiRemoteDetails->SetItem(12, "Position: the sensor bar isn't seen");

    const RetroFuturaGUI::Vector3 facing { RetroFuturaGUI::Math::RadiansToDegrees(_wiiRemoteFacing) };
    _wiiRemoteDetails->SetItem(13, "Facing: yaw {:+.0f}, pitch {:+.0f}, roll {:+.0f} degrees", facing._X, facing._Y, facing._Z);
}

void DemoApp::ControllerScene::applyWiiRumble()
{
    if(!_wiiRumbleCheck._Box)
        return;

    const f32 strength { _wiiRumbleCheck._Box->GetValue() ? 1.0f : 0.0f };
    PlatformBridge::Controllers::SetRumble(_wiiRemoteId, PlatformBridge::ControllerRumble { ._LowFrequency = strength, ._HighFrequency = strength });
}

void DemoApp::ControllerScene::trackWiiRemote(const PlatformBridge::WiiRemote* wiiRemote)
{
    _isWiiRemoteTracked = false;

    if(!wiiRemote)
        return;

    if(!_wiiSpace)
        return;

    if(PlatformBridge::ControllerButtonState::Pressed == PlatformBridge::Controllers::GetWiiRemoteButtonState(_wiiRemoteId, PlatformBridge::WiiRemoteButton::A))
    {
        _wiiRemoteFacing._X = 0.0f;
        _hasWiiRemotePath = false;
    }

    //Pitch and roll from gravity, which the accelerometer reads as up. Yaw added up from the MotionPlus, 0 when facing the bar at the start or the last A
    const PlatformBridge::WiiRemoteVector& up { wiiRemote->_Acceleration };
    _wiiRemoteFacing = RetroFuturaGUI::Vector3
    (
        _wiiRemoteFacing._X + RetroFuturaGUI::Math::DegreesToRadians(wiiRemote->_Turned._Z),
        std::atan2(up._Y, std::hypot(up._X, up._Z)),
        std::atan2(-up._X, up._Z)
    );

    //The first two dots the camera sees, as angles right and up of where the Wii Remote points
    std::array<RetroFuturaGUI::Vector2, 2> dots {};
    uSize dotCount { 0 };

    for(const PlatformBridge::WiiRemoteInfraredDot& dot : wiiRemote->_InfraredDots)
    {
        if(!dot._IsSeen || dots.size() <= dotCount)
            continue;

        dots[dotCount++] = RetroFuturaGUI::Vector2((dot._X - 0.5f) * CameraFieldOfView, (dot._Y - 0.5f) * CameraFieldOfView * CameraAspect);
    }

    _isWiiRemoteTracked = dots.size() == dotCount;

    if(_isWiiRemoteTracked)
    {
        //The bar is level, so the line between the dots shows how far the Wii Remote is rolled. Their middle, turned back by that, is the bar's bearing as from a Wii Remote held level
        RetroFuturaGUI::Vector2 between { dots[1] - dots[0] };

        if(0.0f > between._X)
            between = -between;

        const f32
            dotRoll { std::atan2(between._Y, between._X) },
            distance { 0.5f * SensorBarWidth / std::tan(0.5f * between.GetLength()) }; //the dots' spread is the bar's width seen from there
        const RetroFuturaGUI::Vector2 middle { 0.5f * (dots[0] + dots[1]) };
        const f32
            bearing { std::cos(-dotRoll) * middle._X - std::sin(-dotRoll) * middle._Y - _wiiRemoteFacing._X }, //a Wii Remote turned left sees the bar further right
            elevation { std::sin(-dotRoll) * middle._X + std::cos(-dotRoll) * middle._Y + _wiiRemoteFacing._Y }; //one tipped up sees it lower

        //The bar seen right of the middle means the Wii Remote is left of it
        _wiiRemotePosition = distance * RetroFuturaGUI::Vector3(-std::sin(bearing) * std::cos(elevation), -std::sin(elevation), std::cos(bearing) * std::cos(elevation));

        if(!_hasWiiRemotePath)
        {
            std::ranges::fill(_wiiRemotePath, _wiiRemotePosition); //starts where it is, not at the bar
            _hasWiiRemotePath = true;

            if(_wiiPath)
                _wiiPath->SetData(0, std::span<const RetroFuturaGUI::Vector3>(_wiiRemotePath));
        }
        else
        {
            std::shift_left(_wiiRemotePath.begin(), _wiiRemotePath.end(), 1);
            _wiiRemotePath.back() = _wiiRemotePosition;
        }
    }

    //It stays where the dots last showed it, still turning, until they show it again
    if(!_hasWiiRemotePath)
        return;

    _wiiSpace->ShowWidget("WiiRemoteBox", true);
    _wiiSpace->SetPlacement("WiiRemoteBox", RetroFuturaGUI::EnvironmentPlacement
    {
        ._Position = _wiiRemotePosition,
        ._Size = WiiRemoteHalfSize / WiiSpaceHalfSize,
        ._Rotation = placementRotation(_wiiRemoteFacing._X, _wiiRemoteFacing._Y, _wiiRemoteFacing._Z)
    });
}

RetroFuturaGUI::Vector3 DemoApp::ControllerScene::placementRotation(const f32 yaw, const f32 pitch, const f32 roll)
{
    //Turned left around up, then tipped up around its right side, then rolled around its length, which points at the bar
    //along -z. A placement turns in Z * Y * X order, so the same turn is read back that way
    const RetroFuturaGUI::Vector3 degrees { RetroFuturaGUI::Math::RadiansToDegrees(RetroFuturaGUI::Vector3(pitch, yaw, -roll)) };
    return (RetroFuturaGUI::Matrix4::Rotation(RetroFuturaGUI::Vector3(degrees._X, degrees._Y, 0.0f)) * RetroFuturaGUI::Matrix4::Rotation(RetroFuturaGUI::Vector3(0.0f, 0.0f, degrees._Z))).GetRotation();
}

void DemoApp::ControllerScene::followGameCubeController()
{
    if(PlatformBridge::Controllers::GetGameCubeController(_gameCubeControllerId))
        return;

    const std::vector<PlatformBridge::Controller>& controllers { PlatformBridge::Controllers::GetControllers() };
    const auto gameCubeController { std::ranges::find(controllers, PlatformBridge::ControllerKind::GameCube, &PlatformBridge::Controller::_Kind) };
    const bool hasGameCubeController { controllers.end() != gameCubeController };
    _gameCubeControllerId = hasGameCubeController ? gameCubeController->_Id : 0;

    if(_gameCubeStatusLabel)
        _gameCubeStatusLabel->GetText().SetString(hasGameCubeController ? std::format("Showing {}", gameCubeController->_Name) : "No GameCube controller connected", false);
}

void DemoApp::ControllerScene::showGameCubeController(const PlatformBridge::Controller* controller, const PlatformBridge::GameCubeController* gameCubeController)
{
    using PlatformBridge::GameCubeAxis;

    const auto axisValue = [gameCubeController](const GameCubeAxis axis)
    {
        return gameCubeController ? gameCubeController->_Axes[static_cast<uSize>(axis)] : 0.0f;
    };

    constexpr std::array<GameCubeAxis, 4> StickAxes { GameCubeAxis::StickX, GameCubeAxis::StickY, GameCubeAxis::CStickX, GameCubeAxis::CStickY };

    for(uSize index { 0 }; _gameCubeStickHistories.size() > index; ++index)
        addToHistory(_gameCubeStickHistories[index], axisValue(StickAxes[index]));

    if(_controlStickGraph)
    {
        _controlStickGraph->SetData<f32>(0, std::span<const f32>(_gameCubeStickHistories[0]), false);
        _controlStickGraph->SetData<f32>(1, std::span<const f32>(_gameCubeStickHistories[1]), false);
    }

    if(_cStickGraph)
    {
        _cStickGraph->SetData<f32>(0, std::span<const f32>(_gameCubeStickHistories[2]), false);
        _cStickGraph->SetData<f32>(1, std::span<const f32>(_gameCubeStickHistories[3]), false);
    }

    if(_gameCubeLBar)
        _gameCubeLBar->SetValue<f32>(axisValue(GameCubeAxis::L), false);

    if(_gameCubeRBar)
        _gameCubeRBar->SetValue<f32>(axisValue(GameCubeAxis::R), false);

    if(gameCubeController)
        printButtonChanges(_gameCubeButtonNames, gameCubeController->_Buttons, gameCubeController->_PreviousButtons);

    markHeldButtons(_gameCubeButtons.Get(), _gameCubeButtonNames, gameCubeController ? gameCubeController->_Buttons : 0);

    if(!_gameCubeDetails)
        return;

    if(!controller || !gameCubeController)
    {
        for(uSize index { 0 }; _gameCubeDetailsWithoutController.size() > index; ++index)
            _gameCubeDetails->SetItem(index, "{}", _gameCubeDetailsWithoutController[index]);

        return;
    }

    _gameCubeDetails->SetItem(0, "Name: {}", controller->_Name);
    _gameCubeDetails->SetItem(1, "Player: {}", controller->_PlayerNumber);
    _gameCubeDetails->SetItem(2, "Control stick X: {:+.3f}", axisValue(GameCubeAxis::StickX));
    _gameCubeDetails->SetItem(3, "Control stick Y: {:+.3f}", axisValue(GameCubeAxis::StickY));
    _gameCubeDetails->SetItem(4, "C-stick X: {:+.3f}", axisValue(GameCubeAxis::CStickX));
    _gameCubeDetails->SetItem(5, "C-stick Y: {:+.3f}", axisValue(GameCubeAxis::CStickY));
    _gameCubeDetails->SetItem(6, "L: {:.3f}", axisValue(GameCubeAxis::L));
    _gameCubeDetails->SetItem(7, "R: {:.3f}", axisValue(GameCubeAxis::R));
}

/*
#if defined(DEMOAPP_RUMBLE_READBACK)
void DemoApp::ControllerScene::startReadback()
{
    const u32 pid { _pidBox ? _pidBox->GetValue<u32>() : 0u };

    if(0 == pid)
    {
        if(_readbackStatus)
            _readbackStatus->GetText().SetString("Enter a process id", false);

        return;
    }

    if(pid == _readbackPid && RumbleReadback::IsActive(pid))
        return;

    if(RumbleReadback::Start(pid))
    {
        _readbackPid = pid;
        std::println("ControllerScene: reading the rumble of process {}", pid);

        if(_readbackStatus)
            _readbackStatus->GetText().SetString(std::format("Reading PID {}", pid), false);
    }
    else
    {
        _readbackPid = 0;
        std::println("ControllerScene: couldn't read the rumble of process {}", pid);

        if(_readbackStatus)
            _readbackStatus->GetText().SetString(std::format("Couldn't read PID {} - process, helpers or rights", pid), false);
    }
}

void DemoApp::ControllerScene::stopReadback()
{
    if(0 != _readbackPid)
        RumbleReadback::Stop(_readbackPid);

    _readbackPid = 0;

    if(_readbackStatus)
        _readbackStatus->GetText().SetString("Not reading", false);

    if(_readbackSlots)
        _readbackSlots->GetText().SetString("", false);
}

void DemoApp::ControllerScene::updateReadback()
{
    if(0 == _readbackPid)
        return;

    if(!_readbackSlots)
        return;

    //The four XInput player slots the read program may have sent rumble to.
    std::string line {};

    for(u32 slot = 0; 4 > slot; ++slot)
    {
        const std::optional<RumbleReadback::Rumble> rumble { RumbleReadback::GetRumble(_readbackPid, slot) };

        line += rumble
            ? std::format("S{} L{:.2f} H{:.2f}    ", slot, rumble->_LowFrequency, rumble->_HighFrequency)
            : std::format("S{} -    ", slot);
    }

    _readbackSlots->GetText().SetString(line, false);
}
#endif
*/