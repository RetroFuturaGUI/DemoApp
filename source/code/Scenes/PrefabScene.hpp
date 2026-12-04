#pragma once
#include "PrefabScene_p.hpp"
#include <functional>
#include <string>
#include <vector>

namespace DemoApp
{
    class PrefabScene final : public PrefabScene_p
    {
    public:
        explicit PrefabScene(RetroFuturaGUI::Window* parentWindow) : PrefabScene_p(parentWindow) {}

    privateSlots:
        void FillScrollTables() override;

    private:
        /// @brief Gives a ScrollTable's table its columns, named, its rows and their texts, read-only so a click selects a row
        static void fillScrollTable(RetroFuturaGUI::Table* table, const std::vector<std::string>& columns, const uSize rowCount,
                                    const RetroFuturaGUI::Table::TrackSizing columnSizing, const f32 columnSize,
                                    const std::function<std::string(uSize, uSize)>& cellText);

        static constexpr f32 _rowHeight { 26.0f }; //pixels, the ScrollTables' rows
        static constexpr f32 _sheetColumnWidth { 90.0f }; //pixels
        static constexpr uSize
            _sheetRowCount { 200 },
            _listRowCount { 60 };
    };
}