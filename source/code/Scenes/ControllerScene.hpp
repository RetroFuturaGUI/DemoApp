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
    ///        its rumble set by two sliders. A second page shows the first Wii Remote and the first GameCube controller
    class ControllerScene final : public ControllerScene_p
    {
    public:
        explicit ControllerScene(RetroFuturaGUI::Window* parentWindow) : ControllerScene_p(parentWindow) {}

        /// @brief Stops the rumble the sliders set, so the controller doesn't go on shaking without the scene
        ~ControllerScene() override;

    privateSlots:
        /// @brief Shows the room in the camera view, colors the graphs' lines and keeps the lists' texts from the markup
        void SetUp() override;

        /// @brief Follows the shown controller: its values, the graphs, the bars, the cube and the camera
        void Tick() override;

    private:
        static constexpr uSize
            HistoryCount { 240 },
            WiiRemotePathCount { 256 };
        static constexpr f32
            StartingCameraRotationY { 30.0f },
            StartingCameraRotationX { 20.0f },
            StartingCameraDistance { 2.5f };

        /// @brief Picks the controller to show. The one shown so far while it's connected, else the first one
        void followConnections();

        /// @brief Prints the buttons that went down or came up this frame, by their names in the list
        static void printButtonChanges(const std::vector<std::string>& buttonNames, const u32 buttons, const u32 previousButtons);

        /// @brief Returns the list's items, in order
        static std::vector<std::string> itemsOf(const RetroFuturaGUI::StringList* list);

        /// @brief Moves the history one sample on, the value last
        static void addToHistory(std::vector<f32>& history, const f32 value);

        /// @brief Shows an X after each held button's name in the list, nothing after the rest
        static void markHeldButtons(RetroFuturaGUI::StringList* list, const std::vector<std::string>& buttonNames, const u32 buttons);

        /// @brief Moves each stick graph's lines one sample on and binds them
        void streamSticks(const PlatformBridge::Controller* controller);

        /// @brief Moves the cube and the camera by the sticks, shoulders, directional pad and triggers
        void moveCubeAndCamera(const PlatformBridge::Controller& controller, const f32 seconds);

        void placeCubeAndCamera();

        /// @brief Shows an X after each held button's name, nothing after the rest
        void showButtons(const PlatformBridge::Controller* controller);

        /// @brief Shows the controller's details (name, ids, axes, rumble), or the markup's texts without one
        void showDetails(const PlatformBridge::Controller* controller);

        /// @brief Sets the shown controller's rumble from the sliders
        void applyRumble();

        /// @brief Picks the Wii Remote to show. The one shown so far while it's connected, else the first one
        void followWiiRemote();

        /// @brief Moves the acceleration and turning graphs' lines one sample on and binds them
        void streamWiiRemote(const PlatformBridge::WiiRemote* wiiRemote);

        /// @brief Places a cube where each dot the camera sees is, and hides the cubes of the dots it doesn't
        void showInfraredDots(const PlatformBridge::WiiRemote* wiiRemote);

        /// @brief Shows the Wii Remote's details, or the markup's texts without one
        void showWiiRemoteDetails(const PlatformBridge::Controller* controller, const PlatformBridge::WiiRemote* wiiRemote);

        /// @brief Runs the shown Wii Remote's motor while the check box is checked
        void applyWiiRumble();

        /// @brief Works out where the Wii Remote is from the sensor bar's two dots and how it is turned, places its cube in the
        ///        WiiSpace and adds the place to its path. A resets the turn and the path
        void trackWiiRemote(const PlatformBridge::WiiRemote* wiiRemote);

        /// @brief Returns the Wii Remote's turn as an EnvironmentPlacement's rotation, in degrees, from its yaw (turned left),
        ///        pitch (front up) and roll (right side down), in radians
        static RetroFuturaGUI::Vector3 placementRotation(const f32 yaw, const f32 pitch, const f32 roll);

        /// @brief Picks the GameCube controller to show. The one shown so far while it's connected, else the first one
        void followGameCubeController();

        /// @brief Shows the GameCube controller's sticks, L and R, buttons and axes, or the markup's texts without one
        void showGameCubeController(const PlatformBridge::Controller* controller, const PlatformBridge::GameCubeController* gameCubeController);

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

        u32
            _controllerId { 0 },
            _wiiRemoteId { 0 },
            _gameCubeControllerId { 0 };
        uSize _controllerCount { 0 };
        std::array<std::vector<f32>, 4>
            _stickHistories {}, //left X, left Y, right X, right Y
            _gameCubeStickHistories {}; //control stick X and Y, C-stick X and Y
        std::array<std::vector<f32>, 3>
            _accelerationHistories {}, //X, Y, Z.
            _turningHistories {};
        std::vector<std::string>
            _buttonNames {}, //the Buttons' items in the markup, in ControllerButton's order
            _detailsWithoutController {}, //the Details' items in the markup
            _wiiRemoteButtonNames {}, //the WiiRemoteButtons' items in the markup, in WiiRemoteButton's order
            _wiiRemoteDetailsWithoutController {},
            _gameCubeButtonNames {}, //the GameCubeButtons' items in the markup, in GameCubeButton's order
            _gameCubeDetailsWithoutController {};
        RetroFuturaGUI::Vector3
            _cubePosition { 0.0f },
            _cubeRotation { 0.0f },
            _wiiRemotePosition { 0.0f }, //mm from the sensor bar's centre, where the dots last showed it
            _wiiRemoteFacing { 0.0f }; //yaw, pitch and roll in radians
        std::vector<RetroFuturaGUI::Vector3> _wiiRemotePath {}; //the newest place last. Bound to the WiiPath graph, so it never grows or moves
        bool
            _isWiiRemoteTracked { false }, //whether the camera sees the sensor bar's two dots this frame
            _hasWiiRemotePath { false };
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