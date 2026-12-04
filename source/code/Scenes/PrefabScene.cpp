#include "PrefabScene.hpp"
#include "AudioMetadataReader.hpp"
#include "MediaPlayerCode.hpp"
#include "MediaPreview.hpp"
#include "VideoStill.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <filesystem>
#include <format>
#include <functional>
#include <span>

void DemoApp::PrefabScene::FollowMediaPlayer()
{
    RetroFuturaGUI::Prefab* prefab { _mediaPlayer._Prefab.Get() };

    if(!prefab)
        return;

    RetroFuturaGUI::Prefabs::MediaPlayerCode* code { prefab->GetCode<RetroFuturaGUI::Prefabs::MediaPlayerCode>() };

    if(!code)
        return;

    //The code goes with the prefab, before the scene, so it never calls a scene that's gone
    code->Connect_OnFileOpened([this, code]() { showMetadata(code->GetOpenPath()); }, false);
    showCoverArt(std::nullopt);
    showDetails({});
}

void DemoApp::PrefabScene::showMetadata(const std::string& path)
{
    const std::optional<RetroFuturaGUI::AudioMetadata> metadata { RetroFuturaGUI::AudioMetadataReader::Read(path) };
    const std::optional<RetroFuturaGUI::VideoMetadata> video { RetroFuturaGUI::ReadVideoMetadata(path) };
    std::string title { getFileTitle(path) };

    if(video && !video->_Title.empty())
        title = video->_Title;

    if(metadata && !metadata->_Title.empty())
        title = metadata->_Title;

    setLine(_trackTitle, title);
    showDetails(getDetails(metadata, video));
    showCoverArt(video ? std::nullopt : metadata); //a video shows itself
}

void DemoApp::PrefabScene::showCoverArt(const std::optional<RetroFuturaGUI::AudioMetadata>& metadata)
{
    if(!_metadata)
        return;

    if(!_coverArt)
        return;

    std::optional<RetroFuturaGUI::DecodedImage> picture {};

    if(metadata && RetroFuturaGUI::CoverArtCodec::None != metadata->_CoverArtCodec)
        picture = RetroFuturaGUI::DecodeCoverArt(std::span<const u8>(metadata->_CoverArt), metadata->_CoverArtCodec, _coverArtSide, true);

    _metadata->ShowWidget(_coverArt->GetName(), picture.has_value());

    if(!picture)
    {
        _coverArt->ClearImage();
        return;
    }

    _coverArt->SetImage(std::move(*picture));
}

void DemoApp::PrefabScene::showDetails(const Details& details)
{
    if(!_details)
        return;

    using TrackDefinition = RetroFuturaGUI::Table::TrackDefinition;
    using TrackSizing = RetroFuturaGUI::Table::TrackSizing;
    const std::vector<TrackDefinition>
        rowDefinition(details.size(), TrackDefinition { ._Sizing = TrackSizing::Fixed, ._Value = _detailRowHeight }),
        columnDefinition
        {
            TrackDefinition { ._Sizing = TrackSizing::Star, ._Value = 0.4f }, //the field
            TrackDefinition { ._Sizing = TrackSizing::Star, ._Value = 0.6f }  //its value
        };
    _details->SetTrackDefinitions(rowDefinition, columnDefinition);
    _details->SetTrackReadOnly(0, true);
    _details->SetTrackReadOnly(1, true);

    for(uSize row = 0; row < details.size(); ++row)
    {
        _details->SetValue(details[row].first, RetroFuturaGUI::TrackIndex { ._Row = row, ._Column = 0, ._Layer = 0 }, false);
        _details->SetValue(details[row].second, RetroFuturaGUI::TrackIndex { ._Row = row, ._Column = 1, ._Layer = 0 }, false);
    }

    _details->SetScrollPosition(glm::vec2(0.0f)); //a new file's details start at the top
}

void DemoApp::PrefabScene::setLine(const RetroFuturaGUI::WidgetReference<RetroFuturaGUI::Label>& line, std::string_view text)
{
    if(!line)
        return;

    line->GetText().SetString(text, false);
}

std::string DemoApp::PrefabScene::getFileTitle(const std::string& path)
{
    const std::u8string stem { std::filesystem::path(std::u8string(path.begin(), path.end())).stem().u8string() };
    return std::string(stem.begin(), stem.end());
}

DemoApp::PrefabScene::Details DemoApp::PrefabScene::getDetails(const std::optional<RetroFuturaGUI::AudioMetadata>& metadata, const std::optional<RetroFuturaGUI::VideoMetadata>& video)
{
    Details details {};

    if(metadata)
        addTagDetails(details, *metadata);
    else if(video)
        addDetail(details, "Title", video->_Title);

    if(video)
        addVideoDetails(details, *video);
    else if(metadata)
        addAudioDetails(details, *metadata);

    if(metadata)
        addOtherTags(details, *metadata);

    return details;
}

void DemoApp::PrefabScene::addTagDetails(Details& details, const RetroFuturaGUI::AudioMetadata& metadata)
{
    addDetail(details, "Title", metadata._Title);
    addDetail(details, "Artist", metadata._Artist);
    addDetail(details, "Album artist", metadata._AlbumArtist);
    addDetail(details, "Album", metadata._Album);
    addDetail(details, "Composer", metadata._Composer);
    addDetail(details, "Genre", metadata._Genre);
    addDetail(details, "Date", metadata._Date);
    addDetail(details, "Track", metadata._Track);
    addDetail(details, "Disc", metadata._Disc);
    addDetail(details, "Comment", metadata._Comment);
}

void DemoApp::PrefabScene::addAudioDetails(Details& details, const RetroFuturaGUI::AudioMetadata& metadata)
{
    //A tracker module's format by its tracker's name, "Impulse Tracker 2.14" rather than "Tracker module"
    const RetroFuturaGUI::ModuleMetadata* module { std::get_if<RetroFuturaGUI::ModuleMetadata>(&metadata._Details) };
    std::string format { RetroFuturaGUI::AudioFileFormat::Unknown == metadata._Format ? metadata._Container : std::string(RetroFuturaGUI::GetAudioFileFormatName(metadata._Format)) };

    if(module && !module->_TypeName.empty())
        format = module->_TypeName;

    std::string channels { 0 < metadata._Channels ? std::to_string(metadata._Channels) : std::string {} };

    if(!channels.empty() && !metadata._ChannelLayout.empty())
        channels += std::format(" ({})", metadata._ChannelLayout);

    std::string length { 0.0 < metadata._Seconds ? RetroFuturaGUI::MediaPreview::FormatDuration(metadata._Seconds) : std::string {} };

    if(!length.empty() && metadata._DurationIsEstimate)
        length = "about " + length;

    addDetail(details, "Length", std::move(length));
    addDetail(details, "Format", std::move(format));
    addDetail(details, "Codec", RetroFuturaGUI::MediaPreview::CodecName(metadata._Codec));
    addDetail(details, "Sample rate", 0 < metadata._SampleRate ? std::format("{:g} kHz", metadata._SampleRate / 1000.0) : std::string {});
    addDetail(details, "Bit depth", 0 < metadata._BitsPerSample ? std::format("{} bit", metadata._BitsPerSample) : std::string {});
    addDetail(details, "Channels", std::move(channels));
    addDetail(details, "Bit rate", 0 < metadata._BitRate ? std::format("{} kbps", (metadata._BitRate + 500) / 1000) : std::string {});

    if(RetroFuturaGUI::CoverArtCodec::None != metadata._CoverArtCodec)
        addDetail(details, "Cover art", std::format("{}, {} x {}", RetroFuturaGUI::GetCoverArtCodecName(metadata._CoverArtCodec), metadata._CoverArtWidth, metadata._CoverArtHeight));

    addDetail(details, "Chapters", metadata._Chapters.empty() ? std::string {} : std::to_string(metadata._Chapters.size()));

    if(metadata._Loop)
        addDetail(details, "Loop", std::format("samples {} to {}", metadata._Loop->_StartSample, metadata._Loop->_EndSample));
}

void DemoApp::PrefabScene::addVideoDetails(Details& details, const RetroFuturaGUI::VideoMetadata& video)
{
    using RetroFuturaGUI::MediaPreview;

    addDetail(details, "Length", 0.0 < video._Seconds ? MediaPreview::FormatDuration(video._Seconds) : std::string {});
    addDetail(details, "Pixels", std::format("{} x {}", video._Width, video._Height));
    addDetail(details, "Frame rate", 0.0 < video._FramesPerSecond ? std::format("{:g} fps", std::round(video._FramesPerSecond * 1000.0) / 1000.0) : std::string {});
    addDetail(details, "Video", MediaPreview::CodecName(video._VideoCodec));
    addDetail(details, "Audio", video._HasAudio ? std::format("{}, {:g} kHz, {} channels", MediaPreview::CodecName(video._AudioCodec), video._SampleRate / 1000.0, video._Channels) : std::string("None"));
    addDetail(details, "Bit rate", 0 < video._BitRate ? std::format("{} kbps", (video._BitRate + 500) / 1000) : std::string {});
    addDetail(details, "Format", video._Container);
}

void DemoApp::PrefabScene::addOtherTags(Details& details, const RetroFuturaGUI::AudioMetadata& metadata)
{
    //These are the fields addTagDetails shows already
    constexpr std::array<std::string_view, 10> shownKeys { "title", "artist", "album_artist", "album", "composer", "genre", "date", "track", "disc", "comment" };

    for(const auto& [key, value] : metadata._Tags)
    {
        std::string lowerKey { key };
        std::ranges::transform(lowerKey, lowerKey.begin(), [](const unsigned char letter) { return static_cast<char>(std::tolower(letter)); });

        if(std::ranges::contains(shownKeys, lowerKey))
            continue;

        addDetail(details, key, value);
    }
}

void DemoApp::PrefabScene::addDetail(Details& details, std::string_view field, std::string value)
{
    if(value.empty())
        return; //a field the file leaves empty isn't listed

    details.emplace_back(std::string(field), std::move(value));
}

void DemoApp::PrefabScene::FillScrollTables()
{
    using TrackSizing = RetroFuturaGUI::Table::TrackSizing;
    std::vector<std::string> sheetColumns {};

    for(char letter = 'A'; letter <= 'Z'; ++letter)
        sheetColumns.emplace_back(1, letter);

    //Each of the sheet's cells is named by its column and row, as in a spreadsheet
    fillScrollTable(_sheet._Content.Get(), sheetColumns, _sheetRowCount, TrackSizing::Fixed, _sheetColumnWidth, [&sheetColumns](const uSize row, const uSize column)
        {
            return std::format("{}{}", sheetColumns[column], row + 1);
        });
    fillScrollTable(_list._Content.Get(), { "Item", "Square" }, _listRowCount, TrackSizing::Star, 1.0f, [](const uSize row, const uSize column)
        {
            return 0 == column ? std::format("Item {}", row + 1) : std::format("{}", (row + 1) * (row + 1));
        });
}

void DemoApp::PrefabScene::fillScrollTable(RetroFuturaGUI::Table* table, const std::vector<std::string>& columns, const uSize rowCount,
                                           const RetroFuturaGUI::Table::TrackSizing columnSizing, const f32 columnSize,
                                           const std::function<std::string(uSize, uSize)>& cellText)
{
    if(!table)
        return;

    using TrackDefinition = RetroFuturaGUI::Table::TrackDefinition;
    const std::vector<TrackDefinition>
        rowDefinition(rowCount, TrackDefinition { ._Sizing = RetroFuturaGUI::Table::TrackSizing::Fixed, ._Value = _detailRowHeight }),
        columnDefinition(columns.size(), TrackDefinition { ._Sizing = columnSizing, ._Value = columnSize });
    table->SetTrackDefinitions(rowDefinition, columnDefinition);
    table->SetHorizontalHeaderSize(_detailRowHeight + 4.0f);
    table->ShowHorizontalHeader(true);
    table->SetHorizontalHeaderTexts(columns); //after the columns, which its cells come with

    for(uSize column = 0; column < columns.size(); ++column)
        table->SetTrackReadOnly(column, true); //a click selects the row instead of editing the cell

    for(uSize row = 0; row < rowCount; ++row)
    {
        for(uSize column = 0; column < columns.size(); ++column)
            table->SetValue(cellText(row, column), RetroFuturaGUI::TrackIndex { ._Row = row, ._Column = column, ._Layer = 0 }, false);
    }
}