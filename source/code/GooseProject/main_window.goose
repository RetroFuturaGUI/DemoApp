// What the Goose side adds to the main window's menu, MainScene. Widgets are named by their full path: window, scene,
// container(s), widget
import events;

namespace main_window;

// The Text button sits in a ScrollView in MainScene's root Lasagna, which MainScene.bechaml has side by side with another
// on the desktop and one above the other on Android, under names of their own
fn text_button() -> const u8[:]
{
    if rfg::is_android()
    {
        "MainWindow/MainScene/RootContainer/MobileOtherScrollView/TextButton"
    }
    else
    { 
        "MainWindow/MainScene/RootContainer/OtherScrollView/TextButton"
    }
}

// The menu is made anew each time a scene's Back button brings it back, so it's set up on each load
fn setup()
{
    rfg::connect_scene_event("MainScene", events::MAIN_SCENE_LOADED);
}

// An event a frame queued. Whether it was this window's
fn handle(event_number: i32) -> bool
{
    if event_number == events::MAIN_SCENE_LOADED
    {
        // Shows at a glance that Goose runs the app
        rfg::set_text(text_button(), "Text (Goose)");
        rfg::connect_event(text_button(), rfg::ON_CLICK, events::TEXT_CLICKED);
        return true;
    }

    if event_number == events::TEXT_CLICKED
    {
        print("This is a function written in Goose! The Text button was clicked");
        return true;
    }

    return false;
}