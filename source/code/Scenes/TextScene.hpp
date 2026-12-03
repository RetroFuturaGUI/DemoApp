#pragma once
#include "TextScene_p.hpp"
#include "ControlPanel.hpp"
#include "IncludeHelper.hpp"
#include "Noise.hpp"
#include "OrientationLayout.hpp"
#include "StyleSettings.hpp"
#include "TextLayout.hpp"
#include "WidgetText.hpp"
#include <functional>
#include <string_view>

namespace DemoApp
{
    /// @brief The text test
    class TextScene final : public TextScene_p
    {
    public:
        explicit TextScene(RetroFuturaGUI::Window* parentWindow) : TextScene_p(parentWindow) {}

    privateSlots:
        /// @brief Builds the controls, starting from the look the note shows
        void SetUp() override;

        /// @brief Lays the scene out side by side or stacked, as the scene is wider or taller
        void FollowOrientation() override;

    private:
        /// @brief The texts the sample choice puts into the note, in the choice's order
        enum class TextSample : u32
        {
            Effects, // the effects' names, as the note starts
            Emoji, // faces, skin tones and sequences joined into one glyph
            Kanji, // kanji with kana and Japanese punctuation
            Thai, // vowels and tone marks stacked over and under the letters
            Mixed, // several scripts and emoji on a line, and kerning
            RightToLeft, // Hebrew and Arabic, and English mixed into them
            Vertical // Japanese in columns from right to left, with vertical punctuation
        };

        /// @brief Returns a sample's text (in UTF-8)
        static std::string_view getSampleText(const TextSample sample);

        /// @brief Calls fn with the text of each preview widget. The note, the Label and the Button
        template<typename Fn> void forEachPreviewText(Fn&& fn);

        /// @brief A control's slot calling set with each preview text and the control's value
        template<typename Value, typename Set> std::function<void(Value)> onPreviews(Set set);

        /// @brief A control's slot calling set with the note's text and the control's value, for what only the note follows.
        ///        The alignment, flow and wrapping. The Label and the Button keep their text centered on one line
        template<typename Value, typename Set> std::function<void(Value)> onNote(Set set);

    //controls, starting from the note's text
        void addSampleAndFontPage(ControlPage& page, const RetroFuturaGUI::WidgetText& note);
        void addOutlinePage(ControlPage& page, const RetroFuturaGUI::WidgetText& note);
        void addEffectPages(ControlPage& shadowPage, ControlPage& glowPage, const RetroFuturaGUI::WidgetText& note);
        void addFogAndGlassPage(ControlPage& page, const RetroFuturaGUI::WidgetText& note);
        void addTexturePage(ControlPage& page, const RetroFuturaGUI::WidgetText& note);

    //what changes more than one setting or control
        /// @brief Puts the sample into the note, with the flow and alignment it reads in
        void showSample(const TextSample sample);

        /// @brief Sets the note's flow and alignment and shows them on their choices
        void showLayout(const RetroFuturaGUI::TextFlow flow, const RetroFuturaGUI::TextAlignment alignment);

        /// @brief Sets the size, in the size unit chosen
        void setFontSize(const f32 size);

        /// @brief Sets the family of the choice at the index, keeping the size and style. The first leaves it to the Aesthetic
        void setFontFamily(const uSize index);

        /// @brief Changes the glass's noise as edit does, starting from the note's
        template<typename Edit> void editGlassNoise(Edit&& edit);

        /// @brief Sets the fill, its colors' alpha scaled by the fill opacity
        void applyFill();

        /// @brief Sets the fill's opacity, through its slider so that shows it too
        void setFillOpacity(const f32 opacity);

        OrientationLayout _layout { 0.6f, 0.42f, 0.02f };
        ControlPanel _controlPanel {};

        //The size's unit as the size slider shows it. The slider's number goes to the texts in it
        RetroFuturaGUI::FontSizeUnit _fontUnit { RetroFuturaGUI::FontSizeUnit::Points };

        //The one copy kept. The fill opacity scales the fill's alpha, so it needs the colors before scaling. Read from the note
        FillSettings _fill {};
        f32 _fillOpacity { 1.0f };

    //Controls
        RetroFuturaGUI::Slider
            * _sizeSlider { nullptr },
            * _fillOpacitySlider { nullptr };
        RetroFuturaGUI::ComboBox
            * _alignmentChoice { nullptr },
            * _flowChoice { nullptr },
            * _imageChoice { nullptr },
            * _maskChoice { nullptr };
    };
}