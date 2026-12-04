#pragma once
#include "CarouselScene_p.hpp"

namespace DemoApp
{
    class CarouselScene final : public CarouselScene_p
    {
    public:
        explicit CarouselScene(RetroFuturaGUI::Window* parentWindow) : CarouselScene_p(parentWindow) {}

    privateSlots:
        void ChangeAxis() override;
    };
}