#include "PrefabScene.hpp"
#include <format>
#include <functional>

void DemoApp::PrefabScene::FillScrollTables()
{
    using TrackSizing = RetroFuturaGUI::Table::TrackSizing;
    std::vector<std::string> sheetColumns {};

    for(char letter { 'A' }; letter <= 'Z'; ++letter)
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
        rowDefinition(rowCount, TrackDefinition { ._Sizing = RetroFuturaGUI::Table::TrackSizing::Fixed, ._Value = _rowHeight }),
        columnDefinition(columns.size(), TrackDefinition { ._Sizing = columnSizing, ._Value = columnSize });
    table->SetTrackDefinitions(rowDefinition, columnDefinition);
    table->SetHorizontalHeaderSize(_rowHeight + 4.0f);
    table->ShowHorizontalHeader(true);
    table->SetHorizontalHeaderTexts(columns); //after the columns, which its cells come with

    for(uSize column { 0 }; column < columns.size(); ++column)
        table->SetTrackReadOnly(column, true); //a click selects the row instead of editing the cell

    for(uSize row { 0 }; row < rowCount; ++row)
    {
        for(uSize column { 0 }; column < columns.size(); ++column)
            table->SetValue(cellText(row, column), RetroFuturaGUI::TrackIndex { ._Row = row, ._Column = column, ._Layer = 0 }, false);
    }
}