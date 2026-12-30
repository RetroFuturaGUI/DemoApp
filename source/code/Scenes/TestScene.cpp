#include "TestScene.hpp"
#include <format>
#include <string>
#include <vector>

namespace
{
    //Goose's host connects the button itself and writes the label, after the frame the click came in. Counting here too would show this text for that one frame first
#if defined(ROUX_BINDING_GOOSE)
    constexpr bool IsCountedByHost { true };
#else
    constexpr bool IsCountedByHost { false };
#endif
}

void DemoApp::TestScene::CountClick()
{
    if(!_countLabel)
        return;

    if constexpr(IsCountedByHost)
    {
        return;
    }
    else
    {
        ++_clickCount;
        _countLabel->GetText().SetString(std::format("Clicked {} times!", _clickCount), false);
    }
}

void DemoApp::TestScene::FillRows()
{
    if(!_rowBox)
        return;

    if(0 < _rowBox->GetItemCount())
        return;

    if(RetroFuturaGUI::Label* label { _rowBox->AddItem<RetroFuturaGUI::Label>("Plain") })
        label->GetText().SetString("Plain text", false);

    if(RetroFuturaGUI::Button* button { _rowBox->AddItem<RetroFuturaGUI::Button>("Count") })
    {
        button->GetText().SetString("Click me too", false);
        button->Connect_OnClick([this]() { CountClick(); }, false);
    }

    if(RetroFuturaGUI::CheckBox* checkBox { _rowBox->AddItem<RetroFuturaGUI::CheckBox>("Check") })
        checkBox->SetValue(true, false);

    if(RetroFuturaGUI::Slider* slider { _rowBox->AddItem<RetroFuturaGUI::Slider>("Level") })
    {
        slider->SetMinValue<f32>(0.0f);
        slider->SetMaxValue<f32>(1.0f);
        slider->SetValue<f32>(0.4f, false);
        slider->Connect_OnValueChanged([this, slider]()
        {
            if(!_level)
                return;

            _level->SetValue<f32>(slider->GetValue<f32>(), false);
        }, false);
    }

    _level = _rowBox->AddItem<RetroFuturaGUI::ProgressBar>("LevelBar");

    if(_level)
    {
        _level->SetMinValue<f32>(0.0f);
        _level->SetMaxValue<f32>(1.0f);
        _level->SetValue<f32>(0.4f, false);
        _level->GetGraph().Show(true);
    }

    if(RetroFuturaGUI::TextBox* textBox { _rowBox->AddItem<RetroFuturaGUI::TextBox>("Note") })
        textBox->GetText().SetString("Type here", false);

    if(RetroFuturaGUI::ExtendedComboBox* rows { _rowBox->AddItem<RetroFuturaGUI::ExtendedComboBox>("More") })
    {
        rows->GetPreview().SetString("More rows", false);
        rows->SetDropDownPosition(RetroFuturaGUI::IDropDown::DropDownPosition::Top);

        if(RetroFuturaGUI::Label* label { rows->AddItem<RetroFuturaGUI::Label>("First") })
            label->GetText().SetString("First", false);

        if(RetroFuturaGUI::Button* button { rows->AddItem<RetroFuturaGUI::Button>("Second") })
        {
            button->GetText().SetString("Count here", false);
            button->Connect_OnClick([this]() { CountClick(); }, false);
        }
    }

    if(RetroFuturaGUI::ComboBox* choices { _rowBox->AddItem<RetroFuturaGUI::ComboBox>("Choice") })
    {
        choices->AddItem("Apple");
        choices->AddItem("Pear");
        choices->SetDropDownPosition(RetroFuturaGUI::IDropDown::DropDownPosition::Top);
    }

    const RetroFuturaGUI::AxisDefinition halves { ._RowDefinition = { 1.0f }, ._ColumnDefinition = { 0.5f, 0.5f }, ._LayerDefinition = { 1.0f } };
    RetroFuturaGUI::Prefab* pair { _rowBox->AddItem<RetroFuturaGUI::Prefab>("Pair", halves) };

    if(!pair)
        return;

    for(i32 change : { -1, 1 })
    {
        RetroFuturaGUI::Button* button { pair->AddWidget<RetroFuturaGUI::Button>(0 > change ? "Less" : "More", { ._Column = 0 > change ? 0u : 1u }) };

        if(!button)
            continue;

        button->GetText().SetFontFamily("Arial", 16.0f, RetroFuturaGUI::FontSizeUnit::Pixels, PlatformBridge::Fonts::Slant::Roman, PlatformBridge::Fonts::Weight::Normal);
        button->GetText().SetString(0 > change ? "Less" : "More", false);
        button->Connect_OnClick([this, change]() { changeAmount(change); }, false);
    }
}

void DemoApp::TestScene::FillTable()
{
    RetroFuturaGUI::Table* table { _kindTable.Get() };

    if(!table)
        return;

    using TrackDefinition = RetroFuturaGUI::Table::TrackDefinition;
    using TrackSizing = RetroFuturaGUI::Table::TrackSizing;
    using TrackIndex = RetroFuturaGUI::TrackIndex;
    std::vector<TrackDefinition> rows(4, TrackDefinition { ._Sizing = TrackSizing::Fixed, ._Value = _tableRowHeight });
    rows.push_back(TrackDefinition { ._Sizing = TrackSizing::Fixed, ._Value = _pictureRowHeight });
    const std::vector<TrackDefinition> columns(2, TrackDefinition { ._Sizing = TrackSizing::Star, ._Value = 1.0f });
    table->SetTrackDefinitions(rows, columns);
    table->SetHorizontalHeaderSize(_tableRowHeight);
    table->ShowHorizontalHeader(true);
    table->SetHorizontalHeaderTexts({ "Kind", "Cell" });
    table->SetTrackReadOnly(0, true); //so a confirmed row edits its second cell.

    const std::vector<std::string> kinds { "Text", "Number", "CheckBox", "Color", "Picture" };

    for(uSize row { 0 }; row < kinds.size(); ++row)
        table->SetValue(kinds[row], TrackIndex { ._Row = row, ._Column = 0, ._Layer = 0 }, false);

    table->SetValue("Type here", TrackIndex { ._Row = 0, ._Column = 1, ._Layer = 0 }, false);
    table->SetValue("0", TrackIndex { ._Row = 1, ._Column = 1, ._Layer = 0 }, false); //only a text cell takes a number.
    table->SetValue(42, TrackIndex { ._Row = 1, ._Column = 1, ._Layer = 0 }, false);
    table->SetValue(true, TrackIndex { ._Row = 2, ._Column = 1, ._Layer = 0 }, false);
    table->SetTableWidget(RetroFuturaGUI::Vector4(0.02f, 0.48f, 0.96f, 1.0f), TrackIndex { ._Row = 3, ._Column = 1, ._Layer = 0 }, false);
    table->SetValue(RetroFuturaGUI::ResourceManager::GetTexture("Resources/Images/AlphaTest.png"), TrackIndex { ._Row = 4, ._Column = 1, ._Layer = 0 });
}

void DemoApp::TestScene::ShowPickedRow()
{
    if(!_rowBox)
        return;

    _rowBox->GetPreview().SetString(std::format("Row {} picked", _rowBox->GetSelectedIndex() + 1), false);
}

void DemoApp::TestScene::changeAmount(const i32 change)
{
    if(!_countLabel)
        return;

    _amount += change;
    _countLabel->GetText().SetString(std::format("Amount {}", _amount), false);
}