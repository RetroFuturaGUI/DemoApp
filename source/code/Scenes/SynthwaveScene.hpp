#pragma once
#include "SynthwaveScene_p.hpp"
#include "AudioMetadata.hpp"
#include "AudioPlayback.hpp"
#include "IncludeHelper.hpp"
#include <optional>
#include <string>
#include <string_view>

namespace DemoApp
{
    /// @brief The Synthwave scene
    class SynthwaveScene final : public SynthwaveScene_p
    {
    public:
        explicit SynthwaveScene(RetroFuturaGUI::Window* parentWindow) : SynthwaveScene_p(parentWindow) {}

    privateSlots:
        void FitToScreen() override;

        /// @brief Keeps the backdrop looking the same at any window size
        void FitBackdrop() override;

        /// @brief Hides the cassette's label until a track is opened, and has the histogram show the playback's frequency bands
        void SetUpCassette() override;

        /// @brief Turns the reels while the track plays and holds them otherwise, and has the Play/Pause button show what a
        ///        click does, also once the track ends by itself
        void FollowPlayback() override;

        /// @brief Lets the user pick a track in the file explorer, and plays it
        void OpenTrack() override;

        /// @brief Holds the track while it plays and resumes it otherwise. Opens one while there is none
        void PlayOrPause() override;

        /// @brief Stops the track and goes back to its start
        void StopTrack() override;

    private:
        /// @brief Keeps the eye as many of the backdrop's units in front of its center, whatever the backdrop's scale
        void keepEyeDistance();

        /// @brief Rounds a square of the backdrop to a disc at the size it is laid out in. The corner radii count in pixels
        static void roundDisc(const RetroFuturaGUI::WidgetReference<RetroFuturaGUI::SeparatorLine>& disc);

        /// @brief Hides the cassette's label until a track is opened, and keeps where the markup places its lines
        void setUpLabel();

        /// @brief Binds the histogram to the playback's frequency bands once; they change in place with every frame
        void bindSpectrum();

        /// @brief Plays the file from its start in place of the track before, and shows it on the cassette's label. Plays
        ///        nothing when it can't be opened
        void playTrack(const std::string& path);

        /// @brief Shows the track on the cassette's label. Its cover art, its title, else the file's name, and its artist,
        ///        album and year, leaving out what it lacks
        void showTrack(const std::string& path);

        /// @brief Shows the track's cover art on the label, or hides the Image when it has none
        /// @return Whether it shows one
        bool showCoverArt(const std::optional<RetroFuturaGUI::AudioMetadata>& metadata);

        /// @brief Places the label's lines beside the cover art, or without one from where it starts
        void placeLines(const bool hasCoverArt);

        /// @brief Sizes the label's text with the backdrop, as the cassette grows and shrinks with it
        void fitLabelText();

        /// @brief Shows the text on one of the label's lines
        static void setLine(const RetroFuturaGUI::WidgetReference<RetroFuturaGUI::Label>& line, std::string_view text);

        /// @brief Sets a line's font size in pixels, unless it has it already
        static void fitFontSize(const RetroFuturaGUI::WidgetReference<RetroFuturaGUI::Label>& line, const f32 fontSize);

        /// @brief The line's placement stretched to start at left, keeping where it ends
        static RetroFuturaGUI::EnvironmentPlacement widenToLeft(RetroFuturaGUI::EnvironmentPlacement line, const f32 left);

        /// @brief The file's name without its folder and extension. UTF-8
        static std::string getFileTitle(const std::string& path);

        /// @brief The track's artist, album and year joined by bullets, leaving out what it lacks. Empty when it has none
        static std::string getTrackDetails(const RetroFuturaGUI::AudioMetadata& metadata);

        /// @brief Turns both reels, or holds them where they are
        void turnReels(const bool isTurning);

        /// @brief On Android, has the cassette sway around the view's middle, further from the eye so it fits a phone's narrow
        ///        screen. The controls beside it on the desktop lie below it there
        void fitCassetteToScreen();

        /// @brief On Android, squares the corners that follow the window's, which the whole screen doesn't round
        void squareCorners();

        /// @brief Shows the pause icon on the Play/Pause button while the track plays, the play icon otherwise
        void showPlayPause(const bool isPlaying);

        /// @brief Where the file explorer starts. At the track opened last, else in the user's music folder. UTF-8
        std::string getStartPath() const;

        /// @brief Turns a reel, or holds it where it is. The markup gives it its turn
        static void turnReel(const RetroFuturaGUI::ModelMeshReference& reel, const bool isTurning);

        /// @brief Gives one Play/Pause button its icon. Each platform has one of them. Controls' on the desktop, MobileTransport's on Android
        static void showPlayPauseOn(const RetroFuturaGUI::WidgetReference<RetroFuturaGUI::Button>& button, std::string_view iconPath);

        static constexpr f32 _eyeDistance { 2.5f }; //in the backdrop's units. The markup's depths count on it

        //The Play/Pause button's icons as the built app finds them; the markup starts it with the play icon
        static constexpr std::string_view
            _playIconPath { "Assets/Images/play.svg" },
            _pauseIconPath { "Assets/Images/pause.svg" };

        //The label's font sizes in the backdrop's units, after the mock-up. The title's cap height about a third of its line
        static constexpr f32
            _titleFontSize { 0.028f },
            _detailsFontSize { 0.023f };
        static constexpr i32 _coverArtSide { 512 }; //pixels the cover art is decoded at, at most

        RetroFuturaGUI::AudioPlayback _audioPlayback {};
        RetroFuturaGUI::EnvironmentPlacement
            _titlePlacement {},
            _detailsPlacement {}; //as the markup places the lines beside the cover art
        std::string _trackPath {}; //UTF-8. Empty until a track was opened
        bool _isShownPlaying { false }; //what the reels and the Play/Pause button show
    };
}