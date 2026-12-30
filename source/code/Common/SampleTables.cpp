#include "SampleTables.hpp"
#include <algorithm>
#include <format>

void DemoApp::SampleTables::FillSheet(RetroFuturaGUI::Table* table, const uSize rowCount, const uSize columnCount)
{
    std::vector<std::string> columns {};

    for(uSize column { 0 }; column < std::min(columnCount, _letterCount); ++column)
        columns.emplace_back(1, static_cast<char>('A' + column));

    fill(table, columns, rowCount, RetroFuturaGUI::Table::TrackSizing::Fixed, _sheetColumnWidth, [&columns](const uSize row, const uSize column)
        {
            return std::format("{}{}", columns[column], row + 1);
        });
}

void DemoApp::SampleTables::FillList(RetroFuturaGUI::Table* table, const uSize rowCount)
{
    fill(table, { "Item", "Square" }, rowCount, RetroFuturaGUI::Table::TrackSizing::Star, 1.0f, [](const uSize row, const uSize column)
        {
            return 0 == column ? std::format("Item {}", row + 1) : std::format("{}", (row + 1) * (row + 1));
        });
}

void DemoApp::SampleTables::fill(RetroFuturaGUI::Table* table, const std::vector<std::string>& columns, const uSize rowCount,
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