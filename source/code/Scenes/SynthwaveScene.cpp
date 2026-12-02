#include "SynthwaveScene.hpp"
#include "AudioMetadataReader.hpp"
#include "FileExplorer.hpp"
#include "FileSystem.hpp"
#include "VideoStill.hpp"
#include <array>
#include <cmath>
#include <filesystem>
#include <span>
#include <vector>

void DemoApp::SynthwaveScene::FitBackdrop()
{
    keepEyeDistance();
    roundDisc(_sunLight);
    roundDisc(_haze);
    fitLabelText();
}

void DemoApp::SynthwaveScene::keepEyeDistance()
{
    if(!_backdrop)
        return;

    //The perspective counts in pixels, the room in units. In a larger window the eye would otherwise move in closer, and the
    //sun would lie past the farthest depth shown
    _backdrop->SetPerspective(_eyeDistance * _backdrop->GetScale());
}

void DemoApp::SynthwaveScene::roundDisc(const RetroFuturaGUI::WidgetReference<RetroFuturaGUI::SeparatorLine>& disc)
{
    if(!disc)
        return;

    disc->GetBackground().SetCornerRadii(glm::vec4(disc->GetSize().x * 0.5f));
}

void DemoApp::SynthwaveScene::SetUpCassette()
{
    setUpLabel();
    bindSpectrum();
}

void DemoApp::SynthwaveScene::fitCassetteToScreen()
{
#if defined(TARGET_PLATFORM_ANDROID)
    if(!_backdrop)
        return;

    if(!_cassette)
        return;

    const RetroFuturaGUI::EnvironmentPlacement* placement { _backdrop->GetPlacement(_cassette->GetName()) };

    if(!placement)
        return;

    //A phone's screen is narrow, so the cassette stands further from the eye: 2.05 units instead of 1, where it fills about
    //85 % of the width. Its label follows it there, so both shrink alike. Still in front of the room's center, clear of the
    //valley's floor
    RetroFuturaGUI::EnvironmentPlacement fitted { *placement };
    fitted._Position.z = 0.45f;
    _backdrop->SetPlacement(_cassette->GetName(), fitted);

    //Android has no controls beside the cassette, which sit below it there (MobileTransport), so it sways around the view's
    //middle instead of the markup's 0.2 to the right of it. A motion on the same axis takes the markup's place
    _cassette->MoveX(RetroFuturaGUI::MotionRun { ._From = -0.06f, ._To = 0.06f, ._Speed = 0.03f, ._RepeatCount = 0, ._Easing = RetroFuturaGUI::Easing::EaseInOut, ._Alternate = true });
#endif
}

void DemoApp::SynthwaveScene::bindSpectrum()
{
    if(!_spectrum)
        return;

    _spectrum->SetData(_audioPlayback.GetFrequencyBands(), false);
}

void DemoApp::SynthwaveScene::setUpLabel()
{
    if(!_backdrop)
        return;

    if(!_cassetteLabel)
        return;

    if(!_trackTitle)
        return;

    if(!_trackDetails)
        return;

    _backdrop->ShowWidget(_cassetteLabel->GetName(), false); //until a track is opened

    //Kept as the markup places them beside the cover art, for the tracks that have one
    const RetroFuturaGUI::EnvironmentPlacement* titlePlacement { _cassetteLabel->GetPlacement(_trackTitle->GetName()) };
    const RetroFuturaGUI::EnvironmentPlacement* detailsPlacement { _cassetteLabel->GetPlacement(_trackDetails->GetName()) };

    if(!titlePlacement)
        return;

    if(!detailsPlacement)
        return;

    _titlePlacement = *titlePlacement;
    _detailsPlacement = *detailsPlacement;
}

void DemoApp::SynthwaveScene::FollowPlayback()
{
    const bool isPlaying { _audioPlayback.IsPlaying() };

    if(isPlaying == _isShownPlaying)
        return;

    _isShownPlaying = isPlaying;
    turnReels(isPlaying);
    showPlayPause(isPlaying);
}

void DemoApp::SynthwaveScene::OpenTrack()
{
    if(!_parentWindow)
        return;

    if(!_scene)
        return;

    using Flags = RetroFuturaGUI::FileExplorer::FileExplorerFlags;
    RetroFuturaGUI::FileExplorer* explorer { _parentWindow->OpenPopup(*_scene, RetroFuturaGUI::PopupTypes::File, RetroFuturaGUI::FileExplorerRequest {
        ._Title = "Open a track",
        ._StartPath = getStartPath(),
        ._Flags = Flags::SingleFile | Flags::MediaPreview,
        ._Filters = {
            { ._Name = "Audio", ._Extensions = ".mp3, .flac, .wav, .aif, .aiff, .ogg, .opus, .hca, .mod, .xm, .s3m, .it" },
            { ._Name = "All files", ._Extensions = ".*" } } }) };

    if(!explorer)
        return;

    explorer->Connect_OnResult([this](std::vector<std::string> paths)
        {
            if(paths.empty())
                return;

            playTrack(paths.front());
        }, false);
}

void DemoApp::SynthwaveScene::PlayOrPause()
{
    if(_audioPlayback.IsPlaying())
    {
        _audioPlayback.PausePlaying();
        return;
    }

    if(!_audioPlayback.StartPlaying())
        OpenTrack(); //nothing open yet
}

void DemoApp::SynthwaveScene::StopTrack()
{
    _audioPlayback.StopPlaying();
}

void DemoApp::SynthwaveScene::playTrack(const std::string& path)
{
    if(!_audioPlayback.InitDevice())
        return;

    if(!_audioPlayback.OpenAudioFile(path))
        return;

    _trackPath = path;
    _audioPlayback.StartPlaying();
    showTrack(path);
}

void DemoApp::SynthwaveScene::showTrack(const std::string& path)
{
    if(!_backdrop)
        return;

    if(!_cassetteLabel)
        return;

    const std::optional<RetroFuturaGUI::AudioMetadata> metadata { RetroFuturaGUI::AudioMetadataReader::Read(path) };
    setLine(_trackTitle, metadata && !metadata->_Title.empty() ? metadata->_Title : getFileTitle(path));
    setLine(_trackDetails, metadata ? getTrackDetails(*metadata) : std::string {}); //an empty line shows nothing.
    placeLines(showCoverArt(metadata));
    _backdrop->ShowWidget(_cassetteLabel->GetName(), true);
}

bool DemoApp::SynthwaveScene::showCoverArt(const std::optional<RetroFuturaGUI::AudioMetadata>& metadata)
{
    if(!_cassetteLabel)
        return false;

    if(!_coverArt)
        return false;

    std::optional<RetroFuturaGUI::DecodedImage> picture {};

    if(metadata && RetroFuturaGUI::CoverArtCodec::None != metadata->_CoverArtCodec)
        picture = RetroFuturaGUI::DecodeCoverArt(std::span<const u8>(metadata->_CoverArt), metadata->_CoverArtCodec, _coverArtSide, true);

    _cassetteLabel->ShowWidget(_coverArt->GetName(), picture.has_value());

    if(!picture)
    {
        _coverArt->ClearImage();
        return false;
    }

    _coverArt->SetImage(std::move(*picture));
    return true;
}

void DemoApp::SynthwaveScene::placeLines(const bool hasCoverArt)
{
    if(!_cassetteLabel)
        return;

    if(!_coverArt)
        return;

    if(!_trackTitle)
        return;

    if(!_trackDetails)
        return;

    if(hasCoverArt)
    {
        _cassetteLabel->SetPlacement(_trackTitle->GetName(), _titlePlacement);
        _cassetteLabel->SetPlacement(_trackDetails->GetName(), _detailsPlacement);
        return;
    }

    const RetroFuturaGUI::EnvironmentPlacement* coverPlacement { _cassetteLabel->GetPlacement(_coverArt->GetName()) };

    if(!coverPlacement)
        return;

    //Both lines start where the cover art does
    const f32 left { coverPlacement->_Position.x - coverPlacement->_Size.x * 0.5f };
    _cassetteLabel->SetPlacement(_trackTitle->GetName(), widenToLeft(_titlePlacement, left));
    _cassetteLabel->SetPlacement(_trackDetails->GetName(), widenToLeft(_detailsPlacement, left));
}

void DemoApp::SynthwaveScene::fitLabelText()
{
    if(!_backdrop)
        return;

    //Whole pixels, so a window being resized doesn't make a glyph atlas for every size it passes
    const f32 scale { _backdrop->GetScale() };
    fitFontSize(_trackTitle, std::round(_titleFontSize * scale));
    fitFontSize(_trackDetails, std::round(_detailsFontSize * scale));
}

void DemoApp::SynthwaveScene::setLine(const RetroFuturaGUI::WidgetReference<RetroFuturaGUI::Label>& line, std::string_view text)
{
    if(!line)
        return;

    line->GetText().SetString(text, false);
}

void DemoApp::SynthwaveScene::fitFontSize(const RetroFuturaGUI::WidgetReference<RetroFuturaGUI::Label>& line, const f32 fontSize)
{
    if(!line)
        return;

    RetroFuturaGUI::WidgetText& text { line->GetText() };

    if(fontSize == text.GetFontSize(RetroFuturaGUI::FontSizeUnit::Pixels))
        return;

    text.SetFontSize(fontSize, RetroFuturaGUI::FontSizeUnit::Pixels);
}

RetroFuturaGUI::EnvironmentPlacement DemoApp::SynthwaveScene::widenToLeft(RetroFuturaGUI::EnvironmentPlacement line, const f32 left)
{
    const f32 right { line._Position.x + line._Size.x * 0.5f };
    line._Size.x = right - left;
    line._Position.x = (left + right) * 0.5f;
    return line;
}

std::string DemoApp::SynthwaveScene::getFileTitle(const std::string& path)
{
    const std::u8string stem { std::filesystem::path(std::u8string(path.begin(), path.end())).stem().u8string() };
    return std::string(stem.begin(), stem.end());
}

std::string DemoApp::SynthwaveScene::getTrackDetails(const RetroFuturaGUI::AudioMetadata& metadata)
{
    const std::array<std::string, 3> parts
    {
        metadata._Artist.empty() ? metadata._AlbumArtist : metadata._Artist,
        metadata._Album,
        metadata._Date.substr(0, 4) //the year of a full date
    };
    std::string details {};

    for(const std::string& part : parts)
    {
        if(part.empty())
            continue;

        if(!details.empty())
            details += " • ";

        details += part;
    }

    return details;
}

void DemoApp::SynthwaveScene::turnReels(const bool isTurning)
{
    turnReel(_cassetteReelLeft, isTurning);
    turnReel(_cassetteReelRight, isTurning);
}

void DemoApp::SynthwaveScene::showPlayPause(const bool isPlaying)
{
    const std::string_view iconPath { isPlaying ? _pauseIconPath : _playIconPath };
    showPlayPauseOn(_playPauseButton, iconPath);
    showPlayPauseOn(_mobilePlayPauseButton, iconPath);
}

void DemoApp::SynthwaveScene::showPlayPauseOn(const RetroFuturaGUI::WidgetReference<RetroFuturaGUI::Button>& button, std::string_view iconPath)
{
    if(!button)
        return;

    button->SetIconPath(iconPath);
}

std::string DemoApp::SynthwaveScene::getStartPath() const
{
    if(!_trackPath.empty())
        return _trackPath; //the explorer opens its folder.

    using FileSystem = PlatformBridge::FileSystem;

    if(FileSystem::GetKnownFolder(FileSystem::KnownFolder::Music).empty())
        FileSystem::Refresh(); //read once the explorer first opens.

    const std::u8string music { FileSystem::GetKnownFolder(FileSystem::KnownFolder::Music).u8string() };
    return std::string(music.begin(), music.end());
}

void DemoApp::SynthwaveScene::turnReel(const RetroFuturaGUI::ModelMeshReference& reel, const bool isTurning)
{
    if(!reel)
        return;

    if(isTurning)
    {
        reel->StartMotions();
        return;
    }

    reel->StopMotions();
}

void DemoApp::SynthwaveScene::FitToScreen()
{
    fitCassetteToScreen();
    squareCorners();
}

void DemoApp::SynthwaveScene::squareCorners()
{
#if defined(TARGET_PLATFORM_ANDROID)
    if(!_sky)
        return;

    if(!_distortion)
        return;

    _sky->GetBackground().SetCornerRadii(glm::vec4(0.0f));
    _distortion->GetBackground().SetCornerRadii(glm::vec4(0.0f));
#endif
}
