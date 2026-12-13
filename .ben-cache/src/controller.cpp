#include "ben_common.hpp"

void controller__refresh_state(CairnController& ctl) {
  BEN_TRACE_FN("controller__refresh_state", "src/controller.ben", 98);
  BEN_TRACE_LINE(99);
  ctl.cfg = core_config__load_config();
  BEN_TRACE_LINE(100);
  ctl.stats = core_db__cairn_load_stats();
  BEN_TRACE_LINE(101);
  auto db = core_db__open_db();
  BEN_TRACE_LINE(102);
  ctl.operations = core_db__list_operations(db, ben::String(""), ben::String(""), static_cast<int64_t>(100LL));
  BEN_TRACE_LINE(103);
  auto snap_repo = ben::String("");
  BEN_TRACE_LINE(104);
  if ((ctl.active_page == ben::String("repo"))) {
    snap_repo = ctl.selected_id;
  } else {
    if ((ctl.active_page == ben::String("plan"))) {
      auto po = core_config__find_plan(ctl.cfg, ctl.selected_id);
      if (po.is_some()) {
        snap_repo = po.unwrap().repo_id;
      }
    } else {
      if ((!ctl.cfg.repos.empty())) {
        snap_repo = ben::get_idx<0>(ctl.cfg.repos).id;
      }
    }
  }
  BEN_TRACE_LINE(112);
  if ((!snap_repo.empty())) {
    ctl.selected_snaps = core_db__list_cached_snapshots(db, snap_repo, ben::String(""));
  } else {
    ctl.selected_snaps = {};
  }
  BEN_TRACE_LINE(116);
  sqlite__close(db);
  BEN_TRACE_LINE(117);
  ctl.timers = core_systemd__list_timer_statuses(ctl.cfg);
  BEN_TRACE_LINE(118);
  ctl.rclone = core_rclone__list_remotes(ctl.cfg.settings.rclone_binary);
  BEN_TRACE_LINE(119);
  ctl.btrfs_info = core_btrfs__overview();
  BEN_TRACE_LINE(120);
  ctl.live_ops = core_live__list_live();
  BEN_TRACE_LINE(121);
  ctl.restic_ver = core_restic__restic_version(ctl.cfg);
  BEN_TRACE_LINE(122);
  ctl.restic_available = (!ctl.restic_ver.empty());
}

CairnController controller__cairn_controller_new() {
  BEN_TRACE_FN("controller__cairn_controller_new", "src/controller.ben", 124);
  BEN_TRACE_LINE(125);
  auto cfg = core_config__load_config();
  BEN_TRACE_LINE(126);
  auto stats = core_db__cairn_load_stats();
  BEN_TRACE_LINE(127);
  auto db = core_db__open_db();
  BEN_TRACE_LINE(128);
  auto ops = core_db__list_operations(db, ben::String(""), ben::String(""), static_cast<int64_t>(100LL));
  BEN_TRACE_LINE(129);
  ben::Array<CachedSnapshot> snaps;
  BEN_TRACE_LINE(130);
  if ((!cfg.repos.empty())) {
    snaps = core_db__list_cached_snapshots(db, ben::get_idx<0>(cfg.repos).id, ben::String(""));
  }
  BEN_TRACE_LINE(132);
  sqlite__close(db);
  BEN_TRACE_LINE(133);
  auto timers = core_systemd__list_timer_statuses(cfg);
  BEN_TRACE_LINE(134);
  auto rclone = core_rclone__list_remotes(cfg.settings.rclone_binary);
  BEN_TRACE_LINE(135);
  auto btrfs_info = core_btrfs__overview();
  BEN_TRACE_LINE(136);
  auto live_ops = core_live__list_live();
  BEN_TRACE_LINE(137);
  auto rver = core_restic__restic_version(cfg);
  BEN_TRACE_LINE(138);
  return CairnController{cfg, ben::move(stats), ben::move(ops), ben::move(timers), ben::move(rclone), ben::move(btrfs_info), ben::move(live_ops), ben::move(snaps), (!rver.empty()), rver, ben::String("overview"), ben::String(""), true, false, true, ben::String(""), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), ben::String(""), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), ben::String(""), ben::String(""), ben::String(""), false, ben::String(""), ben::String(""), ben::String(""), false, ben::String(""), ben::String(""), ben::String("rclone"), ben::String(""), ben::String("Backups/cairn"), ben::String(""), ben::String(""), ben::String(""), true, false, false, ben::String(""), ben::String(""), ben::String(""), ben::String(""), ben::String("**/.cache/**,**/node_modules/**"), ben::String("daily"), ben::String("02:00"), static_cast<int64_t>(14LL), static_cast<int64_t>(8LL), false, ben::String(""), ben::String(""), ben::String("/home"), ben::String("/home/.snapshots"), ben::String("hourly"), true, false, cfg.settings.appearance, cfg.settings.restic_binary, cfg.settings.rclone_binary, cfg.settings.notify_success, cfg.settings.notify_error, cfg.settings.systemd_auto_sync, OperationRecord{static_cast<int64_t>(0LL), ben::String(""), ben::String(""), {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}}, false, ben::String(""), ben::String(""), ben::String("/"), ben::String("/tmp/cairn-restore"), ben::String(""), {}, ben::String(""), ben::String("snapshots"), ben::String(""), ben::String(""), ben::String(""), ben::String("Confirm"), ben::String(""), static_cast<int64_t>(0LL)};
}

void controller__show_toast(CairnController& ctl, const ben::String& msg, bool is_err) {
  BEN_TRACE_FN("controller__show_toast", "src/controller.ben", 220);
  BEN_TRACE_LINE(221);
  ctl.toast_msg = msg;
  BEN_TRACE_LINE(222);
  ctl.toast_err = is_err;
}

