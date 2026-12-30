#pragma once
#include "Table.hpp"
#include "IncludeHelper.hpp"
#include <functional>
#include <string>
#include <vector>

namespace DemoApp
{
    /// @brief Fills the tables of the Prefabs scenes. PrefabScene and TelevisionPrefabScene show the same ones (only their sizes differ)
    class SampleTables
    {
    public:
        /// @brief Names each cell by its column and row, as in a spreadsheet: A1, B1
        /// @param columnCount Up to 26, one per letter.
        static void FillSheet(RetroFuturaGUI::Table* table, const uSize rowCount, const uSize columnCount);

        /// @brief Two columns as wide as the table: an item and its number squared
        static void FillList(RetroFuturaGUI::Table* table, const uSize rowCount);

    private:
        /// @brief Gives a table its columns, named, its rows and their texts, read-only so a click selects a row
        static void fill(RetroFuturaGUI::Table* table, const std::vector<std::string>& columns, const uSize rowCount,
                         const RetroFuturaGUI::Table::TrackSizing columnSizing, const f32 columnSize,
                         const std::function<std::string(uSize, uSize)>& cellText);

        static constexpr uSize _letterCount { 26 };
        static constexpr f32
            _rowHeight { 26.0f }, //pixels
            _sheetColumnWidth { 90.0f }; //pixels
    };
}