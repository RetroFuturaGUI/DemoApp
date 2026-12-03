#pragma once
#include "SideScene_p.hpp"

namespace DemoApp
{
    class SideScene final : public SideScene_p
    {
    public:
        explicit SideScene(RetroFuturaGUI::Window* parentWindow) : SideScene_p(parentWindow) {}

    privateSlots:
    };
}