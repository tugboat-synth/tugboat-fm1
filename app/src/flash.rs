// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Matej Pevec and Tugboat contributors
//! Tugboat Flasher in the editor: its controller (the tugboat-flasher crate) does all of it and keeps its safety rules;
//! this shows its state to the page (web/flasher.js) and takes the page's choices.
//! Nothing is connected before the page asks for it, and nothing is written before it starts the plan it showed.

use serde_json::{Map, Value, json};
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::mpsc::{SyncSender, sync_channel};
use std::sync::{Mutex, OnceLock};
use std::time::Duration;
use tauri::WebviewWindow;
use tauri::ipc::Channel;
use tugboat_flasher::controller::{BootSource, Controller, FileKind, Mode, Phase, Shared};
use tugboat_flasher::{formats::AppStatus, scsi::sim, sectormap::Region, sectormap::region_ranges};

/// The controller, once the page watches it, and what makes the page see its state.
static FLASH: OnceLock<(Controller, SyncSender<()>)> = OnceLock::new();
static PAGE: Mutex<Option<Channel<Value>>> = Mutex::new(None);

/// a Debug name as the page has it: Mode::Backup -> "backup"
fn word(v: impl std::fmt::Debug) -> String {
    format!("{v:?}").to_lowercase()
}

fn state(s: &Shared) -> Value {
    let files: Map<String, Value> = [FileKind::Restore, FileKind::Firmware, FileKind::Stock, FileKind::BootFile]
        .into_iter().filter_map(|k| Some((word(k), s.file(k)?.into()))).collect();
    let marks: Map<String, Value> = s.marks.iter().map(|(at, m)| (at.to_string(), word(m).into())).collect();
    json!({
        "phase": word(s.phase), "busy": s.busy, "picking": s.picking, "sim": sim::file().is_some(),
        "found": s.found.is_some(), "multiple": s.multiple, "midi": s.midi,
        "device": s.device.as_ref().map(|d| json!({
            "model": d.model, "certain": d.certain, "evidence": d.evidence, "firmware": d.firmware, "bootloader": d.bootloader,
            "app": d.app.text(), "ok": d.app == AppStatus::Ok, "partial": d.app == AppStatus::Unverified,
        })),
        "map": s.map.iter().map(|r| r.name()).collect::<Vec<_>>(),
        "regions": Region::LEGEND.iter().map(|&r| (r.name(), region_ranges(&s.map, r))).filter(|r| !r.1.is_empty()).collect::<Vec<_>>(),
        "marks": marks, "stage": s.stage.map(word), "pct": s.pct,
        "plan": s.plan.as_ref().map(|p| json!({
            "id": s.plan_id, "kind": word(&p.kind), "title": p.title, "count": p.count, "ranges": p.ranges,
            "notes": p.notes, "warnings": p.warnings, "ready": p.ready,
        })),
        "alert": s.alert.as_ref().map(|(k, t)| (word(k), t)),
        "mode": word(s.mode), "files": files, "keepBoot": s.keep_boot, "source": word(s.boot_source), "open": s.open_version,
        "recovery": s.recovery_name, "saved": s.manual_backup_name(),
        "last": s.backups.first().map(|b| json!({ "name": b.name, "time": b.time })),
        "log": &s.log[s.log.len().saturating_sub(60)..],
    })
}

static BY_PAGE: AtomicBool = AtomicBool::new(false);

/// The page's own install, over MIDI, begins or ends.
#[tauri::command]
pub fn flash_page(on: bool) {
    BY_PAGE.store(on, Ordering::Relaxed);
}

/// Is the flash being written? Then the program must not end.
pub fn writing() -> bool {
    BY_PAGE.load(Ordering::Relaxed) || FLASH.get().is_some_and(|(c, _)| c.snapshot().phase == Phase::Working)
}

fn controller() -> Result<&'static Controller, String> {
    FLASH.get().map(|f| &f.0).ok_or_else(|| "not started".into())
}

/// Starts looking for a unit, and sends the page the state now and after each change (a reloaded page takes over).
#[tauri::command]
pub fn flash_watch(to: Channel<Value>) {
    if sim::file().is_none() {
        let _ = super::midi_ports();                               // (CoreMIDI's first client is this thread's: see Midi)
    }
    *PAGE.lock().unwrap() = Some(to);
    let (_, tell) = FLASH.get_or_init(|| {
        let (tell, told) = sync_channel(1);
        let c = Controller::manual({
            let tell = tell.clone();
            move || { let _ = tell.try_send(()); }
        });
        let seen = c.clone();
        std::thread::spawn(move || while told.recv().is_ok() {
            std::thread::sleep(Duration::from_millis(50));         // (many changes, one message)
            let v = state(&seen.snapshot());
            if let Some(to) = &*PAGE.lock().unwrap() {
                let _ = to.send(v);
            }
        });
        (c, tell)
    });
    let _ = tell.try_send(());
}

/// a running unit into download mode, then connected
#[tauri::command(async)]
pub fn flash_download_mode() -> Result<(), String> {
    controller()?.enter_download_mode();
    Ok(())
}

/// the unit in download mode: reads its flash (macOS asks for an administrator's password)
#[tauri::command(async)]
pub fn flash_connect() -> Result<(), String> {
    controller()?.connect_found();
    Ok(())
}

/// what to do, and how: a name of Mode, or an option of one
#[tauri::command(async)]
pub fn flash_choose(what: String) -> Result<(), String> {
    let c = controller()?;
    let s = c.snapshot();
    if s.busy || s.picking {                                       // (an option would wait for the write to end)
        return Ok(());
    }
    match what.as_str() {
        "backup" => c.select_mode(Mode::Backup),
        "restore" => c.select_mode(Mode::Restore),
        "firmware" => c.select_mode(Mode::Firmware),
        "bootloader" => c.select_mode(Mode::Bootloader),
        "keepboot" => c.set_keep_boot(!s.keep_boot),
        "open" => c.set_boot_source(BootSource::Open),
        "stock" => c.set_boot_source(BootSource::Stock),
        "file" => c.set_boot_source(BootSource::File),
        "fm1" | "smk37" => c.set_model(&what),
        _ => return Err(format!("{what}?")),
    }
    c.dismiss();
    Ok(())
}

/// The tests' choice of a file, as no script can use the system's window (the --drive build only).
fn driven() -> Option<std::path::PathBuf> {
    if cfg!(feature = "drive") { std::env::var_os("TUGBOAT_PICK").map(Into::into) } else { None }
}

/// the system's window to choose the file this mode needs
#[tauri::command]
pub fn flash_file(win: WebviewWindow) -> Result<(), String> {
    let c = controller()?;
    let s = c.snapshot();
    let kind = match (s.mode, s.boot_source) {
        (Mode::Restore, _) => FileKind::Restore,
        (Mode::Firmware, _) => FileKind::Firmware,
        (Mode::Bootloader, BootSource::Stock) => FileKind::Stock,
        (Mode::Bootloader, BootSource::File) => FileKind::BootFile,
        _ => return Ok(()),
    };
    match driven() {
        Some(p) => c.choose_path(kind, p),
        None => c.choose_file(kind, rfd::FileDialog::new().set_parent(&win)),
    }
    Ok(())
}

/// The firmware that came with the app (the site in it), as the file to install. It is only chosen: nothing is written.
#[tauri::command(async)]
pub fn flash_bundled(app: tauri::AppHandle, name: String) -> Result<(), String> {
    use tauri::Manager;
    let c = controller()?;
    let s = c.snapshot();
    if s.busy || s.picking {
        return Ok(());
    }
    let ok = name.ends_with(".fwsc") && name.bytes().all(|b| b.is_ascii_alphanumeric() || b"-.".contains(&b));
    let file = ok.then(|| app.asset_resolver().get(format!("firmware/{name}"))).flatten().ok_or("The firmware is not in this app.")?;
    let dir = app.path().app_cache_dir().map_err(|e| e.to_string())?;
    let path = dir.join(&name);
    std::fs::create_dir_all(&dir).and_then(|()| std::fs::write(&path, file.bytes())).map_err(|e| e.to_string())?;
    c.select_mode(Mode::Firmware);
    c.dismiss();
    c.choose_path(FileKind::Firmware, path);
    Ok(())
}

/// Writes the plan, if it is still the one the page showed (its id); a backup asks where to save it.
#[tauri::command]
pub fn flash_start(win: WebviewWindow, plan: u64) -> Result<(), String> {
    let c = controller()?;
    if c.snapshot().mode != Mode::Backup {
        c.confirm_plan(plan);
    } else if let Some(p) = driven() {
        c.save_backup_to(p);
    } else {
        c.save_backup(rfd::FileDialog::new().set_parent(&win));
    }
    Ok(())
}

/// the result was read
#[tauri::command(async)]
pub fn flash_dismiss() -> Result<(), String> {
    controller()?.dismiss();
    Ok(())
}

/// out of download mode: the unit starts its firmware
#[tauri::command(async)]
pub fn flash_restart() -> Result<(), String> {
    controller()?.restart();
    Ok(())
}

#[tauri::command(async)]
pub fn flash_folder() -> Result<(), String> {
    controller()?.open_backups();
    Ok(())
}
