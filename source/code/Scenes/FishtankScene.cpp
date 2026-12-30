#include "FishtankScene.hpp"
#include <algorithm>
#include <format>
#include <optional>
#include <vector>

void DemoApp::FishtankScene::FitBackdrop()
{
    keepEyeDistance();
    roundDisc(_sunLight);
    roundDisc(_haze);
}

void DemoApp::FishtankScene::keepEyeDistance()
{
    if(!_backdrop)
        return;

    //The perspective counts in pixels, the room in units. In a larger window the eye would otherwise move in closer, and the
    //sun would lie past the farthest depth shown
    _backdrop->SetPerspective(_eyeDistance * _backdrop->GetScale());
}

void DemoApp::FishtankScene::roundDisc(const RetroFuturaGUI::WidgetReference<RetroFuturaGUI::SeparatorLine>& disc)
{
    if(!disc)
        return;

    disc->GetBackground().SetCornerRadii(RetroFuturaGUI::Vector4(disc->GetSize()._X * 0.5f));
}

void DemoApp::FishtankScene::SetUpCamera()
{
    if(!_infraredView)
        return;

    _infraredView->SetOrthographic();
    _infraredView->ShowDebugBox(true);

    for(const std::string_view dotName : _dotNames)
        _infraredView->ShowWidget(dotName, false);
}

void DemoApp::FishtankScene::ShowCamera()
{
    if(!_infraredView)
        return;

    showTrackerStatus();
    const PlatformBridge::WiiRemote* wiiRemote { findWiiRemote() };
    uSize dotCount { 0 };

    for(uSize index { 0 }; _dotNames.size() > index; ++index)
    {
        const bool isSeen { wiiRemote && wiiRemote->_InfraredDots[index]._IsSeen };
        _infraredView->ShowWidget(_dotNames[index], isSeen);

        if(!isSeen)
            continue;

        //The camera's view spans the panel from -1 to 1 across and from -0.75 to 0.75 up
        const PlatformBridge::WiiRemoteInfraredDot& dot { wiiRemote->_InfraredDots[index] };
        _infraredView->SetPlacement(_dotNames[index], RetroFuturaGUI::EnvironmentPlacement
        {
            ._Position = RetroFuturaGUI::Vector3(dot._X * 2.0f - 1.0f, (dot._Y * 2.0f - 1.0f) * _cameraViewHeight, 0.0f),
            ._Size = RetroFuturaGUI::Vector3(_dotSize + dot._Size * _dotGrowth),
            ._Rotation = RetroFuturaGUI::Vector3(0.0f)
        });
        ++dotCount;
    }

    //The text only changes with what it says, so it isn't laid out anew every frame
    if(!wiiRemote && !_isWiiRemoteShown)
        return;

    if(wiiRemote && _isWiiRemoteShown && dotCount == _shownDotCount)
        return;

    _isWiiRemoteShown = wiiRemote != nullptr;
    _shownDotCount = dotCount;

    if(!wiiRemote)
    {
        showCameraStatus("No Wii Remote connected");
        return;
    }

    showCameraStatus(std::format("Camera sees {} {}", dotCount, 1 == dotCount ? "dot" : "dots"));
}

const PlatformBridge::WiiRemote* DemoApp::FishtankScene::findWiiRemote()
{
    const std::vector<PlatformBridge::Controller>& controllers { PlatformBridge::Controllers::GetControllers() };
    const auto found { std::ranges::find(controllers, PlatformBridge::ControllerKind::WiiRemote, &PlatformBridge::Controller::_Kind) };

    if(controllers.end() == found)
        return nullptr;

    return PlatformBridge::Controllers::GetWiiRemote(found->_Id);
}

void DemoApp::FishtankScene::showCameraStatus(std::string_view status)
{
    if(!_cameraStatus)
        return;

    _cameraStatus->GetText().SetString(status, false);
}

void DemoApp::FishtankScene::showTrackerStatus()
{
    if(!_scene)
        return;

    if(!_trackerStatus)
        return;

    const RetroFuturaGUI::FishtankVR& fishtankVR { _scene->GetFishtankVR() };
    const std::optional<RetroFuturaGUI::Vector3>& eye { fishtankVR.GetEye() };
    const std::string status { eye ? std::format("Eye {:.0f}, {:.0f}, {:.0f} mm, turned {:+.0f}°", eye->_X, eye->_Y, eye->_Z, fishtankVR.GetHeadTurn()) : std::string("No eye") };

    //Whole millimetres and degrees, so the text is only laid out anew when they change
    if(status == _shownTrackerStatus)
        return;

    _shownTrackerStatus = status;
    _trackerStatus->GetText().SetString(status, false);
}

void DemoApp::FishtankScene::SaveDesk()
{
    if(!_scene)
        return;

    if(!_deskStatus)
        return;

    RetroFuturaGUI::FishtankVR& fishtankVR { _scene->GetFishtankVR() };

    if(!fishtankVR.SaveDesk(fishtankVR.GetDesk()))
    {
        _deskStatus->GetText().SetString("Couldn't write RetroFuturaGUI.ini", false);
        return;
    }

    std::string status { "Saved" };

    for(const RetroFuturaGUI::DeskScreen& screen : fishtankVR.GetDesk()._Screens)
    {
        if(!screen._Position)
            continue; //the main screen, or one standing as the system's layout has it

        const RetroFuturaGUI::Vector3& position { *screen._Position };
        status += std::format(". {} at {:.0f}, {:.0f}, {:.0f} mm, turned {:.0f}°", screen._Name, position._X, position._Y, position._Z, screen._Angle);
    }

    _deskStatus->GetText().SetString(status, false);
}

void DemoApp::FishtankScene::SwitchCassetteLook()
{
    if(!_backdrop)
        return;

    if(!_cassette)
        return;

    if(!_cassetteLookButton)
        return;

    const RetroFuturaGUI::EnvironmentPlacement* placement { _backdrop->GetPlacement("Cassette") };

    if(!placement)
        return;

    _cassetteLookIndex = (_cassetteLookIndex + 1) % _cassetteLooks.size();
    const CassetteLook& look { _cassetteLooks[_cassetteLookIndex] };
    RetroFuturaGUI::EnvironmentPlacement turned { *placement };
    turned._Rotation = RetroFuturaGUI::Vector3(0.0f, look._OwnYaw, 0.0f);
    _backdrop->SetPlacement("Cassette", turned);
    _cassette->LookAt(RetroFuturaGUI::LookAtTarget { ._Kind = look._Kind, ._Widget = "" }, look._Inversion);
    _cassetteLookButton->GetText().SetString(look._Label, false);
}

void DemoApp::FishtankScene::FitToScreen()
{
    fitCassetteToScreen();
    squareCorners();
}

void DemoApp::FishtankScene::fitCassetteToScreen()
{
#if defined(TARGET_PLATFORM_ANDROID)
    if(!_cassette)
        return;

    //A phone has no second screen to make a box with, so the cassette sways around the view's middle instead of toward a
    //corner. A motion on the same axis takes the markup's place
    _cassette->MoveX(RetroFuturaGUI::MotionRun { ._From = -0.1f, ._To = 0.1f, ._Speed = 0.03f, ._RepeatCount = 0, ._Easing = RetroFuturaGUI::Easing::EaseInOut, ._Alternate = true });
#endif
}

void DemoApp::FishtankScene::squareCorners()
{
#if defined(TARGET_PLATFORM_ANDROID)
    if(!_sky)
        return;

    if(!_distortion)
        return;

    _sky->GetBackground().SetCornerRadii(RetroFuturaGUI::Vector4(0.0f));
    _distortion->GetBackground().SetCornerRadii(RetroFuturaGUI::Vector4(0.0f));
#endif
}