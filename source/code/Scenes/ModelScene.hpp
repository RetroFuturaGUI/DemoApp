#pragma once
#include "ModelScene_p.hpp"

namespace DemoApp
{
    class ModelScene final : public ModelScene_p
    {
    public:
        explicit ModelScene(RetroFuturaGUI::Window* parentWindow) : ModelScene_p(parentWindow) {}

    privateSlots:
        void ApplyLook() override;
        void TurnOrHold() override;
    };
}