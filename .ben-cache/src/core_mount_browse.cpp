#include "ben_common.hpp"

bool core_mount_browse__fuse_available() {
  BEN_TRACE_FN("core_mount_browse__fuse_available", "src/core_mount_browse.ben", 12);
  BEN_TRACE_LINE(13);
  if ((!ben::or_else(ben::env_get(ben::String("CAIRN_NO_FUSE")), ben::String("")).empty())) {
    return false;
  }
  BEN_TRACE_LINE(15);
  if ((!fs__path_exists(ben::String("/dev/fuse")))) {
    return false;
  }
  BEN_TRACE_LINE(17);
  return ((!process__which(ben::String("fusermount3")).empty()) || (!process__which(ben::String("fusermount")).empty()));
}

ben::String core_mount_browse__repo_mount_point(const ben::String& repo_id) {
  BEN_TRACE_FN("core_mount_browse__repo_mount_point", "src/core_mount_browse.ben", 19);
  BEN_TRACE_LINE(20);
  return (ben::to_str(core_paths__mounts_dir()) + ben::String("/") + ben::to_str(repo_id));
}

void core_mount_browse__unmount_repo(const ben::String& repo_id) {
  BEN_TRACE_FN("core_mount_browse__unmount_repo", "src/core_mount_browse.ben", 22);
  BEN_TRACE_LINE(23);
  auto mp = core_mount_browse__repo_mount_point(repo_id);
  BEN_TRACE_LINE(24);
  if (fs__path_exists(mp)) {
    (void)(process__run_cmd(ben::String("fusermount3"), ben::make_arr_or_tup(ben::String("-u"), ben::String("-z"), mp)));
    (void)(process__run_cmd(ben::String("fusermount"), ben::make_arr_or_tup(ben::String("-u"), ben::String("-z"), ben::move(mp))));
  }
}

void core_mount_browse__unmount_all() {
  BEN_TRACE_FN("core_mount_browse__unmount_all", "src/core_mount_browse.ben", 28);
  BEN_TRACE_LINE(29);
  auto dir = core_paths__mounts_dir();
  BEN_TRACE_LINE(30);
  if ((!fs__path_exists(dir))) {
    return;
  }
  BEN_TRACE_LINE(32);
  { auto __ben_iter = fs__list_dir(dir);
  for (const auto& nm : __ben_iter) {
    core_mount_browse__unmount_repo(nm);
  } }
}

ben::Result<ben::Array<SnapshotNode>, ProcessError> core_mount_browse__browse_snapshot_dir(const CairnConfig& cfg, const Repo& repo, const ben::String& snap_id, const ben::String& dir_path) {
  BEN_TRACE_FN("core_mount_browse__browse_snapshot_dir", "src/core_mount_browse.ben", 35);
  BEN_TRACE_LINE(36);
  return core_restic__ls_snapshot(cfg, repo, snap_id, dir_path);
}

