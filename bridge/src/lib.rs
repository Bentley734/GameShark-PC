//! GameShark's explicit, single-player commands through the public Menyoo SDK.
//! No actions run at plugin startup, on tick, or on shutdown.
use menyoo_plugin_sdk::{
    define_menyoo_plugin, PluginContext, STATUS_APPLIED, STATUS_DISABLED_IN_ONLINE_MODE,
    STATUS_INVALID_ARG, STATUS_QUEUED, STATUS_UNAVAILABLE, STATUS_UNSUPPORTED,
};
use std::sync::RwLock;

const INACTIVE: i32 = -5;
const VEHICLE_REQUIRED: i32 = -6;

// PluginContext's callbacks are thread safe until shutdown. Keep the read
// guard throughout a phone call so a hot unload waits for it to finish.
static HOST: RwLock<Option<PluginContext>> = RwLock::new(None);

fn init(ctx: PluginContext) -> Result<(), String> {
    *HOST.write().unwrap_or_else(|e| e.into_inner()) = Some(ctx);
    Ok(())
}

fn shutdown(_: PluginContext) {
    *HOST.write().unwrap_or_else(|e| e.into_inner()) = None;
}

define_menyoo_plugin! {
    name: "iFruit GameShark",
    version: "0.2.0",
    author: "Bentley734",
    description: "Single-player GameShark commands from the iFruit phone.",
    init: init,
    shutdown: shutdown,
}

// Only two top-level fields of the local SDK's JSON catalog are needed.
// Ignore strings and nested objects in the action/feature lists. Never
// assume a missing or unknown mode is the trainer build.
fn catalog_status(json: &str) -> i32 {
    let Some(body) = json.trim_end_matches('\0').trim().strip_prefix('{').and_then(|s| s.strip_suffix('}')) else {
        return STATUS_DISABLED_IN_ONLINE_MODE;
    };
    let mut quoted = false;
    let mut escaped = false;
    let mut depth = 0usize;
    let mut trainer = false;
    let mut ready = None;
    let mut start = 0;
    for (i, b) in body.bytes().chain([b',']).enumerate() {
        if quoted {
            if escaped {
                escaped = false;
            } else if b == b'\\' {
                escaped = true;
            } else if b == b'"' {
                quoted = false;
            }
            continue;
        }
        match b {
            b'"' => quoted = true,
            b'{' | b'[' => depth += 1,
            b'}' | b']' if depth > 0 => depth -= 1,
            b'}' | b']' => return STATUS_DISABLED_IN_ONLINE_MODE,
            b',' if depth == 0 => {
                let Some((key, value)) = body[start..i].split_once(':') else {
                    return STATUS_DISABLED_IN_ONLINE_MODE;
                };
                match key.trim() {
                    "\"mode\"" if !trainer && value.trim() == "\"trainer\"" => trainer = true,
                    "\"mode\"" => return STATUS_DISABLED_IN_ONLINE_MODE,
                    "\"hook_installed\"" if ready.is_none() => ready = Some(value.trim() == "true"),
                    "\"hook_installed\"" => return STATUS_UNAVAILABLE,
                    _ => {}
                }
                start = i + 1;
            }
            _ => {}
        }
    }
    if !trainer || quoted || depth != 0 {
        STATUS_DISABLED_IN_ONLINE_MODE
    } else if ready == Some(false) {
        STATUS_UNAVAILABLE
    } else {
        STATUS_APPLIED
    }
}

// Recheck mode on each request, including after a plugin reload or mode switch.
fn with_trainer(command: impl FnOnce(PluginContext) -> i32 + std::panic::UnwindSafe) -> i32 {
    std::panic::catch_unwind(|| {
        let host = HOST.read().unwrap_or_else(|e| e.into_inner());
        let Some(ctx) = *host else { return INACTIVE };
        if !ctx.has_v5() {
            return STATUS_UNSUPPORTED;
        }
        match catalog_status(&ctx.list_trainer_capabilities()) {
            STATUS_APPLIED => command(ctx),
            error => error,
        }
    }).unwrap_or(STATUS_UNAVAILABLE)
}

fn player_position(ctx: PluginContext) -> Option<[f32; 3]> {
    ctx.player_pos().filter(|pos| pos.iter().all(|v| v.is_finite()))
}

fn dispatch(ctx: PluginContext, action: i32, arg: i32, xyz: &mut [f32; 3]) -> i32 {
    let valid = match action {
        5 => matches!(arg, 0 | 1),
        12 => arg == 0 && xyz.iter().all(|v| v.is_finite()),
        13 => (0..1440).contains(&arg),
        14 => (0..=9).contains(&arg),
        15 => matches!(arg, 25 | 50 | 75 | 100),
        0..=11 => arg == 0,
        _ => return STATUS_UNSUPPORTED,
    };
    if !valid {
        return STATUS_INVALID_ARG;
    }
    if matches!(action, 6..=9) && ctx.current_vehicle().is_none() {
        return VEHICLE_REQUIRED;
    }
    let invoke = |name: &str| ctx.invoke_trainer_action_u64(name, 0);
    let applied = |ok| if ok { STATUS_APPLIED } else { STATUS_UNAVAILABLE };
    match action {
        0 | 11 => match player_position(ctx) {
            Some(pos) => {
                if action == 11 {
                    *xyz = pos;
                }
                STATUS_APPLIED
            }
            _ => STATUS_UNAVAILABLE,
        },
        1 => invoke("heal"),
        2 => invoke("clean_player"),
        3 => invoke("clear_wanted"),
        4 => match ctx.get_trainer_feature("god_mode") {
            Ok(value) if value.is_finite() => {
                xyz[0] = value;
                STATUS_APPLIED
            }
            Ok(_) => STATUS_UNAVAILABLE,
            Err(code) => code,
        },
        5 => applied(ctx.set_trainer_feature("god_mode", arg == 1)),
        6 => invoke("repair_vehicle"),
        7 => invoke("clean_vehicle"),
        8 => invoke("flip_vehicle"),
        9 => invoke("refill_fuel"),
        10 => invoke("tp_waypoint"),
        12 => if ctx.teleport_player(*xyz) { STATUS_QUEUED } else { STATUS_UNAVAILABLE },
        13 => applied(ctx.set_time(arg / 60, arg % 60, 0)),
        14 => applied(ctx.set_weather(arg, false)),
        15 => applied(ctx.set_time_scale(arg as f32 / 100.0)),
        _ => STATUS_UNSUPPORTED,
    }
}

/// Dispatch one explicit GameShark UI command. See gameshark.h for the ABI.
///
/// # Safety
/// The caller must hold a module reference and provide at least three aligned,
/// writable floats for the duration of this call. Action 12 reads all three.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn gameshark_command_v1(action: i32, arg: i32, out: *mut f32) -> i32 {
    if out.is_null() || !out.is_aligned() {
        return STATUS_INVALID_ARG;
    }
    with_trainer(|ctx| {
        let mut xyz = if action == 12 {
            // SAFETY: the C contract supplies three initialized floats here.
            unsafe { out.cast::<[f32; 3]>().read() }
        } else {
            [0.0; 3]
        };
        let result = dispatch(ctx, action, arg, &mut xyz);
        if result == STATUS_APPLIED {
            // SAFETY: only these successful reads produce caller-visible data.
            match action {
                4 => unsafe { out.write(xyz[0]) },
                11 => unsafe { out.cast::<[f32; 3]>().write(xyz) },
                _ => {}
            }
        }
        result
    })
}

// Share the phone's catalog and keep model IDs out of the 32-bit action ABI.
fn vehicle_models() -> impl Iterator<Item = u64> {
    include_str!("../../assets/vehicles.tsv").lines().filter_map(|line| {
        let (field, _) = line.split_once('\t')?;
        let hex = field.strip_prefix("0x")?;
        if hex.len() != 16 {
            return None;
        }
        u64::from_str_radix(hex, 16).ok().filter(|&id| id != 0)
    })
}

/// A successful request only means the SDK queued the model for streaming.
#[unsafe(no_mangle)]
pub extern "C" fn gameshark_spawn_vehicle_v1(model: u64, warp_inside: i32) -> i32 {
    with_trainer(|ctx| {
        if !matches!(warp_inside, 0 | 1) || !vehicle_models().any(|id| id == model) {
            return STATUS_INVALID_ARG;
        }
        if player_position(ctx).is_none() {
            return STATUS_UNAVAILABLE;
        }
        if ctx.spawn_vehicle(model, warp_inside == 1) {
            STATUS_QUEUED
        } else {
            STATUS_UNAVAILABLE
        }
    })
}

#[cfg(test)]
mod tests;
