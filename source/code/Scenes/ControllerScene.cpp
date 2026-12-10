#include "ControllerScene.hpp"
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

    constexpr uSize ButtonCount { static_cast<uSize>(ControllerButton::Count) };
    constexpr uSize AxisCount { static_cast<uSize>(ControllerAxis::Count) };

    //In ControllerButton's order.
    constexpr std::array<std::string_view, ButtonCount> ButtonNames
    {
        "South (A, Cross)",
        "East (B, Circle)",
        "West (X, Square)",
        "North (Y, Triangle)",
        "Left shoulder (L1)",
        "Right shoulder (R1)",
        "Left stick pressed",
        "Right stick pressed",
        "Back (View, Share)",
        "Start (Menu, Options)",
        "Guide (Home)",
        "Directional pad up",
        "Directional pad down",
        "Directional pad left",
        "Directional pad right"
    };

    //In ControllerAxis' order.
    constexpr std::array<std::string_view, AxisCount> AxisNames
    {
        "Left stick X",
        "Left stick Y",
        "Right stick X",
        "Right stick Y",
        "Left trigger",
        "Right trigger"
    };

    constexpr std::array<std::string_view, 4> KindNames { "Unknown", "Xbox", "PlayStation", "Nintendo" }; //in ControllerKind's order
    constexpr std::array<std::string_view, 6> BatteryNames { "Unknown", "Wired", "Empty", "Low", "Medium", "Full" }; //in ControllerBattery's order

    constexpr std::array StickColors //left or right stick's X, then Y
    {
        glm::vec4(0.36f, 0.88f, 1.0f, 1.0f),
        glm::vec4(1.0f, 0.42f, 0.62f, 1.0f)
    };

    constexpr uSize
        ButtonRows { 5 }, //the Values' first rows: three columns of 5 buttons
        DetailFirstRow { 6 }, //below the buttons and a gap row
        DetailRows { 6 }; //the controller, its axes and its rumble, a column each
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

//#if defined(DEMOAPP_RUMBLE_READBACK)
//    if(0 != _readbackPid)
//        RumbleReadback::Stop(_readbackPid);
//#endif
}

void DemoApp::ControllerScene::SetUp()
{
    for(std::vector<f32>& history : _stickHistories)
        history.assign(HistoryCount, 0.0f);

    if(_cameraView && _room)
        _cameraView->SetWorld(_room.Get());

    if(_room)
        _room->ShowDebugBox(true); //the room's edges, so both views show where the cube is in it

    for(RetroFuturaGUI::LineDiagram* graph : { _leftStickGraph.Get(), _rightStickGraph.Get() })
    {
        if(!graph)
            continue;

        graph->SetLineColor(0, StickColors[0]);
        graph->SetLineColor(1, StickColors[1]);
        graph->SetLabel(0, "X");
        graph->SetLabel(1, "Y");
    }

    if(RetroFuturaGUI::Lasagna* values { _values.Get() })
    {
        //Down each column: buttons 0..4 in column 0, 5..9 in column 1, 10..14 in column 2. The X goes into the name's own label
        for(uSize index = 0; ButtonCount > index; ++index)
        {
            const RetroFuturaGUI::CellPlacement placement { ._Row = static_cast<u32>(index % ButtonRows), ._Column = static_cast<u32>(index / ButtonRows) };
            RetroFuturaGUI::Label* label { values->AddWidget<RetroFuturaGUI::Label>(std::format("Button{}", index), placement) };

            if(label)
            {
                label->GetText().SetFontSize(10.0f, RetroFuturaGUI::FontSizeUnit::Points);
                label->GetText().SetAlignment(RetroFuturaGUI::TextAlignment::Left);
                label->GetText().SetPadding(4.0f);
            }

            _buttonLabels.push_back(label);
        }

        _buttonMarkShown.assign(_buttonLabels.size(), -1);

        //Down each column. Details 0..5 in column 0, 6..11 (the axes) in column 1, 12..14 (the rumble) in column 2
        const uSize detailCount { describeDetails(nullptr).size() };

        for(uSize index = 0; detailCount > index; ++index)
        {
            const RetroFuturaGUI::CellPlacement placement { ._Row = static_cast<u32>(DetailFirstRow + index % DetailRows), ._Column = static_cast<u32>(index / DetailRows) };
            RetroFuturaGUI::Label* label { values->AddWidget<RetroFuturaGUI::Label>(std::format("Detail{}", index), placement) };

            if(!label)
                continue;

            label->GetText().SetFontSize(10.0f, RetroFuturaGUI::FontSizeUnit::Points);
            label->GetText().SetAlignment(RetroFuturaGUI::TextAlignment::Left);
            label->GetText().SetPadding(4.0f);
            _detailLabels.push_back(label);
        }

        _detailTexts.assign(_detailLabels.size(), std::string {});
    }

    for(RetroFuturaGUI::Slider* slider : { _lowRumbleSlider.Get(), _highRumbleSlider.Get() })
    {
        if(!slider)
            continue;

        slider->Connect_OnValueChanged([this]() { applyRumble(); }, false);
    }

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
        printButtonChanges(*controller);
        moveCubeAndCamera(*controller, seconds);
    }

    if(_leftTriggerBar)
        _leftTriggerBar->SetValue<f32>(controller ? axisOf(*controller, ControllerAxis::LeftTrigger) : 0.0f, false);

    if(_rightTriggerBar)
        _rightTriggerBar->SetValue<f32>(controller ? axisOf(*controller, ControllerAxis::RightTrigger) : 0.0f, false);

    streamSticks(controller);
    showButtons(controller);
    showDetails(controller);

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

    _controllerId = controllers.empty() ? 0 : controllers.front()._Id;

    if(_statusLabel)
        _statusLabel->GetText().SetString(controllers.empty() ? "No controller connected" : std::format("Showing {}", controllers.front()._Name), false);

    if(controllers.empty())
        return;

    std::println("ControllerScene: showing {} ({:04X}:{:04X})", controllers.front()._Name, controllers.front()._VendorId, controllers.front()._ProductId);

    //A controller connected anew starts still, whatever the sliders say. Moving one sets it
    if(_lowRumbleSlider)
        _lowRumbleSlider->SetValue<f32>(0.0f, false);

    if(_highRumbleSlider)
        _highRumbleSlider->SetValue<f32>(0.0f, false);
}

void DemoApp::ControllerScene::printButtonChanges(const PlatformBridge::Controller& controller) const
{
    const u32 changed { controller._Buttons ^ controller._PreviousButtons };

    if(0 == changed)
        return;

    for(uSize index = 0; ButtonCount > index; ++index)
    {
        const u32 bit { 1u << static_cast<u32>(index) };

        if(0 == (changed & bit))
            continue;

        std::println("ControllerScene: {} {}", ButtonNames[index], 0 != (controller._Buttons & bit) ? "pressed" : "released");
    }
}

void DemoApp::ControllerScene::streamSticks(const PlatformBridge::Controller* controller)
{
    constexpr std::array<ControllerAxis, 4> StickAxes { ControllerAxis::LeftStickX, ControllerAxis::LeftStickY, ControllerAxis::RightStickX, ControllerAxis::RightStickY };

    for(uSize index = 0; _stickHistories.size() > index; ++index)
    {
        std::vector<f32>& history { _stickHistories[index] };
        std::shift_left(history.begin(), history.end(), 1);
        history.back() = controller ? axisOf(*controller, StickAxes[index]) : 0.0f;
    }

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
        _cubePosition = glm::vec3(0.0f);
        _cubeRotation = glm::vec3(0.0f);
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

    const glm::vec3 move { beyondDeadZone(axisOf(controller, ControllerAxis::LeftStickX)), beyondDeadZone(axisOf(controller, ControllerAxis::LeftStickY)), depth };
    _cubePosition = glm::clamp(_cubePosition + move * MoveSpeed * seconds, glm::vec3(-CubeReach), glm::vec3(CubeReach));
    _cubeRotation += glm::vec3(turnX, turnY, 0.0f) * TurnSpeed * seconds;

    _cameraRotationY += beyondDeadZone(axisOf(controller, ControllerAxis::RightStickX)) * TurnSpeed * seconds;
    _cameraRotationX = std::clamp(_cameraRotationX + beyondDeadZone(axisOf(controller, ControllerAxis::RightStickY)) * TurnSpeed * seconds, -MaximumCameraRotationX, MaximumCameraRotationX);
    _cameraDistance = std::clamp(_cameraDistance + zoom * ZoomSpeed * seconds, MinimumCameraDistance, MaximumCameraDistance);
    placeCubeAndCamera();
}

void DemoApp::ControllerScene::placeCubeAndCamera()
{
    if(_room)
        _room->SetPlacement("Cube", RetroFuturaGUI::EnvironmentPlacement { ._Position = _cubePosition, ._Size = glm::vec3(CubeSize), ._Rotation = _cubeRotation });

    if(!_cameraView)
        return;

    const f32
        rotationY { glm::radians(_cameraRotationY) },
        rotationX { glm::radians(_cameraRotationX) };
    const glm::vec3 eye { _cubePosition + glm::vec3(std::cos(rotationX) * std::sin(rotationY), std::sin(rotationX), std::cos(rotationX) * std::cos(rotationY)) * _cameraDistance };
    _cameraView->SetCamera(eye, _cubePosition, glm::vec3(0.0f, 1.0f, 0.0f));
}

void DemoApp::ControllerScene::showButtons(const PlatformBridge::Controller* controller)
{
    for(uSize index = 0; _buttonLabels.size() > index; ++index)
    {
        const i32 isDownNow { controller && 0 != (controller->_Buttons & (1u << static_cast<u32>(index))) ? 1 : 0 };

        if(isDownNow == _buttonMarkShown[index])
            continue;

        _buttonMarkShown[index] = isDownNow;

        if(_buttonLabels[index])
            _buttonLabels[index]->GetText().SetString(1 == isDownNow ? std::format("{}  X", ButtonNames[index]) : std::string(ButtonNames[index]), false);
    }
}

std::vector<std::string> DemoApp::ControllerScene::describeDetails(const PlatformBridge::Controller* controller) const
{
    std::vector<std::string> texts {};
    texts.push_back(std::format("Connected controllers: {}", _controllerCount));

    if(!controller)
    {
        texts.push_back("Name: -");
        texts.push_back("Vendor and product: -");
        texts.push_back("Kind: -");
        texts.push_back("Player: -");
        texts.push_back("Battery: -");

        for(const std::string_view name : AxisNames)
            texts.push_back(std::format("{}: -", name));

        texts.push_back("Rumble: -");
        texts.push_back("Low-frequency rumble: -");
        texts.push_back("High-frequency rumble: -");
        return texts;
    }

    const bool canRumble { PlatformBridge::ControllerFeatures::None != (controller->_Features & PlatformBridge::ControllerFeatures::Rumble) };
    texts.push_back(std::format("Name: {}", controller->_Name));
    texts.push_back(std::format("Vendor and product: {:04X}:{:04X}", controller->_VendorId, controller->_ProductId));
    texts.push_back(std::format("Kind: {}", KindNames[static_cast<uSize>(controller->_Kind)]));
    texts.push_back(0 == controller->_PlayerNumber ? std::string("Player: none") : std::format("Player: {}", controller->_PlayerNumber));
    texts.push_back(std::format("Battery: {}", BatteryNames[static_cast<uSize>(controller->_Battery)]));

    for(uSize index = 0; AxisCount > index; ++index)
        texts.push_back(std::format("{}: {:+.3f}", AxisNames[index], controller->_Axes[index]));

    texts.push_back(std::format("Rumble: {}", canRumble ? "yes" : "no"));
    texts.push_back(std::format("Low-frequency rumble: {:.3f}", controller->_Rumble._LowFrequency));
    texts.push_back(std::format("High-frequency rumble: {:.3f}", controller->_Rumble._HighFrequency));
    return texts;
}

void DemoApp::ControllerScene::showDetails(const PlatformBridge::Controller* controller)
{
    std::vector<std::string> texts { describeDetails(controller) };
    const uSize shownCount { std::min(texts.size(), _detailLabels.size()) };

    for(uSize index = 0; shownCount > index; ++index)
    {
        if(texts[index] == _detailTexts[index])
            continue;

        _detailTexts[index] = std::move(texts[index]);

        if(_detailLabels[index])
            _detailLabels[index]->GetText().SetString(_detailTexts[index], false);
    }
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