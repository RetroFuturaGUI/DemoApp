#include "ShapeScene.hpp"
#include "ResourceManager.hpp"
#include "Texture.hpp"
#include <array>
#include <string_view>

namespace
{
#if defined(TARGET_PLATFORM_GAMECUBE) //it has no glass and no CRT look
    constexpr std::string_view
        ImagesPageName { "Images" },
        FogPageName { "Fog" };
    constexpr std::array<std::string_view, 4> RadiusNames { "Top left", "Top right", "Bottom right", "Bottom left" }; //"radius" has no room beside them.
#else
    constexpr std::string_view
        ImagesPageName { "Images & glass" },
        FogPageName { "CRT & fog" };
    constexpr std::array<std::string_view, 4> RadiusNames { "Top left radius", "Top right radius", "Bottom right radius", "Bottom left radius" };
#endif

    constexpr std::array<std::string_view, 10> PageNames { "Corners & border", "Background colors", "Border colors", "Background raster", "Border raster", ImagesPageName, FogPageName, "Drop shadow", "Glow & inner glow", "Direction" };
    constexpr u32 RowsPerPage { 15 };

    constexpr std::array<std::string_view, 4> CutNames { "Cut top left", "Cut top right", "Cut bottom right", "Cut bottom left" };
    constexpr std::array CornerBits { RetroFuturaGUI::CutCorners::TopLeft, RetroFuturaGUI::CutCorners::TopRight, RetroFuturaGUI::CutCorners::BottomRight, RetroFuturaGUI::CutCorners::BottomLeft };

    constexpr std::array<std::string_view, 4> DropDownPositionNames { "Bottom", "Right", "Top", "Left" };

    constexpr auto ImageLabels { DemoApp::TextureLabels(DemoApp::ImageChoices) };

    template<class Enum, uSize N> Enum choiceAt(const uSize index, const std::array<std::string_view, N>&)
    {
        return static_cast<Enum>(std::min(index, N - 1));
    }

    //FlatDesign's button: dark gray, lighter while hovered and clicked, darker while disabled
    DemoApp::FillSettings startingBackgroundFill()
    {
        DemoApp::FillSettings fill {};
        constexpr std::array stateColors
        {
            RetroFuturaGUI::Vector4(0.2f, 0.2f, 0.2f, 1.0f),
            RetroFuturaGUI::Vector4(0.3f, 0.3f, 0.3f, 1.0f),
            RetroFuturaGUI::Vector4(0.4f, 0.4f, 0.4f, 1.0f),
            RetroFuturaGUI::Vector4(0.1f, 0.1f, 0.1f, 1.0f)
        };

        for(uSize state { 0 }; state < fill._Colors.size(); ++state)
            fill._Colors[state].fill(stateColors[state]);

        return fill;
    }

    /// @brief Shows an image on a part from the choices, or none
    template<class Part> void applyImage(Part& part, const uSize choice)
    {
        const std::string_view path { DemoApp::ImageChoices[std::min(choice, DemoApp::ImageChoices.size() - 1)]._Path };

        if(path.empty())
            part.ResetSetting(RetroFuturaGUI::StyleSetting::Image);
        else
            part.SetImage(path);
    }
}

void DemoApp::ShapeScene::SetUp()
{
    _backgroundFill = startingBackgroundFill();

    if(_shapeComboBox)
        StyleComboBoxText(*_shapeComboBox);

    _controlPanel.Build(_controls.Get(), PageNames, RowsPerPage);

    addCornersPage(_controlPanel.GetPage(0));
    AddFillControls(_controlPanel.GetPage(1), _backgroundFill, [this]() { applyFills(); });
    AddFillControls(_controlPanel.GetPage(2), _borderFill, [this]() { applyFills(); });
    AddRasterControls(_controlPanel.GetPage(3), _backgroundRaster, [this]() { applyRasters(); });
    AddRasterControls(_controlPanel.GetPage(4), _borderRaster, [this]() { applyRasters(); });
    addImagesPage(_controlPanel.GetPage(5));
    addCrtAndFogPage(_controlPanel.GetPage(6));
    AddEffectControls(_controlPanel.GetPage(7), "Shadow", EffectKind::DropShadow, _dropShadow, [this]() { applyEffects(); });
    addGlowPage(_controlPanel.GetPage(8));
    addDirectionPage(_controlPanel.GetPage(9));

    applyAll();
    FollowOrientation();
}

void DemoApp::ShapeScene::FollowOrientation()
{
    if(!_scene)
        return;

    _layout.Update(_rootLasagna.Get(), _scene->GetSize().GetXY());
}

template<class Fn> void DemoApp::ShapeScene::forEachTarget(Fn&& fn)
{
    if(_shapeButton)
        fn(static_cast<RetroFuturaGUI::IWidget&>(*_shapeButton), _shapeButton->GetBackground(), _shapeButton->GetBorder());

    if(_isButtonOnly)
        return;

    if(_shapeCheckBox)
        fn(static_cast<RetroFuturaGUI::IWidget&>(*_shapeCheckBox), _shapeCheckBox->GetBackground(), _shapeCheckBox->GetBorder());

    if(_shapeSlider)
        fn(static_cast<RetroFuturaGUI::IWidget&>(*_shapeSlider), _shapeSlider->GetBackground(), _shapeSlider->GetBorder());

    if(_shapeComboBox)
        fn(static_cast<RetroFuturaGUI::IWidget&>(*_shapeComboBox), _shapeComboBox->GetBackground(), _shapeComboBox->GetBorder());

    if(_shapeProgressBar)
        fn(static_cast<RetroFuturaGUI::IWidget&>(*_shapeProgressBar), _shapeProgressBar->GetBackground(), _shapeProgressBar->GetBorder());
}

void DemoApp::ShapeScene::addCornersPage(ControlPage& page)
{
    //Linked, a radius slider moves the others along with it
    for(uSize corner { 0 }; corner < RadiusNames.size(); ++corner)
    {
        _radiusSliders[corner] = page.AddSlider(RadiusNames[corner], 0.0f, 64.0f, _cornerRadii[static_cast<uSize>(corner)], 0, [this, corner](const f32 value)
        {
            _cornerRadii[static_cast<uSize>(corner)] = value;

            if(_isLinkingRadii)
                return; //moved along by the linked slider, which applies the shape once they all moved

            if(_areRadiiLinked)
            {
                //Through their signals, so their values show too
                _isLinkingRadii = true;

                for(uSize other { 0 }; other < _radiusSliders.size(); ++other)
                    if(other != corner && _radiusSliders[other])
                        _radiusSliders[other]->SetValue<f32>(value, true);

                _isLinkingRadii = false;
            }

            applyShape();
        });
    }

    page.AddCheckBox("Link radii", _areRadiiLinked, [this](const bool isOn) { _areRadiiLinked = isOn; });

    for(uSize corner { 0 }; corner < RadiusNames.size(); ++corner)
    {
        page.AddCheckBox(CutNames[corner], false, [this, corner](const bool isOn)
        {
            const u32 bit { static_cast<u32>(CornerBits[corner]) };
            _cutCorners = isOn ? (_cutCorners | bit) : (_cutCorners & ~bit);
            applyShape();
        });
    }

    page.AddSlider("Skew", -45.0f, 45.0f, _skew, 1, [this](const f32 value) { _skew = value; applyShape(); });
    page.AddSlider("Border width", 0.0f, 16.0f, _borderWidth, 1, [this](const f32 value) { _borderWidth = value; applyShape(); });
    page.AddSlider("Border gap", 0.0f, 16.0f, _borderGap, 1, [this](const f32 value) { _borderGap = value; applyShape(); });
    page.AddCheckBox("Button only", _isButtonOnly, [this](const bool isOn)
    {
        _isButtonOnly = isOn;
        applyAll(); //the others keep what they had last; switched back on, they take the settings again
    });
    page.AddCheckBox("Enabled", true, [this](const bool isOn)
    {
        forEachTarget([isOn](RetroFuturaGUI::IWidget& widget, RetroFuturaGUI::Background&, RetroFuturaGUI::Border&) { widget.SetEnabled(isOn, false); });
    });
}

void DemoApp::ShapeScene::addImagesPage(ControlPage& page)
{
    page.AddComboBox("Image", ImageLabels, _backgroundImage, [this](const uSize index) { _backgroundImage = index; applyImages(); });
    page.AddComboBox("Image fit", ImageFitNames, static_cast<uSize>(_backgroundImageFit), [this](const uSize index) { _backgroundImageFit = choiceAt<RetroFuturaGUI::ImageFit>(index, ImageFitNames); applyImages(); });
    page.AddSlider("Image padding", 0.0f, 32.0f, _backgroundImagePadding, 0, [this](const f32 value) { _backgroundImagePadding = value; applyImages(); });
    page.AddComboBox("Border image", ImageLabels, _borderImage, [this](const uSize index) { _borderImage = index; applyImages(); });
    page.AddComboBox("Border fit", ImageFitNames, static_cast<uSize>(_borderImageFit), [this](const uSize index) { _borderImageFit = choiceAt<RetroFuturaGUI::ImageFit>(index, ImageFitNames); applyImages(); });

#if !defined(TARGET_PLATFORM_GAMECUBE)
    page.SkipRow();
    page.AddCheckBox("Glass", _isGlass, [this](const bool isOn) { _isGlass = isOn; applyImages(); });
    page.AddSlider("Glass cells", 8.0f, 512.0f, _glassNoise._CellSize, 0, [this](const f32 value) { _glassNoise._CellSize = value; applyImages(); });
    page.AddSlider("Glass distortion", 0.0f, 48.0f, _glassNoise._Distortion, 1, [this](const f32 value) { _glassNoise._Distortion = value; applyImages(); });
    page.SkipRow();
    page.AddSlider("Pixelate", 0.0f, 32.0f, _pixelateBlockSize, 0, [this](const f32 value) { _pixelateBlockSize = value; applyImages(); });
#endif
}

void DemoApp::ShapeScene::addCrtAndFogPage(ControlPage& page)
{
#if !defined(TARGET_PLATFORM_GAMECUBE)
    page.AddSlider("CRT RGB shift", 0.0f, 6.0f, _crtEffect._ChannelDisplacement, 1, [this](const f32 value) { _crtEffect._ChannelDisplacement = value; applyCrtAndFog(); });
    page.AddSlider("Scanline width", 0.0f, 8.0f, _crtEffect._ScanlineWidth, 1, [this](const f32 value) { _crtEffect._ScanlineWidth = value; applyCrtAndFog(); });
    page.AddSlider("Scanline alpha", 0.0f, 1.0f, _crtEffect._ScanlineAlpha, 2, [this](const f32 value) { _crtEffect._ScanlineAlpha = value; applyCrtAndFog(); });
    page.SkipRow();
#endif

    AddFogControls(page, _fog, [this]() { applyCrtAndFog(); });
}

void DemoApp::ShapeScene::addGlowPage(ControlPage& page)
{
    AddEffectControls(page, "Glow", EffectKind::Glow, _glow, [this]() { applyEffects(); });
    page.AddCheckBox("Glow over border", _isGlowOverBorder, [this](const bool isOn) { _isGlowOverBorder = isOn; applyEffects(); });
    AddEffectControls(page, "Inner", EffectKind::InnerGlow, _innerGlow, [this]() { applyEffects(); });
}

void DemoApp::ShapeScene::addDirectionPage(ControlPage& page)
{
    page.AddCheckBox("Vertical", _isVertical, [this](const bool isOn) { _isVertical = isOn; applyDirection(); });
    page.AddCheckBox("Inverted", _isInverted, [this](const bool isOn) { _isInverted = isOn; applyDirection(); });
    page.AddComboBox("List opens", DropDownPositionNames, 0, [this](const uSize index)
    {
        if(!_shapeComboBox)
            return;

        _shapeComboBox->SetDropDownPosition(choiceAt<RetroFuturaGUI::IDropDown::DropDownPosition>(index, DropDownPositionNames));
    });
}

void DemoApp::ShapeScene::applyShape()
{
    const RetroFuturaGUI::CutCorners cutCorners { static_cast<RetroFuturaGUI::CutCorners>(_cutCorners) };

    forEachTarget([this, cutCorners](RetroFuturaGUI::IWidget& widget, RetroFuturaGUI::Background& background, RetroFuturaGUI::Border& border)
    {
        background.SetCornerRadii(_cornerRadii);
        border.SetCornerRadii(_cornerRadii);
        background.SetCutCorners(cutCorners);
        border.SetCutCorners(cutCorners);
        background.SetSkew(_skew);
        border.SetSkew(_skew);
        border.SetWidth(_borderWidth);
        widget.SetBorderGap(RetroFuturaGUI::Vector4(_borderGap));
    });
}

void DemoApp::ShapeScene::applyFills()
{
    forEachTarget([this](RetroFuturaGUI::IWidget&, RetroFuturaGUI::Background& background, RetroFuturaGUI::Border& border)
    {
        ApplyFill(background, _backgroundFill);
        ApplyFill(border, _borderFill);
    });
}

void DemoApp::ShapeScene::applyRasters()
{
    forEachTarget([this](RetroFuturaGUI::IWidget&, RetroFuturaGUI::Background& background, RetroFuturaGUI::Border& border)
    {
        ApplyRaster(background, _backgroundRaster);
        ApplyRaster(border, _borderRaster);
    });
}

void DemoApp::ShapeScene::applyImages()
{
    u32 backdropID { 0 };

    if(_isGlass)
    {
        RetroFuturaGUI::Texture* backdrop { RetroFuturaGUI::ResourceManager::GetTexture("Resources/Images/FrutigerAero.png") };

        if(backdrop)
            backdropID = backdrop->GetID();
    }

    forEachTarget([this, backdropID](RetroFuturaGUI::IWidget&, RetroFuturaGUI::Background& background, RetroFuturaGUI::Border& border)
    {
        applyImage(background, _backgroundImage);
        applyImage(border, _borderImage);
        background.SetImageFit(_backgroundImageFit);
        background.SetImagePadding(_backgroundImagePadding);
        border.SetImageFit(_borderImageFit);
        background.SetGlassNoise(_glassNoise);
        background.SetWindowImageTextureID(backdropID);
        background.SetPixelateBlockSize(_pixelateBlockSize);
    });
}

void DemoApp::ShapeScene::applyCrtAndFog()
{
    forEachTarget([this](RetroFuturaGUI::IWidget&, RetroFuturaGUI::Background& background, RetroFuturaGUI::Border&)
    {
        background.SetCrtEffect(_crtEffect);
        ApplyFog(background, _fog);
    });
}

void DemoApp::ShapeScene::applyEffects()
{
    forEachTarget([this](RetroFuturaGUI::IWidget&, RetroFuturaGUI::Background& background, RetroFuturaGUI::Border&)
    {
        ApplyDropShadow(background.GetDropShadow(), _dropShadow);
        ApplyGlow(background.GetGlow(), _glow);
        ApplyInnerGlow(background.GetInnerGlow(), _innerGlow);
        background.EnableGlowOverBorder(_isGlowOverBorder);
    });
}

void DemoApp::ShapeScene::applyDirection()
{
    using RetroFuturaGUI::IRangedValue;

    const auto turn = [this](IRangedValue& widget)
    {
        widget.SetOrientation(_isVertical ? IRangedValue::Orientation::Vertical : IRangedValue::Orientation::Horizontal);
        widget.SetTrackDirection(_isInverted ? IRangedValue::TrackDirection::Inverted : IRangedValue::TrackDirection::Normal);
    };

    if(_shapeSlider)
        turn(*_shapeSlider);

    if(_shapeProgressBar)
        turn(*_shapeProgressBar);
}

void DemoApp::ShapeScene::applyAll()
{
    applyShape();
    applyFills();
    applyRasters();
    applyImages();
    applyCrtAndFog();
    applyEffects();
}