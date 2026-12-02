#pragma once
#include "TestScene_p.hpp"
#include "IncludeHelper.hpp"

namespace DemoApp
{
    /// @brief A Button that changes a Label's text: the label counts the button's clicks. With Goose as the binding, its host
    ///        counts them and writes the label instead (GooseProject/test_scene.goose)
    class TestScene final : public TestScene_p
    {
    public:
        explicit TestScene(RetroFuturaGUI::Window* parentWindow) : TestScene_p(parentWindow) {}

    privateSlots:
        void CountClick() override;

    private:
        u64 _clickCount { 0 };
    };
}
