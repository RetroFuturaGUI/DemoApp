#include "OrientationLayout.hpp"

DemoApp::OrientationLayout::OrientationLayout(const f32 landscapeShare, const f32 portraitShare, const f32 margin)
    : _landscapeShare(landscapeShare), _portraitShare(portraitShare), _margin(margin)
{
}

void DemoApp::OrientationLayout::Update(RetroFuturaGUI::Lasagna* rootLasagna, const RetroFuturaGUI::Vector2& sceneSize)
{
    if(!rootLasagna)
        return;

    if(0.0f >= sceneSize._X || 0.0f >= sceneSize._Y)
        return; //not laid out yet

    const Orientation orientation { sceneSize._Y > sceneSize._X ? Orientation::Portrait : Orientation::Landscape };

    if(orientation == _orientation)
        return;

    _orientation = orientation;
    rootLasagna->SetRowDefinition(GetTracks(orientation, true));
    rootLasagna->SetColumnDefinition(GetTracks(orientation, false));
}

DemoApp::OrientationLayout::Orientation DemoApp::OrientationLayout::GetOrientation() const
{
    return _orientation;
}

std::vector<f32> DemoApp::OrientationLayout::GetTracks(const Orientation orientation, const bool isRows) const
{
    const f32 inner { 1.0f - 2.0f * _margin - HingeTrack };

    //The axis the preview and the controls share. Rows in portrait, columns in landscape. The preview's share, the hinge, the rest
    const bool
        isPortrait { Orientation::Portrait == orientation },
        isSplitAxis { isRows == isPortrait };
    const f32 previewShare { isPortrait ? _portraitShare : _landscapeShare };

    if(isSplitAxis)
        return { _margin, inner * previewShare, HingeTrack, inner * (1.0f - previewShare), _margin };

    //The other axis, which both span entirely. everything in the middle track is shared
    return { _margin, HingeTrack, inner, HingeTrack, _margin };
}