#include "EffectScene.hpp"
#include "ResourceManager.hpp"

//Lays the chrome text's mask over two backgrounds. One see-through by it and one shaded. A .bechaml file has no name for it yet
void DemoApp::EffectScene::ShowMasks()
{
    const u32 mask { RetroFuturaGUI::ResourceManager::GetTextureID("Resources/Images/chrome_mask.png") };

    if(_filledPicture)
    {
        _filledPicture->GetBackground().SetMaskTextureID(mask);
        _filledPicture->GetBackground().SetMaskMode(RetroFuturaGUI::MaskMode::Shade);
    }

    if(_checkeredLabel)
        _checkeredLabel->GetBackground().SetMaskTextureID(mask);
}