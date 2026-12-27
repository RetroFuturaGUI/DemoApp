#pragma once
#include "TelevisionScene_p.hpp"
#include <chrono>

namespace DemoApp
{
    /// @brief A console's first screen, which switches how its television shows the app. Widescreen changes at once. Progressive
    ///        scan and the refresh rate go back unless they're kept, as the television may not show the new signal
    class TelevisionScene final : public TelevisionScene_p
    {
    public:
        explicit TelevisionScene(RetroFuturaGUI::Window* parentWindow) : TelevisionScene_p(parentWindow) {}

    privateSlots:
        void SetUp() override;
        void CountDown() override;
        void ToggleWidescreen() override;
        void ToggleProgressiveScan() override;
        void ToggleRefreshRate() override;
        void Keep() override;

    private:
        static constexpr i32 _secondsToKeep { 10 };

        /// @brief Remembers the signal shown now, which is known to work, and asks whether to keep the new one
        void askToKeep(const bool wasProgressiveScan, const u32 previousRefreshRate);
        void stopAsking(std::string_view status);

        bool
            _isAsking { false },
            _wasProgressiveScan { false };
        u32 _previousRefreshRate { 0 };
        i32 _shownSeconds { 0 };
        std::chrono::steady_clock::time_point _askedAt {};
    };
}