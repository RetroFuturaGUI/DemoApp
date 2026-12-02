// DemoApp's Goose host. Opens the app's windows through its C interface, has each scene's events connected as the scene
// loads, and runs the frames until the app ends. The desktop program and Android (RetroFuturaGUI_HostMain, which calls this
// main) both run it. RetroFuturaGuiBinding.goose is RetroFuturaGUI's, copied in by the build
import os;
import RetroFuturaGuiBinding;
import main_window;
import test_scene;

fn main()
{
    // The app's files lie next to the program on the desktop. Android ignores it, as the app's own folder holds them
    rfg::set_working_directory(resource_dir());
    rfg::init();
    main_window::setup();
    test_scene::setup();
    print("Goose initialized RetroFuturaGUI, now drawing the window");

    rfg::run()
    {
        if !main_window::handle(it)
        {
            test_scene::handle(it);
        }
    };
}