#pragma once
#include "ControllerScene_p.hpp"
#include "Controllers.hpp"
#include "IncludeHelper.hpp"
#include <array>
#include <chrono>
#include <string>
#include <vector>

//#if defined(DEMOAPP_RUMBLE_READBACK)
//    #include "RumbleReadback.hpp"
//#endif

namespace DemoApp
{
    /// @brief The controller test: every value of the first connected controller, live, a cube and a camera it moves, and
    ///        its rumble set by two sliders
    class ControllerScene final : public ControllerScene_p
    {
    public:
        explicit ControllerScene(RetroFuturaGUI::Window* parentWindow) : ControllerScene_p(parentWindow) {}

        /// @brief Stops the rumble the sliders set, so the controller doesn't go on shaking without the scene
        ~ControllerScene() override;

    privateSlots:
        /// @brief Shows the room in the camera view, colors the graphs' lines and adds a label per value
        void SetUp() override;

        /// @brief Follows the shown controller: its values, the graphs, the bars, the cube and the camera
        void Tick() override;

    private:
        static constexpr uSize HistoryCount { 240 };
        static constexpr f32
            StartingCameraRotationY { 30.0f },
            StartingCameraRotationX { 20.0f },
            StartingCameraDistance { 2.5f };

        /// @brief Picks the controller to show. The one shown so far while it's connected, else the first one
        void followConnections();

        /// @brief Prints the buttons that went down or came up this frame
        void printButtonChanges(const PlatformBridge::Controller& controller) const;

        /// @brief Moves each stick graph's lines one sample on and binds them
        void streamSticks(const PlatformBridge::Controller* controller);

        /// @brief Moves the cube and the camera by the sticks, shoulders, directional pad and triggers
        void moveCubeAndCamera(const PlatformBridge::Controller& controller, const f32 seconds);

        void placeCubeAndCamera();

        /// @brief Shows an X after each held button's name, nothing after the rest
        void showButtons(const PlatformBridge::Controller* controller);

        /// @brief The texts of the detail labels (name, ids, axes, rumble) for the controller or for none
        std::vector<std::string> describeDetails(const PlatformBridge::Controller* controller) const;

        /// @brief Sets the detail labels whose text changed.
        void showDetails(const PlatformBridge::Controller* controller);

        /// @brief Sets the shown controller's rumble from the sliders
        void applyRumble();

//#if defined(DEMOAPP_RUMBLE_READBACK)
//        /// @brief Starts reading the rumble of the program whose id is in the PID box.
//        void startReadback();
//
//        /// @brief Stops reading and clears the readback display.
//        void stopReadback();
//
//        /// @brief Shows the read program's rumble per player slot, once a frame.
//        void updateReadback();
//#endif

        u32 _controllerId { 0 };
        uSize _controllerCount { 0 };
        std::array<std::vector<f32>, 4> _stickHistories {}; //left X, left Y, right X, right Y
        std::vector<RetroFuturaGUI::Label*> _buttonLabels {};
        std::vector<i32> _buttonMarkShown {};
        std::vector<RetroFuturaGUI::Label*> _detailLabels {};
        std::vector<std::string> _detailTexts {}; //what each detail label shows, so only a changed one is set
        glm::vec3
            _cubePosition { 0.0f },
            _cubeRotation { 0.0f };
        f32
            _cameraRotationY { StartingCameraRotationY },
            _cameraRotationX { StartingCameraRotationX },
            _cameraDistance { StartingCameraDistance };
        std::chrono::steady_clock::time_point _lastTick { std::chrono::steady_clock::now() };
        
//#if defined(DEMOAPP_RUMBLE_READBACK)
//        u32 _readbackPid { 0 }; //the program whose rumble is being read, 0 for none.
//#endif
    };
}