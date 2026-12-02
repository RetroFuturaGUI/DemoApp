#include "TestScene.hpp"
#include <format>

namespace
{
    //Goose's host connects the button itself and writes the label, after the frame the click came in. Counting here too would show this text for that one frame first
#if defined(ROUX_BINDING_GOOSE)
    constexpr bool IsCountedByHost { true };
#else
    constexpr bool IsCountedByHost { false };
#endif
}

void DemoApp::TestScene::CountClick()
{
    if(!_countLabel)
        return;

    if constexpr(IsCountedByHost)
    {
        return;
    }
    else
    {
        ++_clickCount;
        _countLabel->GetText().SetString(std::format("Clicked {} times!", _clickCount), false);
    }
}