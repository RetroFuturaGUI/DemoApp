#include "CarouselScene.hpp"

//The ComboBox lists the axes in the order Carousel::Axis has them
void DemoApp::CarouselScene::ChangeAxis()
{
    if(!_axisChoice)
        return;

    if(!_ring)
        return;

    _ring->SetAxis(static_cast<RetroFuturaGUI::Carousel::Axis>(_axisChoice->GetSelectedIndex()));
}
