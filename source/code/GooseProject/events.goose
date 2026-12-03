// The event numbers the host's scenes and widgets queue (rfg::connect_event, rfg::connect_scene_event), each one's own.
// From 0 to rfg::MAX_EVENT_COUNT - 1
namespace events;

let MAIN_SCENE_LOADED: i32 = 0;
let TEXT_CLICKED: i32 = 1;
let TEST_SCENE_LOADED: i32 = 2;
let HONK_CLICKED: i32 = 3;