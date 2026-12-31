#include "ModelScene.hpp"

void DemoApp::ModelScene::ApplyLook()
{
    if(!_cassette)
        return;

    if(!_textureCheck._Box)
        return;

    if(!_colorCheck._Box)
        return;

    if(!_shellCheck._Box)
        return;

    RetroFuturaGUI::ModelDrawMask mask { RetroFuturaGUI::ModelDrawMask::Texture };
    mask = RetroFuturaGUI::WithModelDrawMode(mask, RetroFuturaGUI::ModelDrawMask::Texture, _textureCheck._Box->GetValue());
    mask = RetroFuturaGUI::WithModelDrawMode(mask, RetroFuturaGUI::ModelDrawMask::Color, _colorCheck._Box->GetValue());
    _cassette->SetDrawMask(mask);

    if(_cassetteShellFront)
        _cassetteShellFront->Show(_shellCheck._Box->GetValue());
}

//Holds the cassette. Its reels keep turning
void DemoApp::ModelScene::TurnOrHold()
{
    if(!_cassette)
        return;

    if(!_motionCheck._Box)
        return;

    _cassette->SetMotionsStopped(!_motionCheck._Box->GetValue());
}