#pragma once
#include "PrefabScene_p.hpp"
#include "AudioMetadata.hpp"
#include "MediaPreview.hpp"
#include "VideoMetadata.hpp"
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace DemoApp
{
    class PrefabScene final : public PrefabScene_p
    {
    public:
        explicit PrefabScene(RetroFuturaGUI::Window* parentWindow) : PrefabScene_p(parentWindow) {}

    privateSlots:
        void FillScrollTables() override;
        void FollowMediaPlayer() override;

    private:
        /// @brief Shows the metadata of the file the MediaPlayer opened: its title, else its file's name, every field it has
        ///        and the cover art of a song
        void showMetadata(const std::string& path);

        /// @brief Shows the cover art in the metadata, or hides it when there is none
        void showCoverArt(const std::optional<RetroFuturaGUI::AudioMetadata>& metadata);

        /// @brief Lists the details in the Details table, one field a row
        void showDetails(const RetroFuturaGUI::MediaDetails& details);

        static void setLine(const RetroFuturaGUI::WidgetReference<RetroFuturaGUI::Label>& line, std::string_view text);

        /// @brief The file's name without its folder and extension, UTF-8
        static std::string getFileTitle(const std::string& path);

        /// @brief Gives a ScrollTable's table its columns, named, its rows and their texts, read-only so a click selects a row
        static void fillScrollTable(RetroFuturaGUI::Table* table, const std::vector<std::string>& columns, const uSize rowCount,
                                    const RetroFuturaGUI::Table::TrackSizing columnSizing, const f32 columnSize,
                                    const std::function<std::string(uSize, uSize)>& cellText);

        static constexpr i32 _coverArtSide { 512 }; //pixels the cover art is decoded at, at most
        static constexpr f32 _detailRowHeight { 26.0f }; //pixels, the metadata's rows and the ScrollTables'
        static constexpr f32 _sheetColumnWidth { 90.0f }; //pixels
        static constexpr uSize
            _sheetRowCount { 200 },
            _listRowCount { 60 };
    };
}