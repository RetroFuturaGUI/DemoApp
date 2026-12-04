#pragma once
#include "PrefabScene_p.hpp"

namespace DemoApp
{
    class PrefabScene final : public PrefabScene_p
    {
    public:
        explicit PrefabScene(RetroFuturaGUI::Window* parentWindow) : PrefabScene_p(parentWindow) {}

    privateSlots:
    };
}