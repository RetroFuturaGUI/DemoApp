#include "MainWindow.hpp"
#include "FontManager.hpp"
#include "UnicodeBlocks.hpp"
#include <array>

DemoApp::MainWindow::MainWindow()
{
    //The scripts the test app shows. A block comes into a font and size the first time a text there needs it.
    RetroFuturaGUI::FontManager::AddCharset("Latin", std::array { Latin1SupplementFirst });
    RetroFuturaGUI::FontManager::AddCharset("Japanese", std::array { CJKRadicalsSupplementFirst, HiraganaFirst, KatakanaFirst, CJKSymbolsandPunctuationFirst, CJKUnifiedIdeographsFirst, HalfwidthandFullwidthFormsFirst }); //⻱, 、。「」 and 々, the kanji, ！？：（） and full-width letters
    RetroFuturaGUI::FontManager::AddCharset("Thai", std::array { ThaiFirst });
    RetroFuturaGUI::FontManager::AddCharset("ChineseExtensionG", std::array { CJKUnifiedIdeographsExtensionGFirst }); //𰻝
    RetroFuturaGUI::FontManager::AddCharset("Emoji", std::array { MiscellaneousSymbolsFirst, EnclosedAlphanumericSupplementFirst, DingbatsFirst, EmoticonsFirst, MiscellaneousSymbolsAndPictographsFirst, TransportAndMapSymbolsFirst, SupplementalSymbolsandPictographsFirst, SymbolsandPictographsExtendedAFirst }); //☕ ❤ 🇫🇮 😀 🚀

#if defined(TARGET_PLATFORM_LINUX) || defined(TARGET_PLATFORM_ANDROID) //Android has the same Noto fonts
    RetroFuturaGUI::FontManager::SetCharsetFont("Japanese", "Noto Sans CJK JP");
    RetroFuturaGUI::FontManager::SetCharsetFont("Thai", "Noto Sans Thai");
    RetroFuturaGUI::FontManager::SetCharsetFont("ChineseExtensionG", "Noto Sans CJK JP"); //recent Noto Sans CJK has 𰻝
    RetroFuturaGUI::FontManager::SetCharsetFont("Emoji", "Noto Color Emoji");
#elif defined(TARGET_PLATFORM_WINDOWS)
    RetroFuturaGUI::FontManager::SetCharsetFont("Japanese", "Noto Serif JP"); //rather than Yu Mincho, as it also has Chinese forms like 龟 and radicals like ⻱
    RetroFuturaGUI::FontManager::SetCharsetFont("ChineseExtensionG", "SimSun-ExtG");
    RetroFuturaGUI::FontManager::SetCharsetFont("Thai", "Chakra Petch");
    RetroFuturaGUI::FontManager::SetCharsetFont("Emoji", "Segoe UI Emoji");
#endif
}