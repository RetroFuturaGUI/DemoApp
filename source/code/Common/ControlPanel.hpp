#pragma once
#include "Button.hpp"
#include "CheckBox.hpp"
#include "ColorPicker.hpp"
#include "ColorPreview.hpp"
#include "ComboBox.hpp"
#include "IncludeHelper.hpp"
#include "Label.hpp"
#include "Lasagna.hpp"
#include "Slider.hpp"
#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace DemoApp
{
    /// @brief One page of a ControlPanel
    class ControlPage
    {
    public:
        ControlPage(RetroFuturaGUI::Lasagna* lasagna, const u32 rowCount);

        /// @brief A slider from min to max, its value shown with the given decimals. onChange gets the value as it moves
        RetroFuturaGUI::Slider* AddSlider(std::string_view caption, const f32 min, const f32 max, const f32 value, const u32 decimals, std::function<void(f32)> onChange);

        /// @brief A check box. onChange gets whether it is checked
        RetroFuturaGUI::CheckBox* AddCheckBox(std::string_view caption, const bool value, std::function<void(bool)> onChange);

        /// @brief A combo box of the items, the index-th selected. onChange gets the selected index
        RetroFuturaGUI::ComboBox* AddComboBox(std::string_view caption, std::span<const std::string_view> items, const uSize index, std::function<void(uSize)> onChange);

        /// @brief A color picker over rowSpan rows, with a preview of the picked color beside it and, from 3 rows on, sliders
        ///        for its value and alpha under the caption, which the circle doesn't pick. onChange gets the color. Setting
        ///        the color from code, emit the change, so the preview and the sliders follow
        RetroFuturaGUI::ColorPicker* AddColorPicker(std::string_view caption, const RetroFuturaGUI::Vector4& color, const u32 rowSpan, std::function<void(const RetroFuturaGUI::Vector4&)> onChange);

        /// @brief A button across the control and value columns
        RetroFuturaGUI::Button* AddButton(std::string_view caption, std::function<void()> onClick);

        /// @brief A line of text across the whole row, for read-outs
        RetroFuturaGUI::Label* AddReadout(std::string_view text);

        /// @brief Leaves a row empty
        void SkipRow();

        RetroFuturaGUI::Lasagna* GetLasagna() const;

    private:
        /// @brief The sliders beside a color picker for what its circle doesn't pick
        struct ColorSliders
        {
            RetroFuturaGUI::Slider
                * _Brightness { nullptr },
                * _Alpha { nullptr };
        };

        /// @brief Adds a value and an alpha slider, captioned, over rowSpan rows of the caption column, each setting the picker's
        ColorSliders addColorSliders(RetroFuturaGUI::ColorPicker& picker, const u32 row, const u32 rowSpan);

        /// @brief Shows the picker's value and alpha on its sliders, without their signals
        static void followPicker(const RetroFuturaGUI::ColorPicker& picker, const ColorSliders& sliders);

        /// @brief Takes the next rowSpan rows. false when the page is full
        bool takeRows(const u32 rowSpan, u32& outRow);

        /// @brief The caption on the left of a row
        void addCaption(std::string_view caption, const u32 row);

        /// @brief A name no other widget on the page has
        std::string nextName(std::string_view kind);

        RetroFuturaGUI::Lasagna* _lasagna { nullptr };
        u32
            _rowCount { 0 },
            _nextRow { 0 },
            _nameCount { 0 };
    };

    /// @brief The controls of a test scene: a combo box choosing the shown page, and the pages, stacked on layers of their own
    ///        in one cell so only the chosen one shows. Built into the scene's Controls Lasagna, whose markup has two rows (the
    ///        page choice and a free cell on its right, for the Back button, then the pages) and two columns
    class ControlPanel
    {
    public:
        /// @brief Builds the page choice and one page per name into the Controls Lasagna, the first page shown
        void Build(RetroFuturaGUI::Lasagna* controls, std::span<const std::string_view> pageNames, const u32 rowsPerPage);

        /// @brief The page at the index, in the order of the names given to Build. The page holds no Lasagna when the index is
        ///        out of range or Build couldn't build it
        ControlPage& GetPage(const uSize index);

        /// @brief Shows the page at the index and hides the others
        void ShowPage(const uSize index);

    private:
        RetroFuturaGUI::Lasagna* _pages { nullptr };
        RetroFuturaGUI::ComboBox* _pageChoice { nullptr };
        std::vector<ControlPage> _pageList {};
        std::vector<std::string> _pageNames {};
        ControlPage _emptyPage { nullptr, 0 };
    };

    /// @brief Gives a combo box's items the default font at the controls' size. FlatDesign gives them colors but no font
    void StyleComboBoxText(RetroFuturaGUI::ComboBox& comboBox);

    /// @brief Calls fn for each color state a widget shows while it can be used: Enabled, Hover and Clicked
    template<class Fn> void ForEachInteractiveState(Fn&& fn)
    {
        for(const RetroFuturaGUI::ColorState state : { RetroFuturaGUI::ColorState::Enabled, RetroFuturaGUI::ColorState::Hover, RetroFuturaGUI::ColorState::Clicked })
            fn(state);
    }
}