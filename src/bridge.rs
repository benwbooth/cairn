//! Rust <-> QML bridge (`Cairn` QObject).
//! All restic, rclone, SQLite, keyring, and systemd work runs off the UI thread.

#[cxx_qt::bridge]
pub mod ffi {
    unsafe extern "C++" {
        include!("cxx-qt-lib/qstring.h");
        type QString = cxx_qt_lib::QString;
    }

    unsafe extern "C++" {
        include!("native_helpers.h");
        fn cairn_create_app();
        fn cairn_run(url: &QString, import_path: &QString) -> i32;
        fn cairn_set_icon_theme(dark: bool);
        fn cairn_grab_windows(path: &QString);
        fn cairn_copy_text(text: &QString);
    }

    extern "RustQt" {
        #[qobject]
        #[qml_element]
        /// Full state snapshot JSON (repos, plans, operations, timers, rclone, live).
        #[qproperty(QString, status_json, cxx_name = "statusJson")]
        /// Active running operations JSON array (updated live ~4x/sec while running).
        #[qproperty(QString, live_json, cxx_name = "liveJson")]
        type Cairn = super::CairnRust;
    }

    impl cxx_qt::Threading for Cairn {}

    #[auto_cxx_name]
    extern "RustQt" {
        /// Async response to a background `call(key, cmd, args)` or `choose_folder`.
        #[qsignal]
        fn async_reply(self: Pin<&mut Cairn>, key: QString, json: QString);
        /// Another `cairn` window launch requested raising this window.
        #[qsignal]
        fn activate_requested(self: Pin<&mut Cairn>, json: QString);

        #[qinvokable]
        fn start(self: Pin<&mut Cairn>);
        #[qinvokable]
        fn call(self: &Cairn, key: &QString, cmd: &QString, args_json: &QString);
        #[qinvokable]
        fn refresh(self: &Cairn);
        #[qinvokable]
        fn choose_folder(self: &Cairn, key: &QString, current: &QString);
        #[qinvokable]
        fn open_path(self: &Cairn, path: &QString);
        #[qinvokable]
        fn show_in_files(self: &Cairn, path: &QString);
        #[qinvokable]
        fn open_url(self: &Cairn, url: &QString);
        #[qinvokable]
        fn copy_text(self: &Cairn, text: &QString);
        #[qinvokable]
        fn env(self: &Cairn, name: &QString) -> QString;
        #[qinvokable]
        fn set_icon_theme(self: &Cairn, dark: bool);
        #[qinvokable]
        fn grab_windows(self: &Cairn, path: &QString);
    }
}

pub use crate::controller::CairnRust;
