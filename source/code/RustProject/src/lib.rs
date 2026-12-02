//! DemoApp's Rust host. Loads the app's library, opens its windows, connects the slots written in Rust, and runs the
//! frames until the app ends. The desktop program (main.rs) and Android (RetroFuturaGUI_HostMain) both run it.
#![allow(non_snake_case)] // the library is named DemoAppHost, as the app's C++ side opens it

#[path = "RetroFuturaGuiBinding.rs"]
pub mod binding;
mod main_window;

use binding::RetroFuturaGuiBinding;
use std::sync::OnceLock;

/// The binding, loaded once. Slots are plain extern "C" functions, which reach it here
static BINDING: OnceLock<RetroFuturaGuiBinding> = OnceLock::new();

/// The loaded binding, for the slots. Only called once run has loaded it
pub fn binding() -> &'static RetroFuturaGuiBinding
{
    BINDING.get().expect("the binding is loaded before any slot can run")
}

/// Runs the app. working_directory is where the app's files lie, the program's folder on the desktop; None leaves it to
/// the library, as on Android, where the app's own folder holds them
pub fn run(working_directory: Option<&str>)
{
    let loaded = match RetroFuturaGuiBinding::new()
    {
        Ok(loaded) => loaded,
        Err(error) =>
        {
            eprintln!("DemoApp's library couldn't be loaded: {error}");
            return;
        }
    };

    let binding = BINDING.get_or_init(|| loaded);

    if let Some(folder) = working_directory
    {
        binding.set_working_directory(folder);
    }

    binding.init_retro_futura_gui();
    main_window::setup(binding);
    println!("Rust initialized RetroFuturaGUI, now drawing the window");
    binding.draw();
}

/// Android's entry. The app's RetroFuturaGUI_AppMain calls it once android_main has the app's files ready, and the app ends when it returns.
#[unsafe(no_mangle)]
pub extern "C" fn RetroFuturaGUI_HostMain()
{
    run(None);
}
