#pragma once
#include "MainScene_p.hpp"

namespace DemoApp
{
    class MainScene final : public MainScene_p
    {
    public:
        explicit MainScene(RetroFuturaGUI::Window* parentWindow) : MainScene_p(parentWindow) {}

    privateSlots:
        /// @brief Fills the ScrollViews the platform has with the buttons that load the featured scenes
        void AddSceneButtons() override;
    };
}