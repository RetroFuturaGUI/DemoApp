import std;
import events;

namespace test_scene;

let COUNT_LABEL = "MainWindow/TestScene/RootContainer/CountLabel";
let HONK_BUTTON = "MainWindow/TestScene/RootContainer/CountButton";

var honks: i64 = 0;

fn setup()
{
    rfg::connect_scene_event("TestScene", events::TEST_SCENE_LOADED);
}

fn show_honks()
{
    rfg::set_text(COUNT_LABEL, str("🪿 Honked ", honks, " times! 🪿"));
}

fn handle(event_number: i32) -> bool
{
    if event_number == events::TEST_SCENE_LOADED
    {
        honks = 0;
        rfg::set_text(HONK_BUTTON, "Honk");
        rfg::connect_event(HONK_BUTTON, rfg::ON_CLICK, events::HONK_CLICKED);
        show_honks();
        return true;
    }

    if event_number == events::HONK_CLICKED
    {
        honks += 1;
        show_honks();
        return true;
    }

    return false;
}