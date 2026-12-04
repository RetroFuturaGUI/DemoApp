#include "PrefabScene.hpp"
#include "AudioMetadataReader.hpp"
#include "MediaPlayerCode.hpp"
#include "VideoStill.hpp"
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
    showDetails(RetroFuturaGUI::MediaPreview::GetFullDetails(metadata, video));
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

void DemoApp::PrefabScene::showDetails(const RetroFuturaGUI::MediaDetails& details)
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