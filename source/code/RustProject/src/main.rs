//! The desktop program: the app's files lie next to it, where the build copies the library and its folders
fn main()
{
    let folder = std::env::current_exe()
        .ok()
        .and_then(|program| program.parent().map(|folder| folder.to_string_lossy().into_owned()));

    DemoAppHost::run(folder.as_deref());
}
