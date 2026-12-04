#pragma once
#include "PrefabScene_p.hpp"
#include "AudioMetadata.hpp"
#include "VideoMetadata.hpp"
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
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
        /// @brief The fields and their values, in the order they are listed
        using Details = std::vector<std::pair<std::string, std::string>>;

        /// @brief Shows the metadata of the file the MediaPlayer opened: its title, else its file's name, every field it has
        ///        and the cover art of a song
        void showMetadata(const std::string& path);

        /// @brief Shows the cover art in the metadata, or hides it when there is none
        void showCoverArt(const std::optional<RetroFuturaGUI::AudioMetadata>& metadata);

        /// @brief Lists the details in the Details table, one field a row
        void showDetails(const Details& details);

        static void setLine(const RetroFuturaGUI::WidgetReference<RetroFuturaGUI::Label>& line, std::string_view text);

        /// @brief The file's name without its folder and extension, UTF-8
        static std::string getFileTitle(const std::string& path);

        /// @brief The tags first, then what the sound or the video is like, then every other tag the file carries
        static Details getDetails(const std::optional<RetroFuturaGUI::AudioMetadata>& metadata, const std::optional<RetroFuturaGUI::VideoMetadata>& video);

        /// @brief Title, artist, album artist, album, composer, genre, date, track, disc and comment
        static void addTagDetails(Details& details, const RetroFuturaGUI::AudioMetadata& metadata);

        /// @brief Length, format, codec, sample rate, bit depth, channels, bit rate, cover art, chapters and loop
        static void addAudioDetails(Details& details, const RetroFuturaGUI::AudioMetadata& metadata);

        /// @brief Length, pixels, frame rate, video and audio codecs, bit rate and container
        static void addVideoDetails(Details& details, const RetroFuturaGUI::VideoMetadata& video);

        /// @brief The tags addTagDetails doesn't show, under the names the file gives them
        static void addOtherTags(Details& details, const RetroFuturaGUI::AudioMetadata& metadata);

        /// @brief Adds the field unless its value is empty
        static void addDetail(Details& details, std::string_view field, std::string value);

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