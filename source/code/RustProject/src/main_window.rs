//! What the Rust side adds to the main window. Widgets are named by their full path: window, scene, container, widget.
use crate::binding::{RetroFuturaGuiBinding, WidgetAction};

// A scene names its root Lasagna RootContainer. The Note button sits in a ScrollView there, which MainScene.bechaml has
// side by side with another on the desktop and one above the other on Android, under names of their own
#[cfg(target_os = "android")]
const NOTE_BUTTON: &str = "MainWindow/MainScene/RootContainer/MobileOtherScrollView/NoteButton";
#[cfg(not(target_os = "android"))]
const NOTE_BUTTON: &str = "MainWindow/MainScene/RootContainer/OtherScrollView/NoteButton";

extern "C" fn on_note_click()
{
    println!("This is a function written in Rust! The Note button was clicked");
}

pub fn setup(binding: &RetroFuturaGuiBinding)
{
    // Shows at a glance that Rust runs the app
    binding.set_text(NOTE_BUTTON, "Note (Rust)", false);
    binding.connect_slot(NOTE_BUTTON, on_note_click, WidgetAction::OnClick, false);
}
