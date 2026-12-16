#pragma once
#include "FishtankScene_p.hpp"
#include "Controllers.hpp"
#include "IncludeHelper.hpp"
#include <array>
#include <string>
#include <string_view>

namespace DemoApp
{
    /// @brief The Fishtank VR test scene: the Synthwave scene's backdrop without its audio playback
    class FishtankScene final : public FishtankScene_p
    {
    public:
        explicit FishtankScene(RetroFuturaGUI::Window* parentWindow) : FishtankScene_p(parentWindow) {}

    privateSlots:
        void FitToScreen() override;

        /// @brief Keeps the backdrop looking the same at any window size
        void FitBackdrop() override;

        /// @brief Shows the camera's view flat, with its frame, and no dot until one is seen
        void SetUpCamera() override;

        /// @brief Shows the dots the first Wii Remote's camera sees, and how many
        void ShowCamera() override;

        /// @brief Writes the desk back into the settings file in the new form, and says where each screen with a place of its own stands
        void SaveDesk() override;

        /// @brief Has the cassette turn with the viewer's head the next way: still, facing them, or looking past them
        void SwitchCassetteLook() override;

    private:
        /// @brief One way the cassette turns with the viewer's head, and what the button says for it
        struct CassetteLook
        {
            std::string_view _Label {};
            RetroFuturaGUI::LookAtKind _Kind { RetroFuturaGUI::LookAtKind::Widget }; //a Widget without a name looks at nothing
            RetroFuturaGUI::LookAtInversionMask _Inversion { RetroFuturaGUI::LookAtInversionMask::None };
            f32 _OwnYaw { 0.0f }; //degrees its own rotation turns it inside the look
        };

        /// @brief Keeps the eye as many of the backdrop's units in front of its center, whatever the backdrop's scale
        void keepEyeDistance();

        /// @brief Rounds a square of the backdrop to a disc at the size it is laid out in. The corner radii count in pixels
        static void roundDisc(const RetroFuturaGUI::WidgetReference<RetroFuturaGUI::SeparatorLine>& disc);

        /// @brief On Android, has the cassette sway around the view's middle, as a phone has no second screen to make a box with
        void fitCassetteToScreen();

        /// @brief On Android, squares the corners that follow the window's, which the whole screen doesn't round
        void squareCorners();

        /// @brief Returns the first connected Wii Remote, or nullptr when there is none
        static const PlatformBridge::WiiRemote* findWiiRemote();

        /// @brief Shows the line above the camera's view.
        void showCameraStatus(std::string_view status);

        /// @brief Shows where the tracker puts the eye and how far the head is turned, below the camera's view
        void showTrackerStatus();

        static constexpr f32 _eyeDistance { 2.5f }; //in the backdrop's units. The markup's depths count on it

        static constexpr std::array<std::string_view, 4> _dotNames { "Dot0", "Dot1", "Dot2", "Dot3" }; //the camera view's cubes, one per dot
        static constexpr f32
            _dotSize { 0.04f }, //of a dot whose size the camera doesn't report, in the camera view's units
            _dotGrowth { 0.08f }, //added for a dot of the largest size
            _cameraViewHeight { 0.75f }; //half the camera view's height. The camera sees 4:3

        //Still, it stands turned toward the corner as the markup has it. Looking the look alone turns it
        static constexpr std::array<CassetteLook, 3> _cassetteLooks
        {
            CassetteLook { ._Label = "Cassette: still", ._Kind = RetroFuturaGUI::LookAtKind::Widget, ._Inversion = RetroFuturaGUI::LookAtInversionMask::None, ._OwnYaw = 45.0f },
            CassetteLook { ._Label = "Cassette: faces you", ._Kind = RetroFuturaGUI::LookAtKind::Camera, ._Inversion = RetroFuturaGUI::LookAtInversionMask::None, ._OwnYaw = 0.0f },
            CassetteLook { ._Label = "Cassette: looks past you", ._Kind = RetroFuturaGUI::LookAtKind::Camera, ._Inversion = RetroFuturaGUI::LookAtInversionMask::X | RetroFuturaGUI::LookAtInversionMask::Y, ._OwnYaw = 0.0f }
        };

        uSize _cassetteLookIndex { 0 }; //in _cassetteLooks
        std::string _shownTrackerStatus {}; //what the line below the camera's view says
        uSize _shownDotCount { 0 };
        bool _isWiiRemoteShown { false }; //what the line above the camera's view says
    };
}