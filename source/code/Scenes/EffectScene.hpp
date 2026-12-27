#pragma once
#include "EffectScene_p.hpp"

namespace DemoApp
{
    /// @brief Every effect a shape and a text can have. Side by side, to compare the platforms by
    class EffectScene final : public EffectScene_p
    {
    public:
        explicit EffectScene(RetroFuturaGUI::Window* parentWindow) : EffectScene_p(parentWindow) {}

    privateSlots:
        void ShowMasks() override;
    };
}