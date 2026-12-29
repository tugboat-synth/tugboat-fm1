// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Matej Pevec and Tugboat contributors
//! The Tugboat web editor as a desktop app: the website's own pages (build/app/site, inside the program) in the system's
//! web view, and what that lacks: MIDI, confirm() and prompt() (web.js), files saved to Downloads, links in the browser. And Tugboat
//! Flasher (flash.rs).
//! Made and installed by tools/app.sh.
#![cfg_attr(windows, windows_subsystem = "windows")]

mod flash;

use midir::{Ignore, MidiInput, MidiInputConnection, MidiOutput, MidiOutputConnection};
use std::cell::RefCell;
use std::collections::HashMap;
use std::path::{Path, PathBuf};
use std::process::Command;
use tauri::ipc::{Channel, InvokeBody, InvokeResponseBody, Request};
use tauri::webview::{DownloadEvent, NewWindowResponse};
use tauri::{Manager, Url, WebviewUrl, WebviewWindowBuilder};

const NAME: &str = "Tugboat Editor";

/// Everything MIDI, on the main thread only (commands that are not async run there): CoreMIDI tells the thread that asked
/// first, by its run loop, which devices come and go.
#[derive(Default)]
struct Midi {
    look_in: Option<MidiInput>,
    look_out: Option<MidiOutput>,
    ins: HashMap<String, MidiInputConnection<()>>,
    outs: HashMap<String, MidiOutputConnection>,
    to: Option<Channel<InvokeResponseBody>>,
}
thread_local!(static MIDI: RefCell<Midi> = RefCell::default());

fn text(e: impl std::fmt::Display) -> String {
    e.to_string()
}

/// a reloaded page starts over
#[tauri::command]
fn midi_start(to: Channel<InvokeResponseBody>) {
    MIDI.with_borrow_mut(|m| {
        m.ins.clear();
        m.outs.clear();
        m.to = Some(to);
    });
}

/// (is an input, id, name) of each port
#[tauri::command]
fn midi_ports() -> Result<Vec<(bool, String, String)>, String> {
    MIDI.with_borrow_mut(|m| {
        if m.look_in.is_none() {
            m.look_in = Some(MidiInput::new(NAME).map_err(text)?);
            m.look_out = Some(MidiOutput::new(NAME).map_err(text)?);
        }
        let mut all = vec![];
        if let (Some(i), Some(o)) = (&m.look_in, &m.look_out) {
            all.extend(i.ports().iter().filter_map(|p| Some((true, p.id(), i.port_name(p).ok()?))));
            all.extend(o.ports().iter().filter_map(|p| Some((false, p.id(), o.port_name(p).ok()?))));
        }
        Ok(all)
    })
}

#[tauri::command]
fn midi_open(input: bool, id: String) -> Result<(), String> {
    MIDI.with_borrow_mut(|m| {
        if input {
            if m.ins.contains_key(&id) {
                return Ok(());
            }
            let to = m.to.clone().ok_or("not started")?;
            let mut i = MidiInput::new(NAME).map_err(text)?;
            i.ignore(Ignore::None);
            let port = i.find_port_by_id(&id).ok_or("the port is gone")?;
            let mut head = vec![u8::try_from(id.len()).map_err(text)?];
            head.extend(id.as_bytes());
            let c = i.connect(&port, "editor in", move |_, d, _| {
                let _ = to.send(InvokeResponseBody::Raw([&head[..], d].concat()));
            }, ()).map_err(text)?;
            m.ins.insert(id, c);
        } else {
            m.out(&id)?;
        }
        Ok(())
    })
}

#[tauri::command]
fn midi_close(input: bool, id: String) {
    MIDI.with_borrow_mut(|m| if input { drop(m.ins.remove(&id)) } else { drop(m.outs.remove(&id)) });
}

impl Midi {
    fn out(&mut self, id: &str) -> Result<&mut MidiOutputConnection, String> {
        if !self.outs.contains_key(id) {
            let o = MidiOutput::new(NAME).map_err(text)?;
            let port = o.find_port_by_id(id).ok_or("the port is gone")?;
            self.outs.insert(id.into(), o.connect(&port, "editor out").map_err(text)?);
        }
        self.outs.get_mut(id).ok_or_else(|| "the port is gone".into())
    }
}

/// messages one after another: the id's length (2 bytes), the message's (4), the id, the message
#[tauri::command]
fn midi_send(request: Request<'_>) -> Result<(), String> {
    let InvokeBody::Raw(b) = request.body() else { return Err("no bytes".into()) };
    MIDI.with_borrow_mut(|m| {
        let mut b = &b[..];
        while let Some((head, rest)) = b.split_first_chunk::<6>() {
            let (n, len) = (u16::from_le_bytes([head[0], head[1]]) as usize, u32::from_le_bytes([head[2], head[3], head[4], head[5]]) as usize);
            let (Some(id), Some(d)) = (rest.get(..n), rest.get(n..n + len)) else { return Err("cut short".into()) };
            m.out(std::str::from_utf8(id).map_err(text)?)?.send(d).map_err(text)?;
            b = &rest[n + len..];
        }
        Ok(())
    })
}

/// prompt() (not on Windows, whose web view has its own): rfd has no field to type in, so the system's own; the texts go as arguments, never as code
fn prompt(say: &str, def: &str) -> Option<String> {
    let out = if cfg!(target_os = "macos") {
        Command::new("osascript").args(["-e", "on run a", "-e", "activate", "-e",
            "return text returned of (display dialog (item 1 of a) default answer (item 2 of a) with title \"Tugboat Editor\")",
            "-e", "end run", "--", say, def]).output()
    } else {
        Command::new("zenity").args(["--entry", "--title", NAME, "--text", say, "--entry-text", def]).output()
    };
    let out = out.ok().filter(|o| o.status.success())?;
    Some(String::from_utf8_lossy(&out.stdout).trim_end_matches(['\r', '\n']).into())
}

fn browser(url: &Url) {
    if matches!(url.scheme(), "http" | "https" | "mailto") {
        let (open, first): (_, &[&str]) = if cfg!(target_os = "macos") { ("open", &[]) }
            else if cfg!(windows) { ("rundll32", &["url.dll,FileProtocolHandler"]) }
            else { ("xdg-open", &[]) };
        let _ = Command::new(open).args(first).arg(url.as_str()).spawn();
    }
}

/// a name not taken yet: file.json, file 2.json ..
fn free(dir: &Path, name: &Path) -> PathBuf {
    let (stem, ext) = (name.file_stem().unwrap_or_default().to_string_lossy(), name.extension().map(|e| format!(".{}", e.to_string_lossy())).unwrap_or_default());
    (1u32..).map(|k| dir.join(if k == 1 { format!("{stem}{ext}") } else { format!("{stem} {k}{ext}") })).find(|p| !p.exists()).unwrap_or_else(|| dir.join(name))
}

#[cfg(feature = "drive")]
#[tauri::command]
fn drive_say(app: tauri::AppHandle, line: String, end: bool) {
    println!("{line}");
    if end {
        app.exit(0);
    }
}
#[cfg(not(feature = "drive"))]
#[tauri::command]
fn drive_say() {}

/// The app's menu. Quit, but not while the flash is written: macOS's own ends the program at once. Undo and Redo: the editor's
/// (window.tugUndo), as macOS's know only text fields.
#[cfg(target_os = "macos")]
fn menu(app: &tauri::AppHandle) -> tauri::Result<tauri::menu::Menu<tauri::Wry>> {
    use tauri::menu::{Menu, MenuItem};
    let menu = Menu::default(app)?;
    if let Some(own) = menu.items()?.first().and_then(|m| m.as_submenu()) {
        own.remove_at(own.items()?.len() - 1)?;
        own.append(&MenuItem::with_id(app, "quit", format!("Quit {NAME}"), true, Some("CmdOrCtrl+Q"))?)?;
    }
    for edit in menu.items()?.iter().filter_map(|m| m.as_submenu()).filter(|m| m.text().is_ok_and(|t| t == "Edit")) {
        edit.remove_at(1)?;
        edit.remove_at(0)?;
        edit.insert(&MenuItem::with_id(app, "undo", "Undo", true, Some("CmdOrCtrl+Z"))?, 0)?;
        edit.insert(&MenuItem::with_id(app, "redo", "Redo", true, Some("CmdOrCtrl+Shift+Z"))?, 1)?;
    }
    Ok(menu)
}

/// Asked to end while the FM-1 is being written: the page says why not.
fn wait(app: &tauri::AppHandle) {
    if let Some(w) = app.get_webview_window("main") {
        let _ = w.eval("window.tugWait && tugWait()");
    }
}

/// The page fills the window, also where macOS left it at an older size: a strip beside it, and its end out of reach.
/// Once the size has settled; `lay` also has the page laid out anew where its frame is right.
#[cfg(target_os = "macos")]
fn refit(w: &tauri::Window, lay: bool) {
    use std::sync::atomic::{AtomicU32, Ordering::Relaxed};
    static LAST: AtomicU32 = AtomicU32::new(0);
    static LAY: std::sync::atomic::AtomicBool = std::sync::atomic::AtomicBool::new(false);
    LAY.fetch_or(lay, Relaxed);
    let (me, app) = (LAST.fetch_add(1, Relaxed) + 1, w.app_handle().clone());
    std::thread::spawn(move || {
        std::thread::sleep(std::time::Duration::from_millis(250));
        if LAST.load(Relaxed) != me {
            return;
        }
        let lay = LAY.swap(false, Relaxed);
        if let Some(w) = app.get_webview_window("main") {
            let _ = w.with_webview(move |v| {
                // (on the main thread; the web view lives as long as its window)
                let v = unsafe { &*v.inner().cast::<objc2_app_kit::NSView>() };
                let Some(up) = (unsafe { v.superview() }) else { return };
                let full = up.bounds();
                if lay || v.frame() != full {
                    let mut less = full;
                    less.size.height -= 1.0;
                    v.setFrame(less);
                    v.setFrame(full);
                }
            });
        }
    });
}

fn main() {
    // the flasher's administrator helper: it starts this program again as that
    let args: Vec<String> = std::env::args().skip(1).collect();
    if let Some(code) = tugboat_flasher::helper(&args) {
        std::process::exit(code);
    }
    let app = tauri::Builder::default();
    #[cfg(target_os = "macos")]
    let app = app.menu(menu).on_menu_event(|app, e| match e.id().as_ref() {
        "quit" if flash::writing() => wait(app),
        "quit" => app.exit(0),
        k @ ("undo" | "redo") => if let Some(w) = app.get_webview_window("main") {
            let _ = w.eval(format!("window.tugUndo && tugUndo({})", k == "redo"));
        },
        _ => {}
    });
    #[cfg(not(feature = "drive"))]                                 // where the window was, and how big
    let app = {
        use tauri_plugin_window_state::StateFlags;
        app.plugin(tauri_plugin_window_state::Builder::new().with_state_flags(StateFlags::SIZE | StateFlags::POSITION | StateFlags::MAXIMIZED).build())
    };
    app
        .on_window_event(|w, e| match e {
            tauri::WindowEvent::CloseRequested { api, .. } if flash::writing() => { api.prevent_close(); wait(w.app_handle()) }
            #[cfg(target_os = "macos")]
            tauri::WindowEvent::Resized(_) | tauri::WindowEvent::ScaleFactorChanged { .. } => refit(w, true),
            #[cfg(target_os = "macos")]
            tauri::WindowEvent::Focused(true) => refit(w, false),
            _ => {}
        })
        .invoke_handler(tauri::generate_handler![midi_start, midi_ports, midi_open, midi_close, midi_send, drive_say,
            flash::flash_watch, flash::flash_page, flash::flash_download_mode, flash::flash_connect, flash::flash_choose, flash::flash_file, flash::flash_bundled,
            flash::flash_start, flash::flash_dismiss, flash::flash_restart, flash::flash_folder])
        .register_asynchronous_uri_scheme_protocol("tugask", |ctx, req, back| {
            let app = ctx.app_handle().clone();
            std::thread::spawn(move || {
                let kind = req.uri().path().trim_matches('/').to_string();
                let [say, def]: [String; 2] = serde_json::from_slice(req.body()).unwrap_or_default();
                let answer = move |v: String| back.respond(tauri::http::Response::builder().header("Access-Control-Allow-Origin", "*").body(v.into_bytes()).unwrap());
                if kind == "prompt" {
                    return answer(prompt(&say, &def).map_or("null".into(), |s| serde_json::Value::from(s).to_string()));
                }
                let win = app.get_webview_window("main");
                let _ = app.run_on_main_thread(move || {
                    let b = if kind == "confirm" { rfd::MessageButtons::OkCancel } else { rfd::MessageButtons::Ok };
                    let mut d = rfd::MessageDialog::new().set_title(NAME).set_description(say).set_buttons(b);
                    if let Some(w) = &win {
                        d = d.set_parent(w);                       // (on the window; without it macOS asks from outside the app)
                    }
                    let r = d.show();
                    answer((r == rfd::MessageDialogResult::Ok).to_string());
                });
            });
        })
        .setup(|app| {
            let title = option_env!("TUGBOAT_VERSION").map_or(NAME.into(), |v| format!("{NAME} {v}"));
            let win = WebviewWindowBuilder::new(app, "main", WebviewUrl::App("webapp/editor/index.html".into()))
                .title(title)
                .inner_size(1360.0, 920.0)
                .min_inner_size(420.0, 520.0)
                .background_color(tauri::window::Color(0x0A, 0x0A, 0x0C, 0xFF))
                .disable_drag_drop_handler()                       // the page takes dropped files itself
                .initialization_script(include_str!("web.js"))
                .on_navigation(|u| {
                    // (the editor only: what else the website has opens in the browser)
                    let own = matches!(u.scheme(), "about" | "blob" | "data") || (u.scheme() == "tauri" || u.host_str() == Some("tauri.localhost")) && u.path().starts_with("/webapp/editor/");   // (Windows: http)
                    if !own {
                        browser(u);
                    }
                    own
                })
                .on_new_window(|u, _| {
                    browser(&u);
                    NewWindowResponse::Deny
                })
                .on_download(|w, e| {
                    if let DownloadEvent::Requested { destination, .. } = e
                        && let Ok(dir) = w.path().download_dir()
                    {
                        let name = destination.file_name().map_or("tugboat".into(), PathBuf::from);
                        *destination = free(&dir, &name);
                    }
                    true
                });
            // the page's header is the title bar (data-tauri-drag-region), with macOS's buttons on it
            #[cfg(target_os = "macos")]
            let win = win
                .title_bar_style(tauri::TitleBarStyle::Overlay)
                .hidden_title(true)
                .traffic_light_position(tauri::LogicalPosition::new(18.0, 26.0));
            win.build()?;
            #[cfg(feature = "drive")]
            if let Some(js) = std::env::var_os("TUGBOAT_DRIVE").and_then(|p| std::fs::read_to_string(p).ok()) {
                let w = app.get_webview_window("main").unwrap();
                let _ = (w.set_always_on_top(true), w.set_visible_on_all_workspaces(true));   // (covered, it is not drawn)
                std::thread::spawn(move || {
                    std::thread::sleep(std::time::Duration::from_secs(3));
                    let _ = w.eval(js);
                });
            }
            Ok(())
        })
        .run(tauri::generate_context!())
        .expect("the window did not open");
}
