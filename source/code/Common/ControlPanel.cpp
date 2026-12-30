#include "ControlPanel.hpp"
#include "FontManager.hpp"
#include "LabeledCheckBox_prefab.hpp"
#include "TextLayout.hpp"
#include <format>
#include <utility>

namespace
{
#if defined(TARGET_PLATFORM_GAMECUBE) //a television's few lines need small gaps and text no smaller than this
    constexpr f32
        CaptionColumn { 0.44f }, //wide enough for "Shadow distance"
        ControlColumn { 0.42f },
        RowPadding { 2.0f },
        CaptionFontSize { 16.0f },
        ColorCaptionColumn { 0.64f }; //wide enough for "Brightness"
    constexpr RetroFuturaGUI::FontSizeUnit CaptionFontUnit { RetroFuturaGUI::FontSizeUnit::Pixels };
#else
    constexpr f32
        CaptionColumn { 0.4f },
        ControlColumn { 0.46f },
        RowPadding { 3.0f },
        CaptionFontSize { 13.0f },
        ColorCaptionColumn { 0.5f };
    constexpr RetroFuturaGUI::FontSizeUnit CaptionFontUnit { RetroFuturaGUI::FontSizeUnit::Points };
#endif

    constexpr f32 ValueColumn { 0.14f }; //the last of a page's columns after the caption and the control

    void styleCaption(RetroFuturaGUI::WidgetText& text, std::string_view string, const RetroFuturaGUI::TextAlignment alignment)
    {
        text.SetString(string, false);
        text.SetFontSize(CaptionFontSize, CaptionFontUnit);
        text.SetAlignment(alignment);
        text.SetPadding(4.0f);
    }

    void captionCheckBox(RetroFuturaGUI::Button* caption, std::string_view string)
    {
        if(!caption)
            return;

        styleCaption(caption->GetText(), string, RetroFuturaGUI::TextAlignment::Left);
    }

    std::string formatValue(const f32 value, const u32 decimals)
    {
        return std::format("{:.{}f}", value, decimals);
    }
}

void DemoApp::StyleComboBoxText(RetroFuturaGUI::ComboBox& comboBox)
{
    comboBox.GetItemText().SetFontFamily(RetroFuturaGUI::FontManager::GetDefaultFontFamily(), CaptionFontSize, CaptionFontUnit, PlatformBridge::Fonts::Slant::Roman, PlatformBridge::Fonts::Weight::Normal);
    comboBox.GetItemText().SetAlignment(RetroFuturaGUI::TextAlignment::Left);
    comboBox.GetItemText().SetPadding(6.0f);
}

DemoApp::ControlPage::ControlPage(RetroFuturaGUI::Lasagna* lasagna, const u32 rowCount)
    : _lasagna(lasagna), _rowCount(rowCount)
{
}

RetroFuturaGUI::Slider* DemoApp::ControlPage::AddSlider(std::string_view caption, const f32 min, const f32 max, const f32 value, const u32 decimals, std::function<void(f32)> onChange)
{
    if(!_lasagna)
        return nullptr;

    u32 row { 0 };

    if(!takeRows(1, row))
        return nullptr;

    addCaption(caption, row);

    RetroFuturaGUI::Slider* slider { _lasagna->AddWidget<RetroFuturaGUI::Slider>(nextName("Slider"), RetroFuturaGUI::CellPlacement { ._Row = row, ._Column = 1, ._Padding = RowPadding }) };

    if(!slider)
        return nullptr;

    RetroFuturaGUI::Label* valueLabel { _lasagna->AddWidget<RetroFuturaGUI::Label>(nextName("Value"), RetroFuturaGUI::CellPlacement { ._Row = row, ._Column = 2 }) };

    if(valueLabel)
        styleCaption(valueLabel->GetText(), formatValue(value, decimals), RetroFuturaGUI::TextAlignment::Right);

    slider->SetMinValue<f32>(min);
    slider->SetMaxValue<f32>(max);
    slider->SetValue<f32>(value, false);
    slider->Connect_OnValueChanged([slider, valueLabel, decimals, onChange = std::move(onChange)]()
    {
        const f32 current { slider->GetValue<f32>() };

        if(valueLabel)
            valueLabel->GetText().SetString(formatValue(current, decimals), false);

        if(onChange)
            onChange(current);
    }, false);

    return slider;
}

RetroFuturaGUI::CheckBox* DemoApp::ControlPage::AddCheckBox(std::string_view caption, const bool value, std::function<void(bool)> onChange)
{
    if(!_lasagna)
        return nullptr;

    u32 row { 0 };

    if(!takeRows(1, row))
        return nullptr;

    //The box with its caption beside it, across the whole row: a click on the caption toggles it too
    const RetroFuturaGUI::Prefabs::LabeledCheckBox labeled { RetroFuturaGUI::Prefabs::LabeledCheckBox::Build(*_lasagna, nextName("CheckBox"), RetroFuturaGUI::CellPlacement { ._Row = row, ._Column = 0, ._ColSpan = 3 }) };
    RetroFuturaGUI::CheckBox* checkBox { labeled._Box.Get() };

    if(!checkBox)
        return nullptr;

    captionCheckBox(labeled._Caption.Get(), caption);
    checkBox->SetValue(value, false);
    checkBox->Connect_OnValueChanged([checkBox, onChange = std::move(onChange)]()
    {
        if(onChange)
            onChange(checkBox->GetValue());
    }, false);

    return checkBox;
}

RetroFuturaGUI::ComboBox* DemoApp::ControlPage::AddComboBox(std::string_view caption, std::span<const std::string_view> items, const uSize index, std::function<void(uSize)> onChange)
{
    if(!_lasagna)
        return nullptr;

    u32 row { 0 };

    if(!takeRows(1, row))
        return nullptr;

    addCaption(caption, row);

    RetroFuturaGUI::ComboBox* comboBox { _lasagna->AddWidget<RetroFuturaGUI::ComboBox>(nextName("ComboBox"), RetroFuturaGUI::CellPlacement { ._Row = row, ._Column = 1, ._ColSpan = 2, ._Padding = RowPadding }) };

    if(!comboBox)
        return nullptr;

    DemoApp::StyleComboBoxText(*comboBox);
    comboBox->SetItems(items, false);
    comboBox->SetIndex(index, false);
    comboBox->Connect_OnIndexChanged([comboBox, onChange = std::move(onChange)]()
    {
        if(onChange)
            onChange(comboBox->GetSelectedIndex());
    }, false);

    return comboBox;
}

RetroFuturaGUI::ColorPicker* DemoApp::ControlPage::AddColorPicker(std::string_view caption, const RetroFuturaGUI::Vector4& color, const u32 rowSpan, std::function<void(const RetroFuturaGUI::Vector4&)> onChange)
{
    if(!_lasagna)
        return nullptr;

    u32 row { 0 };

    if(!takeRows(rowSpan, row))
        return nullptr;

    addCaption(caption, row);

    RetroFuturaGUI::ColorPicker* picker { _lasagna->AddWidget<RetroFuturaGUI::ColorPicker>(nextName("ColorPicker"), RetroFuturaGUI::CellPlacement { ._Row = row, ._Column = 1, ._RowSpan = rowSpan, ._Padding = RowPadding }) };

    if(!picker)
        return nullptr;

    RetroFuturaGUI::ColorPreview* preview { _lasagna->AddWidget<RetroFuturaGUI::ColorPreview>(nextName("ColorPreview"), RetroFuturaGUI::CellPlacement { ._Row = row + 1, ._Column = 2, ._RowSpan = 1 < rowSpan ? rowSpan - 1 : 1, ._Padding = RowPadding }) };

    //The circle picks hue and saturation; value and alpha get sliders under the caption, where the picker's rows leave room
    const ColorSliders sliders { 2 < rowSpan ? addColorSliders(*picker, row + 1, rowSpan - 1) : ColorSliders {} };

    picker->EnableAlpha(true, false);
    picker->SetColor(color, false);

    if(preview)
        preview->SetPreviewColor(color);

    followPicker(*picker, sliders);

    picker->Connect_OnColorChanged([picker, preview, sliders, onChange = std::move(onChange)]()
    {
        const RetroFuturaGUI::Vector4 picked { picker->GetColorRGBAF() };

        if(preview)
            preview->SetPreviewColor(picked);

        followPicker(*picker, sliders);

        if(onChange)
            onChange(picked);
    }, false);

    return picker;
}

DemoApp::ControlPage::ColorSliders DemoApp::ControlPage::addColorSliders(RetroFuturaGUI::ColorPicker& picker, const u32 row, const u32 rowSpan)
{
    if(!_lasagna)
        return {};

    const RetroFuturaGUI::AxisDefinition axis
    {
        ._RowDefinition = { 0.5f, 0.5f },
        ._ColumnDefinition = { ColorCaptionColumn, 1.0f - ColorCaptionColumn },
        ._LayerDefinition = { 1.0f }
    };
    RetroFuturaGUI::Lasagna* lasagna { _lasagna->AddWidget<RetroFuturaGUI::Lasagna>(nextName("ColorSliders"), RetroFuturaGUI::CellPlacement { ._Row = row, ._Column = 0, ._RowSpan = rowSpan }, axis) };

    if(!lasagna)
        return {};

    const auto addSlider = [this, lasagna, &picker](std::string_view caption, const u32 sliderRow, const bool isAlpha) -> RetroFuturaGUI::Slider*
    {
        RetroFuturaGUI::Label* label { lasagna->AddWidget<RetroFuturaGUI::Label>(nextName("Caption"), RetroFuturaGUI::CellPlacement { ._Row = sliderRow, ._Column = 0 }) };

        if(label)
            styleCaption(label->GetText(), caption, RetroFuturaGUI::TextAlignment::Right);

        RetroFuturaGUI::Slider* slider { lasagna->AddWidget<RetroFuturaGUI::Slider>(nextName("Slider"), RetroFuturaGUI::CellPlacement { ._Row = sliderRow, ._Column = 1, ._Padding = RowPadding }) };

        if(!slider)
            return nullptr;

        slider->SetMinValue<f32>(0.0f);
        slider->SetMaxValue<f32>(1.0f);
        slider->Connect_OnValueChanged([slider, &picker, isAlpha]()
        {
            //The picker emits its change, which moves the slider again to where it already is, without a signal
            if(isAlpha)
                picker.SetAlpha(slider->GetValue<f32>(), true);
            else
                picker.SetBrightness(slider->GetValue<f32>(), true);
        }, false);

        return slider;
    };

    return ColorSliders { ._Brightness = addSlider("Brightness", 0, false), ._Alpha = addSlider("Alpha", 1, true) };
}

void DemoApp::ControlPage::followPicker(const RetroFuturaGUI::ColorPicker& picker, const ColorSliders& sliders)
{
    if(sliders._Brightness)
        sliders._Brightness->SetValue<f32>(picker.GetBrightness(), false);

    if(sliders._Alpha)
        sliders._Alpha->SetValue<f32>(picker.GetAlpha(), false);
}

RetroFuturaGUI::Button* DemoApp::ControlPage::AddButton(std::string_view caption, std::function<void()> onClick)
{
    if(!_lasagna)
        return nullptr;

    u32 row { 0 };

    if(!takeRows(1, row))
        return nullptr;

    RetroFuturaGUI::Button* button { _lasagna->AddWidget<RetroFuturaGUI::Button>(nextName("Button"), RetroFuturaGUI::CellPlacement { ._Row = row, ._Column = 1, ._ColSpan = 2, ._Padding = RowPadding }) };

    if(!button)
        return nullptr;

    styleCaption(button->GetText(), caption, RetroFuturaGUI::TextAlignment::Center);
    button->Connect_OnClick(std::move(onClick), false);
    return button;
}

RetroFuturaGUI::Label* DemoApp::ControlPage::AddReadout(std::string_view text)
{
    if(!_lasagna)
        return nullptr;

    u32 row { 0 };

    if(!takeRows(1, row))
        return nullptr;

    RetroFuturaGUI::Label* label { _lasagna->AddWidget<RetroFuturaGUI::Label>(nextName("Readout"), RetroFuturaGUI::CellPlacement { ._Row = row, ._Column = 0, ._ColSpan = 3 }) };

    if(!label)
        return nullptr;

    styleCaption(label->GetText(), text, RetroFuturaGUI::TextAlignment::Left);
    return label;
}

void DemoApp::ControlPage::SkipRow()
{
    u32 row { 0 };
    takeRows(1, row);
}

RetroFuturaGUI::Lasagna* DemoApp::ControlPage::GetLasagna() const
{
    return _lasagna;
}

bool DemoApp::ControlPage::takeRows(const u32 rowSpan, u32& outRow)
{
    if(_nextRow + rowSpan > _rowCount)
        return false;

    outRow = _nextRow;
    _nextRow += rowSpan;
    return true;
}

void DemoApp::ControlPage::addCaption(std::string_view caption, const u32 row)
{
    if(!_lasagna)
        return;

    RetroFuturaGUI::Label* label { _lasagna->AddWidget<RetroFuturaGUI::Label>(nextName("Caption"), RetroFuturaGUI::CellPlacement { ._Row = row, ._Column = 0 }) };

    if(!label)
        return;

    styleCaption(label->GetText(), caption, RetroFuturaGUI::TextAlignment::Left);
}

std::string DemoApp::ControlPage::nextName(std::string_view kind)
{
    return std::format("{}{}", kind, _nameCount++);
}

void DemoApp::ControlPanel::Build(RetroFuturaGUI::Lasagna* controls, std::span<const std::string_view> pageNames, const u32 rowsPerPage)
{
    if(!controls)
        return;

    if(pageNames.empty() || 0 == rowsPerPage)
        return;

    _pageChoice = controls->AddWidget<RetroFuturaGUI::ComboBox>("PageChoice", RetroFuturaGUI::CellPlacement { ._Row = 0, ._Column = 0, ._Padding = RowPadding });

    if(_pageChoice)
    {
        DemoApp::StyleComboBoxText(*_pageChoice);
        _pageChoice->SetItems(pageNames, false);
        _pageChoice->SetMaxVisibleItemCount(pageNames.size()); //every page in view; the list shows no sign of more past its eighth
        _pageChoice->SetIndex(0, false);        _pageChoice->Connect_OnIndexChanged([this]() { ShowPage(_pageChoice->GetSelectedIndex()); }, false);
    }

    //Each page on a layer of its own in the one cell; only the shown one draws and takes input. The layers lie a pixel apart
    const RetroFuturaGUI::AxisDefinition pagesAxis
    {
        ._RowDefinition = { 1.0f },
        ._ColumnDefinition = { 1.0f },
        ._LayerDefinition = std::vector<f32>(pageNames.size(), 1.0f / static_cast<f32>(pageNames.size()))
    };
    _pages = controls->AddWidget<RetroFuturaGUI::Lasagna>("Pages", RetroFuturaGUI::CellPlacement { ._Row = 1, ._Column = 0, ._ColSpan = 2 }, pagesAxis);

    if(!_pages)
        return;

    const RetroFuturaGUI::AxisDefinition pageAxis
    {
        ._RowDefinition = std::vector<f32>(rowsPerPage, 1.0f / static_cast<f32>(rowsPerPage)),
        ._ColumnDefinition = { CaptionColumn, ControlColumn, ValueColumn },
        ._LayerDefinition = { 1.0f }
    };

    for(uSize index { 0 }; index < pageNames.size(); ++index)
    {
        std::string name { std::format("Page{}", index) };
        RetroFuturaGUI::Lasagna* page { _pages->AddWidget<RetroFuturaGUI::Lasagna>(name, RetroFuturaGUI::CellPlacement { ._Layer = static_cast<u32>(index) }, pageAxis) };
        _pageList.emplace_back(page, rowsPerPage);
        _pageNames.push_back(std::move(name));
    }

    ShowPage(0);
}

DemoApp::ControlPage& DemoApp::ControlPanel::GetPage(const uSize index)
{
    if(index >= _pageList.size())
        return _emptyPage;

    return _pageList[index];
}

void DemoApp::ControlPanel::ShowPage(const uSize index)
{
    if(!_pages)
        return;

    for(uSize page { 0 }; page < _pageNames.size(); ++page)
        _pages->ShowWidget(_pageNames[page], page == index);
}