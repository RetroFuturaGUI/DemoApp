#include "MainScene.hpp"
#include "Button.hpp"
#include <array>
#include <span>
#include <string_view>

namespace
{
    /// @brief A button of the menu: its widget's name, the scene it loads in place of the menu, and what it says
    struct SceneButton
    {
        std::string_view
            _Name {},
            _Scene {},
            _Label {};
    };

    //The scenes that show an Aesthetic.
    constexpr std::array AestheticSceneButtons
    {
        SceneButton { ._Name = "ColorfulPopButton", ._Scene = "ColorfulPopScene", ._Label = "ColorfulPop" },
        SceneButton { ._Name = "Y2KFuturismButton", ._Scene = "Y2KFuturismScene", ._Label = "Y2K Futurism" },
        SceneButton { ._Name = "SynthwaveButton", ._Scene = "SynthwaveScene", ._Label = "Synthwave" }
    };

    //The rest.
    constexpr std::array OtherSceneButtons
    {
        SceneButton { ._Name = "TextButton", ._Scene = "TextScene", ._Label = "Text" },
        SceneButton { ._Name = "ShapeButton", ._Scene = "ShapeScene", ._Label = "Widget shapes" },
        SceneButton { ._Name = "ScrollButton", ._Scene = "ScrollScene", ._Label = "Scroll views" },
        SceneButton { ._Name = "GraphButton", ._Scene = "GraphScene", ._Label = "Graphs" },
        SceneButton { ._Name = "PrefabButton", ._Scene = "PrefabScene", ._Label = "Prefabs" },
        SceneButton { ._Name = "CarouselButton", ._Scene = "CarouselScene", ._Label = "Carousel" },
#if !defined(TARGET_PLATFORM_ANDROID) //an app there fills the screen: no frame, and no second window to dock
        SceneButton { ._Name = "WindowButton", ._Scene = "WindowScene", ._Label = "Window" },
#endif
        SceneButton { ._Name = "TestButton", ._Scene = "TestScene", ._Label = "Test" }
    };

    constexpr glm::vec3 SceneButtonSize { 280.0f, 56.0f, 0.01f };

    /// @brief Adds a button per scene to the ScrollView, one below the other, each loading its scene and taking out the menu
    void addSceneButtons(RetroFuturaGUI::ScrollView* scrollView, std::span<const SceneButton> buttons, const DemoApp::GeneratedScene& menu)
    {
        if(!scrollView)
            return; //left out of this platform's build.

        for(const SceneButton& sceneButton : buttons)
        {
            RetroFuturaGUI::Button* button { scrollView->AddWidget<RetroFuturaGUI::Button>(sceneButton._Name) };

            if(!button)
                continue;

            button->SetSize(SceneButtonSize);
            button->GetText().SetString(sceneButton._Label, false);
            button->Connect_OnClick([&menu, scene = sceneButton._Scene]() { menu.LoadScene(scene); }, false);
            button->Connect_OnClick([&menu]() { menu.UnloadScene("MainScene"); }, false);
        }
    }
}

void DemoApp::MainScene::AddSceneButtons()
{
    //Only one ScrollView of each pair is built on a platform; the other's stays empty and is skipped.
    addSceneButtons(_aestheticsScrollView.Get(), AestheticSceneButtons, *this);
    addSceneButtons(_otherScrollView.Get(), OtherSceneButtons, *this);
    addSceneButtons(_mobileAestheticsScrollView.Get(), AestheticSceneButtons, *this);
    addSceneButtons(_mobileOtherScrollView.Get(), OtherSceneButtons, *this);
}
