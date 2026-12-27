#include <config.hpp>
#include "IncludeHelper.hpp"
#include "FontManager.hpp"
#include "UnicodeBlocks.hpp"
#include <array>

//The scripts the app shows, so a text takes their glyphs from its own font when it has them, as the Synthwave cassette's
//Japanese titles do. Stands in for App Settings' <Charsets> until Roux generates them.
static void addCharsets()
{
#if !defined(TARGET_PLATFORM_GAMECUBE) //its bitmap fonts load whole
    static constexpr std::array<u32, 5> japanese { HiraganaFirst, KatakanaFirst, CJKSymbolsandPunctuationFirst, CJKUnifiedIdeographsFirst, HalfwidthandFullwidthFormsFirst };
    RetroFuturaGUI::FontManager::AddCharset("Japanese", japanese);
#endif
}

#ifdef DYNLIB_MODE

#include "DynamicLibWidgetManager.hpp"
#include "FontManager.hpp"
#include "GeneratedWindow.hpp"
#include "MainWindow.hpp"
#include "PlatformBridge.hpp"
#include "RetroFuturaGuiInit.hpp"
#include "RetroFuturaGuiStyles.hpp"
#include "Styles.hpp"
#include <memory>
#include <span>
#include <vector>

//The binding opens the windows and runs their frames. The start window is the first one
static std::vector<std::unique_ptr<DemoApp::GeneratedWindow>> windows {};

extern "C" EXPORT_API void SetWorkingDirectory(const char* dir)
{
#if defined(TARGET_PLATFORM_ANDROID)
    //The app's files lie where android_main unpacked them, wherever the host's code lies: the binding's folder is not theirs
    static_cast<void>(dir);
    PlatformBridge::Paths::SetWorkingDir(PlatformBridge::Paths::GetModuleFolder().c_str());
#else
    PlatformBridge::Paths::SetWorkingDir(dir);
#endif
}

extern "C" EXPORT_API void InitRetroFuturaGUI()
{
    PlatformBridge::RefreshPlatformBridge();
    RetroFuturaGUI::PlatformInit();
    RetroFuturaGUI::FontManager::Init();
    addCharsets();
    RetroFuturaGUI::RegisterStyles(); //the library's own flavors and Aesthetics, before the project's
    DemoApp::RegisterStyles(); //every flavor, before any widget looks for one
    windows.push_back(DemoApp::GeneratedWindow::Create<DemoApp::MainWindow>());
}

//Runs one frame, for a host that runs the frames itself and does its own work between them (Goose). false, running none,
//once the start window closed: Terminate comes next
extern "C" EXPORT_API bool RunFrame()
{
    return DemoApp::GeneratedWindow::RunFrame(windows);
}

//Ends the app after its last frame
extern "C" EXPORT_API void Terminate()
{
    //The windows go while their contexts exist, the start window last; left to the library's unloading, they crash it
    while(!windows.empty())
        windows.pop_back();

    PlatformBridge::Input::Stop();
    RetroFuturaGUI::PlatformTerminate();
}

//Runs the frames until the start window closes, then ends the app
extern "C" EXPORT_API void Draw()
{
    DemoApp::GeneratedWindow::RunFrames(windows);
    Terminate();
}

extern "C" EXPORT_API void ConnectSlot(const char* id, RetroFuturaGUI::CallbackType callback, const i32 action, const bool async)
{
    RetroFuturaGUI::DynamicLibWidgetManager::ConnectSlot(id, callback, action, async);
}

extern "C" EXPORT_API void DisconnectSlot(const char* id, RetroFuturaGUI::CallbackType callback, const i32 action)
{
    RetroFuturaGUI::DynamicLibWidgetManager::DisconnectSlot(id, callback, action);
}

//A signal queues an event number in place of calling back, for a host that takes them with PollEvent between frames
extern "C" EXPORT_API void ConnectEvent(const char* id, const i32 action, const i32 eventNumber)
{
    RetroFuturaGUI::DynamicLibWidgetManager::ConnectEvent(id, action, eventNumber);
}

extern "C" EXPORT_API void DisconnectEvent(const char* id, const i32 action, const i32 eventNumber)
{
    RetroFuturaGUI::DynamicLibWidgetManager::DisconnectEvent(id, action, eventNumber);
}

//A scene's loads queue an event number, so a host sets up the widgets each load makes anew
extern "C" EXPORT_API void ConnectSceneEvent(const char* sceneName, const i32 eventNumber)
{
    RetroFuturaGUI::DynamicLibWidgetManager::ConnectSceneEvent(sceneName, eventNumber);
}

extern "C" EXPORT_API void DisconnectSceneEvent(const char* sceneName, const i32 eventNumber)
{
    RetroFuturaGUI::DynamicLibWidgetManager::DisconnectSceneEvent(sceneName, eventNumber);
}

//The oldest queued event number, or -1 when none is queued
extern "C" EXPORT_API i32 PollEvent()
{
    return RetroFuturaGUI::DynamicLibWidgetManager::PollEvent();
}

extern "C" EXPORT_API void SetRotation(const char* id, f32 x, f32 y, f32 z)
{
    RetroFuturaGUI::DynamicLibWidgetManager::SetRotation(id, RetroFuturaGUI::Vector3(x, y, z));
}

extern "C" EXPORT_API void SetPosition(const char* id, f32 x, f32 y, f32 z)
{
    RetroFuturaGUI::DynamicLibWidgetManager::SetPosition(id, RetroFuturaGUI::Vector3(x, y, z));
}

extern "C" EXPORT_API void SetSize(const char* id, f32 width, f32 height)
{
    RetroFuturaGUI::DynamicLibWidgetManager::SetSize(id, width, height);
}

extern "C" EXPORT_API void SetBackgroundColors(const char* id, f32* colors, u32 colorCount, RetroFuturaGUI::ColorState colorState)
{
    std::span<RetroFuturaGUI::Vector4> col(reinterpret_cast<RetroFuturaGUI::Vector4*>(colors), colorCount);
    RetroFuturaGUI::DynamicLibWidgetManager::SetBackgroundColors(id, col, colorState);
}

extern "C" EXPORT_API void SetBackgroundFillType(const char* id, RetroFuturaGUI::FillType fillType)
{
    RetroFuturaGUI::DynamicLibWidgetManager::SetBackgroundFillType(id, fillType);
}

extern "C" EXPORT_API void SetBackgroundGradientOffset(const char* id, f32 gradientOffset)
{
    RetroFuturaGUI::DynamicLibWidgetManager::SetBackgroundGradientOffset(id, gradientOffset);
}

extern "C" EXPORT_API void SetBackgroundGradientAnimationSpeed(const char* id, f32 animationSpeed)
{
    RetroFuturaGUI::DynamicLibWidgetManager::SetBackgroundGradientAnimationSpeed(id, animationSpeed);
}

extern "C" EXPORT_API void SetBackgroundGradientDegree(const char* id, f32 degree)
{
    RetroFuturaGUI::DynamicLibWidgetManager::SetBackgroundGradientDegree(id, degree);
}

extern "C" EXPORT_API void SetBackgroundGradientRotationSpeed(const char* id, f32 rotationSpeed)
{
    RetroFuturaGUI::DynamicLibWidgetManager::SetBackgroundGradientRotationSpeed(id, rotationSpeed);
}

extern "C" EXPORT_API void SetWindowBackgroundImageTextureID(const char* id, u32 textureID)
{
    RetroFuturaGUI::DynamicLibWidgetManager::SetWindowBackgroundImageTextureID(id, textureID);
}

extern "C" EXPORT_API void SetBorderColors(const char* id, f32* colors, u32 colorCount, RetroFuturaGUI::ColorState colorState)
{
    std::span<RetroFuturaGUI::Vector4> col(reinterpret_cast<RetroFuturaGUI::Vector4*>(colors), colorCount);
    RetroFuturaGUI::DynamicLibWidgetManager::SetBorderColors(id, col, colorState);
}

extern "C" EXPORT_API void SetBorderFillType(const char* id, RetroFuturaGUI::FillType fillType)
{
    RetroFuturaGUI::DynamicLibWidgetManager::SetBorderFillType(id, fillType);
}

extern "C" EXPORT_API void SetBorderGradientOffset(const char* id, f32 gradientOffset)
{
    RetroFuturaGUI::DynamicLibWidgetManager::SetBorderGradientOffset(id, gradientOffset);
}

extern "C" EXPORT_API void SetBorderGradientAnimationSpeed(const char* id, f32 animationSpeed)
{
    RetroFuturaGUI::DynamicLibWidgetManager::SetBorderGradientAnimationSpeed(id, animationSpeed);
}

extern "C" EXPORT_API void SetBorderGradientDegree(const char* id, f32 degree)
{
    RetroFuturaGUI::DynamicLibWidgetManager::SetBorderGradientDegree(id, degree);
}

extern "C" EXPORT_API void SetBorderGradientRotationSpeed(const char* id, f32 rotationSpeed)
{
    RetroFuturaGUI::DynamicLibWidgetManager::SetBorderGradientRotationSpeed(id, rotationSpeed);
}

extern "C" EXPORT_API void SetWindowBorderImageTextureID(const char* id, u32 textureID)
{
    RetroFuturaGUI::DynamicLibWidgetManager::SetWindowBorderImageTextureID(id, textureID);
}

extern "C" EXPORT_API void SetEnabled(const char* id, bool enabled, bool emitSignal)
{
    RetroFuturaGUI::DynamicLibWidgetManager::SetEnabled(id, enabled, emitSignal);
}

extern "C" EXPORT_API void SetTextColors(const char* id, f32* colors, u32 colorCount, RetroFuturaGUI::ColorState colorState)
{
    std::span<RetroFuturaGUI::Vector4> col(reinterpret_cast<RetroFuturaGUI::Vector4*>(colors), colorCount);
    RetroFuturaGUI::DynamicLibWidgetManager::SetTextColors(id, col, colorState);
}

extern "C" EXPORT_API void SetTextFillType(const char* id, RetroFuturaGUI::FillType fillType)
{
    RetroFuturaGUI::DynamicLibWidgetManager::SetTextFillType(id, fillType);
}

extern "C" EXPORT_API void SetText(const char* id, const char* text, bool emitSignal)
{
    RetroFuturaGUI::DynamicLibWidgetManager::SetText(id, text, emitSignal);
}


extern "C" EXPORT_API bool OpenFileExplorer(const char* title, i32 width, i32 height, const char* startPath, u32 flags, const char* extensions, RetroFuturaGUI::PathsCallbackType onResult, RetroFuturaGUI::CallbackType onDismiss)
{
    if(windows.empty())
        return false;

    if(!windows.front())
        return false;

    return RetroFuturaGUI::DynamicLibWidgetManager::OpenFileExplorer(windows.front()->GetWindow(), title ? title : "", width, height, startPath ? startPath : "", flags, extensions ? extensions : ".*", onResult, onDismiss);
}

#else

#include "Start.hpp"

i32 main()
{
    addCharsets();
    return DemoApp::Start();
}

#endif