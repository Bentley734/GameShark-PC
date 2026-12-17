use super::*;
use menyoo_plugin_sdk::{
    ActionCallback, MenyooPluginApi, MenyooPluginInfo, SliderCallback, ToggleCallback,
    SDK_ABI_VERSION,
};
use std::ffi::{c_char, CStr};
use std::sync::Mutex;

#[test]
fn only_a_trainer_catalog_is_accepted() {
    for bad in [
        "",
        "{}",
        r#"{"mode":"online"}"#,
        r#"{"mode":"both"}"#,
        r#"{"mode":"other"}"#,
        r#"{"mode":"trainer","mode":"online"}"#,
        r#"{"features":[{"mode":"trainer"}]}"#,
        r#"{"example":"\"mode\":\"trainer\"","mode":"online"}"#,
        r#"{"mode":"trainer","actions":[}"#,
        r#"{"mode":"trainer","actions":[""#,
    ] {
        assert_eq!(catalog_status(bad), STATUS_DISABLED_IN_ONLINE_MODE, "{bad}");
    }
    assert_eq!(catalog_status(r#"{"mode":"trainer","hook_installed":false}"#), STATUS_UNAVAILABLE);
    assert_eq!(catalog_status(r#"{"mode":"trainer"}"#), STATUS_APPLIED);
    assert_eq!(catalog_status(r#"{
        "api_version": 6,
        "features": [{"id":"some, \"escaped\" name", "mode": "online"}],
        "hook_installed": true, "mode" : "trainer"
    }"#), STATUS_APPLIED);
}

#[derive(Debug, PartialEq)]
enum Event {
    Action(String, u64),
    Toggle(String, bool),
    Teleport([f32; 3]),
    Time(i32, i32, i32),
    Weather(i32, bool),
    Speed(f32),
    Spawn(u64, bool),
}

const TRAINER: &str = r#"{"mode":"trainer","hook_installed":true}"#;
static CATALOG: Mutex<&str> = Mutex::new(TRAINER);
static VEHICLE: Mutex<bool> = Mutex::new(false);
static EVENTS: Mutex<Vec<Event>> = Mutex::new(Vec::new());
static MOCK_LOCK: Mutex<()> = Mutex::new(());
const LOCATION: [f32; 3] = [145.5, -119.25, 2.0];
const ITALI_RSX: u64 = 0xfc18ef4cce88602d;

extern "C" fn capabilities(out: *mut u8, capacity: usize) -> usize {
    let catalog = CATALOG.lock().unwrap();
    if !out.is_null() {
        // SAFETY: SDK supplies a writable buffer of the specified size.
        unsafe { out.copy_from_nonoverlapping(catalog.as_ptr(), capacity.min(catalog.len())) };
    }
    catalog.len()
}

extern "C" fn vehicle() -> u64 {
    if *VEHICLE.lock().unwrap() { 0x10001 } else { 0 }
}

extern "C" fn position(dst: *mut f32) -> bool {
    // SAFETY: SDK allocates three floats.
    unsafe { dst.cast::<[f32; 3]>().write(LOCATION) };
    true
}

extern "C" fn teleport(x: f32, y: f32, z: f32) -> bool {
    EVENTS.lock().unwrap().push(Event::Teleport([x,y,z]));
    true
}

extern "C" fn toggle(key: *const c_char, value: bool) -> bool {
    let name = unsafe { CStr::from_ptr(key) }.to_string_lossy().into_owned();
    EVENTS.lock().unwrap().push(Event::Toggle(name, value));
    true
}

extern "C" fn feature(key: *const c_char, value: *mut f32) -> i32 {
    if unsafe { CStr::from_ptr(key) } != c"god_mode" {
        return STATUS_UNSUPPORTED;
    }
    unsafe { value.write(1.0) };
    STATUS_APPLIED
}

extern "C" fn action(key: *const c_char, arg: u64) -> i32 {
    let name = unsafe { CStr::from_ptr(key) }.to_string_lossy().into_owned();
    EVENTS.lock().unwrap().push(Event::Action(name, arg));
    STATUS_QUEUED
}

extern "C" fn weather(id: i32, lock: bool) -> bool {
    EVENTS.lock().unwrap().push(Event::Weather(id, lock));
    true
}

extern "C" fn clock(h: i32, m: i32, s: i32) -> bool {
    EVENTS.lock().unwrap().push(Event::Time(h, m, s));
    true
}

extern "C" fn speed(x: f32) -> bool {
    EVENTS.lock().unwrap().push(Event::Speed(x));
    true
}

extern "C" fn spawn_vehicle(model: u64, warp_inside: bool) -> bool {
    EVENTS.lock().unwrap().push(Event::Spawn(model, warp_inside));
    true
}

// The SDK's complete table needs a valid callback in every slot. No-op
// placeholders keep the test independent of Menyoo and any running game.
macro_rules! stub {
    ($($arg:ty),* => $ret:ty) => {{
        extern "C" fn no_op($(_: $arg),*) -> $ret { Default::default() }
        no_op
    }};
}

fn fake_api() -> MenyooPluginApi {
    type Text = *const c_char;
    MenyooPluginApi {
        api_version: SDK_ABI_VERSION,
        struct_size: size_of::<MenyooPluginApi>() as u32,
        log: stub!(u32, Text => ()),
        notify: stub!(Text, Text, Text => ()),
        game_base: stub!(=> u64),
        lookup_rva: stub!(Text => u64),
        safe_read: stub!(u64, *mut u8, usize => bool),
        safe_write: stub!(u64, *const u8, usize => bool),
        local_ped: stub!(=> u64),
        current_vehicle: vehicle,
        get_player_pos: position,
        teleport_player: teleport,
        register_submenu: stub!(Text, Text => u32),
        add_action: stub!(u32, Text, Text, ActionCallback, usize => u32),
        add_toggle: stub!(u32, Text, Text, bool, ToggleCallback, usize => u32),
        add_slider: stub!(u32, Text, Text, f32, f32, f32, f32, SliderCallback, usize => u32),
        register_child_submenu: stub!(u32, Text, Text => u32),
        spawn_vehicle,
        spawn_ped: stub!(u64, u8 => bool),
        give_item: stub!(u32, u32 => bool),
        equip_wardrobe_item: stub!(u32, u32 => bool),
        set_weather: weather,
        set_time: clock,
        set_time_scale: speed,
        draw_overlay_rect: stub!(i32, i32, i32, i32, u32 => ()),
        draw_overlay_text: stub!(i32, i32, Text, u32 => ()),
        launch_script_by_hash: stub!(u32 => bool),
        set_rainbomizer_traffic: stub!(bool => bool),
        set_rainbomizer_peds: stub!(bool => bool),
        randomize_player_outfit: stub!(=> bool),
        set_trainer_feature: toggle,
        invoke_trainer_action: stub!(Text, f32 => bool),
        get_trainer_feature: feature,
        invoke_trainer_action_u64: action,
        list_trainer_capabilities: capabilities,
        set_custom_header_png: stub!(Text => bool),
        clear_custom_header_png: stub!(=> ()),
    }
}

fn call(id: i32, arg: i32, out: &mut [f32; 3]) -> i32 {
    unsafe { gameshark_command_v1(id, arg, out.as_mut_ptr()) }
}

#[test]
fn plugin_lifecycle_and_explicit_commands() {
    let _serial = MOCK_LOCK.lock().unwrap();
    EVENTS.lock().unwrap().clear();
    *VEHICLE.lock().unwrap() = false;
    let mut api = fake_api();
    let mut info = MenyooPluginInfo::default();
    let mut out = [33.0; 3];
    assert_eq!(unsafe { gameshark_command_v1(0, 0, std::ptr::null_mut()) }, STATUS_INVALID_ARG);
    assert_eq!(call(0, 0, &mut out), INACTIVE);
    api.api_version = 4;
    assert_eq!(unsafe { menyoo_plugin_init(&api, &mut info) }, 0);
    assert_eq!(call(1, 0, &mut out), STATUS_UNSUPPORTED);
    menyoo_plugin_shutdown();
    api.api_version = SDK_ABI_VERSION;
    assert_eq!(unsafe { menyoo_plugin_init(&api, &mut info) }, 0);
    assert_eq!(unsafe { CStr::from_ptr(info.name) }, c"iFruit GameShark");
    assert_eq!(unsafe { CStr::from_ptr(info.version) }.to_str().unwrap(), env!("CARGO_PKG_VERSION"));
    menyoo_plugin_tick();
    *CATALOG.lock().unwrap() = r#"{"mode":"online","hook_installed":true}"#;
    for id in 0..=15 {
        assert_eq!(call(id, 0, &mut out), STATUS_DISABLED_IN_ONLINE_MODE);
    }
    *CATALOG.lock().unwrap() = r#"{"mode":"trainer","hook_installed":false}"#;
    assert_eq!(call(1, 0, &mut out), STATUS_UNAVAILABLE);
    *CATALOG.lock().unwrap() = TRAINER;
    assert_eq!(call(0, 0, &mut out), STATUS_APPLIED);
    assert_eq!(call(16, 0, &mut out), STATUS_UNSUPPORTED);
    assert_eq!(call(4, 0, &mut out), STATUS_APPLIED);
    assert_eq!(out, [1.0, 33.0, 33.0]);
    for id in 6..=9 {
        assert_eq!(call(id, 0, &mut out), VEHICLE_REQUIRED);
    }
    for (id, arg) in [(1,1), (5,-1), (5,2), (13,-1), (13,1440), (14,-1), (14,10), (15,0), (15,60)] {
        assert_eq!(call(id, arg, &mut out), STATUS_INVALID_ARG);
    }
    assert_eq!(call(12, 0, &mut [f32::NAN;3]), STATUS_INVALID_ARG);
    assert_eq!(call(12, 0, &mut [f32::INFINITY;3]), STATUS_INVALID_ARG);
    assert_eq!(call(11, 0, &mut out), STATUS_APPLIED);
    assert_eq!(out, LOCATION);
    assert!(EVENTS.lock().unwrap().is_empty());
    *VEHICLE.lock().unwrap() = true;
    for (id, name) in [
        (1, "heal"), (2, "clean_player"), (3, "clear_wanted"),
        (6, "repair_vehicle"), (7, "clean_vehicle"), (8, "flip_vehicle"),
        (9, "refill_fuel"), (10, "tp_waypoint"),
    ] {
        assert_eq!(call(id, 0, &mut out), STATUS_QUEUED);
        assert_eq!(EVENTS.lock().unwrap().pop(), Some(Event::Action(name.into(), 0)));
    }
    assert_eq!(call(12, 0, &mut out), STATUS_QUEUED);
    for (id, arg) in [(5,1), (5,0), (13,0), (13,1439), (14,0), (14,9), (15,25), (15,50), (15,75), (15,100)] {
        assert_eq!(call(id, arg, &mut out), STATUS_APPLIED);
    }
    menyoo_plugin_shutdown();
    assert_eq!(call(13, 40, &mut out), INACTIVE);
    assert_eq!(*EVENTS.lock().unwrap(), [
        Event::Teleport(LOCATION), Event::Toggle("god_mode".into(), true),
        Event::Toggle("god_mode".into(), false), Event::Time(0,0,0), Event::Time(23,59,0),
        Event::Weather(0,false), Event::Weather(9,false),
        Event::Speed(0.25), Event::Speed(0.50), Event::Speed(0.75), Event::Speed(1.0),
    ]);
}

#[test]
fn vehicle_queue_requires_a_valid_model_and_live_story_player() {
    let _serial = MOCK_LOCK.lock().unwrap();
    let spawn = gameshark_spawn_vehicle_v1;
    let mut api = fake_api();
    let mut info = MenyooPluginInfo::default();
    EVENTS.lock().unwrap().clear();
    *VEHICLE.lock().unwrap() = false;
    assert_eq!(spawn(ITALI_RSX, 1), INACTIVE);
    api.api_version = 4;
    assert_eq!(unsafe { menyoo_plugin_init(&api, &mut info) }, 0);
    assert_eq!(spawn(ITALI_RSX, 0), STATUS_UNSUPPORTED);
    menyoo_plugin_shutdown();

    api = fake_api();
    api.get_player_pos = stub!(*mut f32 => bool);
    *CATALOG.lock().unwrap() = TRAINER;
    assert_eq!(unsafe { menyoo_plugin_init(&api, &mut info) }, 0);
    assert_eq!(spawn(ITALI_RSX, 1), STATUS_UNAVAILABLE);
    menyoo_plugin_shutdown();

    api = fake_api();
    api.spawn_vehicle = stub!(u64, bool => bool);
    assert_eq!(unsafe { menyoo_plugin_init(&api, &mut info) }, 0);
    assert_eq!(spawn(ITALI_RSX, 0), STATUS_UNAVAILABLE);
    menyoo_plugin_shutdown();

    api = fake_api();
    assert_eq!(unsafe { menyoo_plugin_init(&api, &mut info) }, 0);
    for mode in [r#"{"mode":"online"}"#, r#"{"mode":"both"}"#, "{}"] {
        *CATALOG.lock().unwrap() = mode;
        assert_eq!(spawn(ITALI_RSX, 1), STATUS_DISABLED_IN_ONLINE_MODE);
    }
    *CATALOG.lock().unwrap() = r#"{"mode":"trainer","hook_installed":false}"#;
    assert_eq!(spawn(ITALI_RSX, 0), STATUS_UNAVAILABLE);
    *CATALOG.lock().unwrap() = TRAINER;
    for model in [0, u64::MAX, ITALI_RSX & 0xffffffff] {
        assert_eq!(spawn(model, 0), STATUS_INVALID_ARG);
    }
    for flag in [-1, 2] {
        assert_eq!(spawn(ITALI_RSX, flag), STATUS_INVALID_ARG);
    }
    assert!(EVENTS.lock().unwrap().is_empty());
    assert_eq!(spawn(ITALI_RSX, 0), STATUS_QUEUED);
    assert_eq!(spawn(ITALI_RSX, 1), STATUS_QUEUED);
    menyoo_plugin_shutdown();
    assert_eq!(spawn(ITALI_RSX, 1), INACTIVE);
    assert_eq!(*EVENTS.lock().unwrap(), [
        Event::Spawn(ITALI_RSX, false), Event::Spawn(ITALI_RSX, true)
    ]);
}

// Load just the two locally built modules in this disposable test process.
// A real phone frame must reflect the plugin's state across shutdown/reload.
#[cfg(windows)]
#[test]
fn compiled_phone_and_plugin_agree_on_status() {
    use std::os::windows::ffi::OsStrExt;
    use std::ffi::c_void;
    let _serial = MOCK_LOCK.lock().unwrap();
    let Some(build) = std::env::var_os("GAMESHARK_TEST_BUILD") else { return };
    let root = std::path::PathBuf::from(build);
    assert_eq!(root.canonicalize().unwrap(),
        std::path::Path::new(env!("CARGO_MANIFEST_DIR")).join("../build").canonicalize().unwrap());
    #[link(name = "kernel32")]
    unsafe extern "system" {
        fn LoadLibraryW(name: *const u16) -> *mut c_void;
        fn GetProcAddress(module: *mut c_void, name: *const c_char) -> *mut c_void;
    }
    let module = |file: &str| {
        let path: Vec<u16> = root.join(file).as_os_str().encode_wide().chain([0]).collect();
        let handle = unsafe { LoadLibraryW(path.as_ptr()) };
        assert!(!handle.is_null(), "DLL load failed for {file}");
        handle
    };
    let export = |lib: *mut c_void, name: &CStr| {
        let ptr = unsafe { GetProcAddress(lib, name.as_ptr()) };
        assert!(!ptr.is_null());
        ptr
    };
    let phone = module("mods/GameShark/Player.dll");
    // SAFETY: these exact signatures are the C exports built by build.py.
    type Update = unsafe extern "C" fn(i32,*mut *const u32) -> i32;
    let update: Update = unsafe { std::mem::transmute(export(phone,c"gameshark_update")) };
    const READY_GOLD: u32 = 0xffdc98;
    const INACTIVE_PINK: u32 = 0xff9aca;
    let banner = std::fs::read(root.join("hero.bgra")).unwrap();
    assert_eq!(banner.len(),864*360*4);
    let read_status = || unsafe {
        let mut pixels = std::ptr::null();
        assert_eq!(update(1,&mut pixels),2);
        assert!(!pixels.is_null());
        // The unshaded part of the home scene should match the baked artwork.
        for (x,y) in [(70,92),(432,180),(708,260)] {
            let start = 4*(864*y+x);
            let art = u32::from_le_bytes(banner[start..start+4].try_into().unwrap());
            assert_eq!(pixels.add(864*(148+y)+x).read() & 0xffffff,art & 0xffffff);
        }
        let color = pixels.add(864*93+611).read() & 0xffffff;
        assert_eq!(update(0,&mut pixels),0);
        color
    };
    assert_eq!(read_status(),INACTIVE_PINK);
    let plugin = module("menyooStuff/plugins/ifruit_gameshark.dll");
    let spawn: extern "C" fn(u64, i32) -> i32 =
        unsafe { std::mem::transmute(export(plugin,c"gameshark_spawn_vehicle_v1")) };
    type Init = unsafe extern "C" fn(*const MenyooPluginApi,*mut MenyooPluginInfo) -> i32;
    let init: Init = unsafe { std::mem::transmute(export(plugin,c"menyoo_plugin_init")) };
    let shutdown: extern "C" fn() = unsafe { std::mem::transmute(export(plugin,c"menyoo_plugin_shutdown")) };
    let api = fake_api();
    let mut info = MenyooPluginInfo::default();
    EVENTS.lock().unwrap().clear();
    for warp in 0..=1 {
        *CATALOG.lock().unwrap() = TRAINER;
        assert_eq!(unsafe { init(&api,&mut info) },0);
        assert_eq!(read_status(),READY_GOLD);
        assert!(EVENTS.lock().unwrap().is_empty());
        // Send every browser ID through the compiled DLL using the mock SDK.
        // Check the full u64 and seating flag on the receiving side.
        for row in include_str!("../../assets/vehicles.tsv").lines() {
            let key = row.split_once('\t').unwrap().0;
            let id = u64::from_str_radix(key.strip_prefix("0x").unwrap(),16).unwrap();
            assert_eq!(spawn(id, warp), STATUS_QUEUED, "{row}");
            assert_eq!(EVENTS.lock().unwrap().pop(), Some(Event::Spawn(id, warp == 1)), "{row}");
        }
        *CATALOG.lock().unwrap() = r#"{"mode":"online"}"#;
        assert_eq!(read_status(),INACTIVE_PINK);
        assert_eq!(spawn(ITALI_RSX, warp), STATUS_DISABLED_IN_ONLINE_MODE);
        *CATALOG.lock().unwrap() = TRAINER;
        shutdown();
        assert_eq!(spawn(ITALI_RSX, warp), INACTIVE);
        assert_eq!(read_status(),INACTIVE_PINK);
    }
    assert!(EVENTS.lock().unwrap().is_empty());
}
