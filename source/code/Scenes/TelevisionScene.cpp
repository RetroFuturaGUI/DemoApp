#include "TelevisionScene.hpp"
#include "TelevisionOutput.hpp"
#include <format>

using RetroFuturaGUI::TelevisionOutput;

void DemoApp::TelevisionScene::SetUp()
{
    if(_progressiveScanButton)
        _progressiveScanButton->SetEnabled(TelevisionOutput::CanUseProgressiveScan(), false);

    if(_refreshRateButton)
        _refreshRateButton->SetEnabled(TelevisionOutput::CanUseRefreshRate(50), false); //60 Hz is all a console outside PAL regions has
}

void DemoApp::TelevisionScene::CountDown()
{
    if(!_isAsking)
        return;

    const i32 seconds { _secondsToKeep - static_cast<i32>(std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - _askedAt).count()) };

    if(0 >= seconds)
    {
        TelevisionOutput::SetProgressiveScan(_wasProgressiveScan);
        TelevisionOutput::SetRefreshRate(_previousRefreshRate);
        stopAsking("Changed back");
        return;
    }

    if(seconds == _shownSeconds)
        return;

    _shownSeconds = seconds;

    if(!_statusLabel)
        return;

    _statusLabel->GetText().SetString(std::format("Keep this picture? {}", seconds), false);
}

void DemoApp::TelevisionScene::ToggleWidescreen()
{
    TelevisionOutput::SetWidescreen(!TelevisionOutput::IsWidescreen());
}

void DemoApp::TelevisionScene::ToggleProgressiveScan()
{
    const bool wasProgressiveScan { TelevisionOutput::IsProgressiveScan() };

    if(!TelevisionOutput::SetProgressiveScan(!wasProgressiveScan))
        return;

    askToKeep(wasProgressiveScan, TelevisionOutput::GetRefreshRate());
}

void DemoApp::TelevisionScene::ToggleRefreshRate()
{
    const u32 previousRefreshRate { TelevisionOutput::GetRefreshRate() };

    if(!TelevisionOutput::SetRefreshRate(50 == previousRefreshRate ? 60 : 50))
        return;

    askToKeep(TelevisionOutput::IsProgressiveScan(), previousRefreshRate);
}

void DemoApp::TelevisionScene::Keep()
{
    if(!_isAsking)
        return;

    TelevisionOutput::Save();
    stopAsking("Saved");
}

void DemoApp::TelevisionScene::askToKeep(const bool wasProgressiveScan, const u32 previousRefreshRate)
{
    //A second change before the first was kept still goes back to the signal before both
    if(!_isAsking)
    {
        _wasProgressiveScan = wasProgressiveScan;
        _previousRefreshRate = previousRefreshRate;
    }

    _isAsking = true;
    _shownSeconds = 0;
    _askedAt = std::chrono::steady_clock::now();

    if(_keepButton)
        _keepButton->SetEnabled(true, false);

    if(_continueButton)
        _continueButton->SetEnabled(false, false);
}

void DemoApp::TelevisionScene::stopAsking(std::string_view status)
{
    _isAsking = false;

    if(_keepButton)
        _keepButton->SetEnabled(false, false);

    if(_continueButton)
        _continueButton->SetEnabled(true, false);

    if(!_statusLabel)
        return;

    _statusLabel->GetText().SetString(std::string(status), false);
}