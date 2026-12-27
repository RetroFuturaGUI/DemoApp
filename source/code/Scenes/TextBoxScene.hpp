#pragma once
#include "TextBoxScene_p.hpp"

namespace DemoApp
{
    class TextBoxScene final : public TextBoxScene_p
    {
    public:
        explicit TextBoxScene(RetroFuturaGUI::Window* parentWindow) : TextBoxScene_p(parentWindow) {}

    privateSlots:
    };
}