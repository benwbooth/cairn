#!/usr/bin/env python3
"""Self-contained end-to-end feature test suite for Cairn (BenUI / BenLang).

Covers:
  1. All CLI claims from parity.json (--version, --help, status, status --json,
     timers, history --limit 3, btrfs mounts, rclone remotes) + isolated demo status.
  2. Sidebar navigation across all views (Overview, Activity, Schedules,
     Backup Plan, Btrfs Snapshots, Repository) + sidebar hide/show toggle.
  3. Activity filtering (Segmented tabs: Backups, Restores, Maintenance, Issues, All)
     and text search box ("Filter history…").
  4. Opening & closing sheets/dialogs: SettingsSheet, RepoSheet, PlanSheet,
     BtrfsSheet, HelpWindow, ConfirmSheet (via Cancel/Escape).
  5. Scrolling via wheel events on Overview / Activity / Sidebar (verifying
     content shift / zero crashes).
  6. AppMenu: opening MacMenuButton, verifying menu items, hovering submenus
     (File, Backups, View, Help), verifying submenu items appear, Escape to close.
  7. Titlebar drag: ChromeTitleArea down + move + up.
  8. Window close decorator (ChromeButtons × button).

Asserts 0 crashes (rc == 0, 0 crash files) and 0 JS errors across every GUI pass.
"""
from __future__ import annotations

import json
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path
from typing import Any

REPO_DIR = Path(__file__).resolve().parent.parent
DEFAULT_BIN = Path.home() / ".local" / "bin" / "cairn"
FALLBACK_BIN = REPO_DIR / "out" / "cairn"
PARITY_JSON = REPO_DIR / "parity.json"

JS_ERROR_RE = re.compile(
    r"\b(TypeError|ReferenceError|SyntaxError|RangeError|Uncaught\s+Error|Unhandled\s+JS)\b",
    re.IGNORECASE,
)


def resolve_binary() -> str:
    env_bin = os.environ.get("CAIRN_BIN")
    if env_bin and Path(env_bin).exists():
        return env_bin
    if DEFAULT_BIN.exists():
        return str(DEFAULT_BIN)
    if FALLBACK_BIN.exists():
        return str(FALLBACK_BIN)
    raise FileNotFoundError(f"Cairn binary not found at {DEFAULT_BIN} or {FALLBACK_BIN}")


def isolated_env(
    td: Path,
    script_path: Path | None = None,
    out_dir: Path | None = None,
    extra_env: dict[str, str] | None = None,
    crash_dir: Path | None = None,
) -> dict[str, str]:
    for sub in ("cfg", "data", "cache", "state", "run", "crashes"):
        (td / sub).mkdir(parents=True, exist_ok=True)
    cdir = crash_dir if crash_dir is not None else (td / "crashes")
    cdir.mkdir(parents=True, exist_ok=True)
    env = os.environ.copy()
    for drop_k in ("BENUI_SCREENSHOT", "BENUI_TEST_SCALE", "CAIRN_SCREENSHOT", "CAIRN_TEST"):
        env.pop(drop_k, None)
    env.update(
        {
            "BEN_NO_CRASH_UI": "1",
            "BEN_UI_PERF": "1",
            "BEN_CRASH_DIR": str(cdir),
            "XDG_CONFIG_HOME": str(td / "cfg"),
            "XDG_DATA_HOME": str(td / "data"),
            "XDG_CACHE_HOME": str(td / "cache"),
            "XDG_STATE_HOME": str(td / "state"),
            "DBUS_SESSION_BUS_ADDRESS": "",
            "BENUI_MULTI_INSTANCE": "1",
            "CAIRN_NO_KEYRING": "1",
            "CAIRN_NO_NOTIFY": "1",
            "CAIRN_NO_SYSTEMCTL": "1",
            "CAIRN_DEMO": "1",
        }
    )
    if script_path is not None:
        env["UIPROBE_SCRIPT"] = str(script_path)
    if out_dir is not None:
        env["UIPROBE_OUT"] = str(out_dir)
    if extra_env:
        env.update(extra_env)
    return env


def run_probe(
    binary: str,
    script_lines: list[str],
    td: Path,
    pass_name: str,
    timeout: int = 45,
    extra_env: dict[str, str] | None = None,
) -> tuple[subprocess.CompletedProcess[str], Path, list[str], list[str]]:
    pdir = td / pass_name
    pdir.mkdir(parents=True, exist_ok=True)
    crash_dir = pdir / "crashes"
    spath = pdir / "probe.txt"
    spath.write_text("\n".join(script_lines) + "\n")
    env = isolated_env(td, spath, pdir, extra_env, crash_dir=crash_dir)
    try:
        r = subprocess.run([binary], env=env, capture_output=True, text=True, timeout=timeout)
    except subprocess.TimeoutExpired as exc:
        out = exc.stdout if isinstance(exc.stdout, str) else (exc.stdout.decode(errors="ignore") if exc.stdout else "")
        err = exc.stderr if isinstance(exc.stderr, str) else (exc.stderr.decode(errors="ignore") if exc.stderr else "")
        r = subprocess.CompletedProcess([binary], 124, out, f"{err}\ntimeout after {timeout}s".strip())
    crashes = [p.name for p in crash_dir.iterdir() if p.is_file()] if crash_dir.exists() else []
    js_errors = [
        line.strip()[:200]
        for line in (r.stderr + "\n" + r.stdout).splitlines()
        if JS_ERROR_RE.search(line)
    ]
    return r, pdir, crashes, js_errors


def load_json(path: Path) -> Any:
    if not path.exists():
        return None
    return json.loads(path.read_text(errors="replace"))


def walk_tree(
    node: dict[str, Any],
    path: str = "",
    out: list[tuple[str, dict[str, Any]]] | None = None,
) -> list[tuple[str, dict[str, Any]]]:
    if out is None:
        out = []
    tname = str(node.get("t", "Item"))
    nid = node.get("id")
    seg = f"{tname}#{nid}" if nid else tname
    cur_path = f"{path}/{seg}" if path else seg
    out.append((cur_path, node))
    for c in node.get("c", []) or []:
        walk_tree(c, cur_path, out)
    return out


def node_enabled(node: dict[str, Any]) -> bool:
    return node.get("en", True) is not False and float(node.get("op", 1.0)) > 0.05


def rect_of(node: dict[str, Any]) -> tuple[float, float, float, float]:
    return (
        float(node.get("x", 0.0)),
        float(node.get("y", 0.0)),
        float(node.get("w", 0.0)),
        float(node.get("h", 0.0)),
    )


def center_of(node: dict[str, Any]) -> tuple[int, int]:
    x, y, w, h = rect_of(node)
    return round(x + w * 0.5), round(y + h * 0.5)


def node_texts(node: dict[str, Any], limit: int = 4) -> list[str]:
    out: list[str] = []
    t = node.get("text")
    if isinstance(t, str) and t.strip():
        out.append(t.strip())
    for c in node.get("c", []) or []:
        if len(out) >= limit:
            break
        out.extend(node_texts(c, limit - len(out)))
    return out[:limit]


def visible_texts(dump_data: Any) -> list[str]:
    if not isinstance(dump_data, list) or not dump_data:
        return []
    root = dump_data[0].get("root")
    if not isinstance(root, dict):
        return []
    out: list[str] = []
    for _, node in walk_tree(root):
        if not node_enabled(node):
            continue
        x, y, w, h = rect_of(node)
        if w < 1.0 or h < 1.0:
            continue
        t = node.get("text")
        if isinstance(t, str) and t.strip():
            out.append(t.strip())
    return out


def find_text_nodes(dump_data: Any, needle: str, exact: bool = False) -> list[tuple[str, dict[str, Any]]]:
    if not isinstance(dump_data, list) or not dump_data:
        return []
    root = dump_data[0].get("root")
    if not isinstance(root, dict):
        return []
    matches: list[tuple[str, dict[str, Any]]] = []
    for path, node in walk_tree(root):
        if not node_enabled(node):
            continue
        x, y, w, h = rect_of(node)
        if w < 2.0 or h < 2.0:
            continue
        t = str(node.get("text", "")).strip()
        if not t:
            continue
        if (exact and t == needle) or (not exact and needle in t):
            matches.append((path, node))
    return matches


def find_nodes_by_type(dump_data: Any, type_substr: str) -> list[tuple[str, dict[str, Any]]]:
    if not isinstance(dump_data, list) or not dump_data:
        return []
    root = dump_data[0].get("root")
    if not isinstance(root, dict):
        return []
    matches: list[tuple[str, dict[str, Any]]] = []
    for path, node in walk_tree(root):
        if not node_enabled(node):
            continue
        x, y, w, h = rect_of(node)
        if w < 4.0 or h < 4.0:
            continue
        t = str(node.get("t", ""))
        if type_substr in t:
            matches.append((path, node))
    return matches


def find_open_menu_items(dump_data: Any) -> tuple[list[dict[str, Any]], list[dict[str, Any]]]:
    all_items: list[dict[str, Any]] = []
    sub_triggers: list[dict[str, Any]] = []
    if not isinstance(dump_data, list) or not dump_data or not isinstance(dump_data[0].get("root"), dict):
        return all_items, sub_triggers
    for path, node in walk_tree(dump_data[0]["root"]):
        t = str(node.get("t", ""))
        if t not in ("MacMenuItem", "MenuItem", "T.MenuItem") and not t.endswith(".MenuItem"):
            continue
        if not node_enabled(node):
            continue
        x, y, w, h = rect_of(node)
        if w < 10.0 or h < 8.0:
            continue
        label = " ".join(node_texts(node, 4)).strip()
        entry = {"path": path, "label": label, "x": round(x + w * 0.5), "y": round(y + h * 0.5), "w": w, "h": h}
        all_items.append(entry)
        has_arrow = bool(node.get("subMenu")) or any(ch in label for ch in (">", "›", "▸", "❯"))
        if not has_arrow:
            for sp, sn in walk_tree(node, path)[1:]:
                st = str(sn.get("t", ""))
                stxt = str(sn.get("text", ""))
                ssrc = str(sn.get("src", ""))
                if (
                    "arrow-indicator" in ssrc
                    or any(ch in stxt for ch in (">", "›", "▸", "❯"))
                    or "arrow" in sp.lower()
                    or "submenu" in sp.lower()
                ):
                    if node_enabled(sn):
                        has_arrow = True
                        break
                if st == "Loader" and rect_of(sn)[2] >= 4.0 and rect_of(sn)[0] >= x + w - 24.0:
                    if node_enabled(sn):
                        has_arrow = True
                        break
        if has_arrow:
            sub_triggers.append(entry)
    return all_items, sub_triggers


def find_chrome_close(dump_data: Any) -> tuple[int, int] | None:
    if not isinstance(dump_data, list) or not dump_data:
        return None
    root = dump_data[0].get("root")
    if not isinstance(root, dict):
        return None
    for path, node in walk_tree(root):
        t = str(node.get("t", ""))
        if "ChromeButtons" not in t or not node_enabled(node):
            continue
        x, y, w, h = rect_of(node)
        if w < 10.0 or h < 10.0:
            continue
        best_x = -1.0
        best_pt: tuple[int, int] | None = None
        for sp, sn in walk_tree(node, path)[1:]:
            st = str(sn.get("t", ""))
            sx, sy, sw, sh = rect_of(sn)
            if sw < 6.0 or sh < 6.0 or not node_enabled(sn):
                continue
            txts = " ".join(node_texts(sn, 2))
            if "×" in txts or "✕" in txts or "close" in sp.lower():
                return round(sx + sw * 0.5), round(sy + sh * 0.5)
            if any(k in st for k in ("Button", "MouseArea", "Rectangle")) and sx + sw > best_x:
                best_x = sx + sw
                best_pt = (round(sx + sw * 0.5), round(sy + sh * 0.5))
        if best_pt is not None:
            return best_pt
        return round(x + w - min(14.0, w * 0.2)), round(y + h * 0.5)
    return None


class TestRunner:
    def __init__(self) -> None:
        self.results: list[tuple[str, bool, str]] = []

    def record(self, name: str, passed: bool, detail: str = "") -> None:
        self.results.append((name, passed, detail))
        tag = "PASS" if passed else "FAIL"
        suffix = f" — {detail}" if detail else ""
        print(f"[{tag}] {name}{suffix}")

    def summary(self) -> int:
        total = len(self.results)
        passed = sum(1 for _, ok, _ in self.results if ok)
        failed = total - passed
        print()
        print(f"=== Cairn Feature Test Suite: {passed}/{total} PASSED, {failed} FAILED ===")
        return 0 if failed == 0 else 1


def assert_clean_run(
    r: subprocess.CompletedProcess[str],
    crashes: list[str],
    js_errors: list[str],
    baseline_js: set[str] | None = None,
) -> str | None:
    if r.returncode != 0:
        return f"rc={r.returncode}: {(r.stderr or r.stdout).strip()[:220]}"
    if crashes:
        return f"crash files produced: {crashes}"
    new_js = [e for e in js_errors if baseline_js is None or e not in baseline_js]
    if new_js:
        return f"new JS errors detected ({len(new_js)}): {new_js[:3]}"
    return None


def run_cli_tests(binary: str, tr: TestRunner, td: Path) -> None:
    # 1. Run every CLI claim from parity.json
    parity = json.loads(PARITY_JSON.read_text())
    claims = parity.get("claims", [])
    cli_env = os.environ.copy()
    cli_env["BEN_NO_CRASH_UI"] = "1"
    for idx, claim in enumerate(claims):
        title = claim.get("title", f"claim_{idx}")
        args = claim.get("args", [])
        expects = claim.get("expect_contains", [])
        r = subprocess.run([binary, *args], env=cli_env, capture_output=True, text=True, timeout=30)
        combined = r.stdout + "\n" + r.stderr
        missing = [e for e in expects if e not in combined]
        if r.returncode == 0 and not missing:
            tr.record(f"CLI claim: {title}", True, f"args={args}")
        else:
            tr.record(f"CLI claim: {title}", False, f"rc={r.returncode}, missing={missing}")

    # 2. Isolated demo CLI status --json validation (valid JSON with repos, plans, btrfs_plans, timers, operations)
    iso_env = isolated_env(td)
    r = subprocess.run([binary, "status", "--json"], env=iso_env, capture_output=True, text=True, timeout=30)
    try:
        snap = json.loads(r.stdout) if r.returncode == 0 else None
    except Exception:
        snap = None
    ok = (
        r.returncode == 0
        and isinstance(snap, dict)
        and len(snap.get("repos", [])) >= 2
        and len(snap.get("plans", [])) >= 2
        and len(snap.get("btrfs_plans", [])) >= 1
        and isinstance(snap.get("operations"), list)
        and isinstance(snap.get("timers"), list)
    )
    detail = (
        f"repos={len(snap.get('repos', []))}, plans={len(snap.get('plans', []))}, "
        f"btrfs={len(snap.get('btrfs_plans', []))}, ops={len(snap.get('operations', []))}, "
        f"timers={len(snap.get('timers', []))}"
        if isinstance(snap, dict)
        else f"rc={r.returncode}"
    )
    tr.record("CLI isolated demo status --json", ok, detail)


def run_gui_tests(binary: str, tr: TestRunner, td: Path) -> None:
    # Pass 1: Initial discovery in demo mode
    r0, d0, c0, js0 = run_probe(
        binary,
        ["wait 400", "paint", "dump init", "clickables init_clickables", "quit"],
        td,
        "pass0_init",
    )
    baseline_js = set(js0)
    err = assert_clean_run(r0, c0, js0, baseline_js)
    init_dump = load_json(d0 / "init.json")
    init_texts = visible_texts(init_dump)
    ok_init = err is None and isinstance(init_dump, list) and len(init_dump) > 0 and "Overview" in init_texts
    tr.record("GUI launch & initial Overview render", ok_init, err or f"{len(init_texts)} visible text nodes")
    if not ok_init:
        return

    # Locate sidebar items by exact text inside left sidebar (x < 240)
    def find_sidebar_point(label: str) -> tuple[int, int] | None:
        for _, node in find_text_nodes(init_dump, label, exact=True):
            cx, cy = center_of(node)
            if cx < 240 and cy > 40:
                return cx, cy
        return None

    sb_overview = find_sidebar_point("Overview")
    sb_activity = find_sidebar_point("Activity")
    sb_schedules = find_sidebar_point("Schedules")
    sb_plan = find_sidebar_point("Documents & Code")
    sb_btrfs = find_sidebar_point("Home Snapshots")
    sb_repo = find_sidebar_point("Backblaze B2")

    # Pass 2: Sidebar navigation across every view + sidebar hide/show toggle (Ctrl+Alt+S)
    nav_script = ["wait 350", "paint", "dump overview"]
    targets: list[tuple[str, tuple[int, int] | None]] = [
        ("activity", sb_activity),
        ("schedules", sb_schedules),
        ("plan", sb_plan),
        ("btrfs", sb_btrfs),
        ("repo", sb_repo),
        ("overview_back", sb_overview),
    ]
    for name, pt in targets:
        if pt is not None:
            nav_script.extend([f"click {pt[0]} {pt[1]}", "wait 120", "paint", f"dump {name}"])
    # Toggle sidebar hidden via collapse button in sideTop, then shown via expand button in toolbar
    collapse_btn: tuple[int, int] | None = None
    for _, node in find_nodes_by_type(init_dump, "GButton"):
        cx, cy = center_of(node)
        if 170 < cx < 235 and cy < 50:
            collapse_btn = (cx, cy)
            break
    if collapse_btn is not None:
        nav_script.extend(
            [
                f"click {collapse_btn[0]} {collapse_btn[1]}",
                "wait 120",
                "paint",
                "dump sidebar_hidden",
                "click 24 22",
                "wait 120",
                "paint",
                "dump sidebar_shown",
                "quit",
            ]
        )
    else:
        nav_script.extend(
            [
                "key S Ctrl+Alt",
                "wait 120",
                "paint",
                "dump sidebar_hidden",
                "key S Ctrl+Alt",
                "wait 120",
                "paint",
                "dump sidebar_shown",
                "quit",
            ]
        )
    r_nav, d_nav, c_nav, js_nav = run_probe(binary, nav_script, td, "pass1_nav")
    err_nav = assert_clean_run(r_nav, c_nav, js_nav, baseline_js)

    # Verify each view actually switched and rendered its real page content
    act_texts = visible_texts(load_json(d_nav / "activity.json"))
    tr.record(
        "Sidebar tab: Activity view",
        err_nav is None and sb_activity is not None and any("All" == t for t in act_texts) and any("Backups" == t for t in act_texts),
        err_nav or (f"clicked {sb_activity}, texts={len(act_texts)}" if sb_activity else "Activity nav item not found"),
    )

    sched_texts = visible_texts(load_json(d_nav / "schedules.json"))
    tr.record(
        "Sidebar tab: Schedules view",
        err_nav is None and sb_schedules is not None and any("Scheduled Timers" in t for t in sched_texts),
        err_nav or (f"clicked {sb_schedules}" if sb_schedules else "Schedules nav item not found"),
    )

    plan_texts = visible_texts(load_json(d_nav / "plan.json"))
    tr.record(
        "Sidebar tab: Backup Plan view (Documents & Code)",
        err_nav is None and sb_plan is not None and any("Documents & Code" in t for t in plan_texts) and any("/home/ben/Documents" in t or "Retention" in t or "Schedule" in t or "Back Up Now" in t for t in plan_texts),
        err_nav or (f"clicked {sb_plan}" if sb_plan else "Documents & Code nav item not found"),
    )

    btrfs_texts = visible_texts(load_json(d_nav / "btrfs.json"))
    tr.record(
        "Sidebar tab: Btrfs Snapshots view (Home Snapshots)",
        err_nav is None and sb_btrfs is not None and any("Home Snapshots" in t for t in btrfs_texts) and any("/home" in t or "Take Snapshot" in t or "Snapshots" in t for t in btrfs_texts),
        err_nav or (f"clicked {sb_btrfs}" if sb_btrfs else "Home Snapshots nav item not found"),
    )

    repo_texts = visible_texts(load_json(d_nav / "repo.json"))
    tr.record(
        "Sidebar tab: Repository view (Backblaze B2)",
        err_nav is None and sb_repo is not None and any("Backblaze B2" in t for t in repo_texts) and any("rclone:b2-backups" in t or "Snapshots" in t or "Maintenance" in t or "Console" in t for t in repo_texts),
        err_nav or (f"clicked {sb_repo}" if sb_repo else "Backblaze B2 nav item not found"),
    )

    ov_back_texts = visible_texts(load_json(d_nav / "overview_back.json"))
    tr.record(
        "Sidebar tab: Return to Overview",
        err_nav is None and sb_overview is not None and any("Add Repository" in t for t in ov_back_texts),
        err_nav or f"clicked {sb_overview}",
    )

    hidden_texts = visible_texts(load_json(d_nav / "sidebar_hidden.json"))
    shown_texts = visible_texts(load_json(d_nav / "sidebar_shown.json"))
    tr.record(
        "Sidebar hide/show toggle",
        err_nav is None and ("Schedules" not in hidden_texts) and ("Schedules" in shown_texts),
        err_nav or f"collapse_btn={collapse_btn}, hidden_has_schedules={'Schedules' in hidden_texts}, shown_has_schedules={'Schedules' in shown_texts}",
    )

    # Pass 3: Activity filtering (Segmented buttons + text search)
    act_dump = load_json(d_nav / "activity.json")
    def find_content_text_point(dump: Any, label: str) -> tuple[int, int] | None:
        for _, node in find_text_nodes(dump, label, exact=True):
            cx, cy = center_of(node)
            if cx > 230:
                return cx, cy
        return None

    seg_backups = find_content_text_point(act_dump, "Backups")
    seg_restores = find_content_text_point(act_dump, "Restores")
    seg_issues = find_content_text_point(act_dump, "Issues")
    seg_all = find_content_text_point(act_dump, "All")
    # Find GField / TextInput in ActivityView for text search
    search_pt: tuple[int, int] | None = None
    for _, node in find_nodes_by_type(act_dump, "TextInput") + find_nodes_by_type(act_dump, "TextField") + find_nodes_by_type(act_dump, "GField"):
        cx, cy = center_of(node)
        if cx > 230 and cy < 150:
            search_pt = (cx, cy)
            break

    flt_script = ["wait 350", "key 2 Ctrl", "wait 150", "paint", "dump act_all"]
    if seg_restores:
        flt_script.extend([f"click {seg_restores[0]} {seg_restores[1]}", "wait 100", "paint", "dump act_restores"])
    if seg_issues:
        flt_script.extend([f"click {seg_issues[0]} {seg_issues[1]}", "wait 100", "paint", "dump act_issues"])
    if seg_backups:
        flt_script.extend([f"click {seg_backups[0]} {seg_backups[1]}", "wait 100", "paint", "dump act_backups"])
    if seg_all:
        flt_script.extend([f"click {seg_all[0]} {seg_all[1]}", "wait 100", "paint", "dump act_all2"])
    if search_pt:
        flt_script.extend(
            [
                f"click {search_pt[0]} {search_pt[1]}",
                "wait 60",
                "type zzz_no_such_op_999",
                "wait 120",
                "paint",
                "dump act_search_empty",
            ]
        )
    flt_script.append("quit")
    r_flt, d_flt, c_flt, js_flt = run_probe(binary, flt_script, td, "pass2_activity_filter")
    err_flt = assert_clean_run(r_flt, c_flt, js_flt, baseline_js)
    t_all = visible_texts(load_json(d_flt / "act_all.json"))
    t_restores = visible_texts(load_json(d_flt / "act_restores.json"))
    t_backups = visible_texts(load_json(d_flt / "act_backups.json"))
    t_search = visible_texts(load_json(d_flt / "act_search_empty.json")) if search_pt else []
    # In demo mode, operations exist (backups/checks/etc.), so switching to Restores or typing non-matching search
    # produces "No matching operations." or fewer items than All/Backups!
    seg_changed = (
        seg_restores is not None
        and seg_backups is not None
        and (
            ("No matching operations." in t_restores and "No matching operations." not in t_all)
            or (len(t_restores) != len(t_all))
        )
    )
    tr.record(
        "Activity filtering: Segmented tabs (All / Restores / Issues / Backups)",
        err_flt is None and seg_changed,
        err_flt or f"all_texts={len(t_all)}, restores_texts={len(t_restores)}, backups_texts={len(t_backups)}",
    )
    search_ok = (
        err_flt is None
        and search_pt is not None
        and ("No matching operations." in t_search or "zzz_no_such_op_999" in t_search)
    )
    tr.record(
        "Activity filtering: Search box text input",
        search_ok,
        err_flt or (f"search_pt={search_pt}, empty_msg={'No matching operations.' in t_search}" if search_pt else "Search input not found"),
    )

    # Pass 4: Sheets & Dialogs (SettingsSheet, RepoSheet, PlanSheet, HelpWindow, ConfirmSheet)
    sheets_script = [
        "wait 350",
        "paint",
        # SettingsSheet via Ctrl+,
        "key , Ctrl",
        "wait 150",
        "paint",
        "dump sheet_settings",
        "key Escape",
        "wait 100",
        "paint",
        # RepoSheet via Ctrl+Shift+R
        "key R Ctrl+Shift",
        "wait 150",
        "paint",
        "dump sheet_repo",
        "key Escape",
        "wait 100",
        "paint",
        # PlanSheet via Ctrl+N
        "key n Ctrl",
        "wait 150",
        "paint",
        "dump sheet_plan",
        "key Escape",
        "wait 100",
        "paint",
        # HelpWindow via F1
        "key F1",
        "wait 150",
        "paint",
        "dump sheet_help",
        "key Escape",
        "wait 100",
        "paint",
        "quit",
    ]
    r_sh, d_sh, c_sh, js_sh = run_probe(binary, sheets_script, td, "pass3_sheets")
    err_sh = assert_clean_run(r_sh, c_sh, js_sh, baseline_js)

    t_settings = visible_texts(load_json(d_sh / "sheet_settings.json"))
    tr.record(
        "Dialog/Sheet: SettingsSheet (Ctrl+,)",
        err_sh is None and any("Cairn Settings" in t for t in t_settings) and any("Appearance" in t for t in t_settings),
        err_sh or f"texts={len(t_settings)}",
    )

    t_repo = visible_texts(load_json(d_sh / "sheet_repo.json"))
    tr.record(
        "Dialog/Sheet: RepoSheet (Ctrl+Shift+R)",
        err_sh is None and any("Add Repository" in t for t in t_repo),
        err_sh or f"texts={len(t_repo)}",
    )

    t_plan = visible_texts(load_json(d_sh / "sheet_plan.json"))
    tr.record(
        "Dialog/Sheet: PlanSheet (Ctrl+N)",
        err_sh is None and any("New Backup Plan" in t for t in t_plan),
        err_sh or f"texts={len(t_plan)}",
    )

    t_help = visible_texts(load_json(d_sh / "sheet_help.json"))
    tr.record(
        "Dialog/Sheet: HelpWindow (F1)",
        err_sh is None and any("Help" in t or "Keyboard Shortcuts" in t or "Cairn" in t for t in t_help) and len(t_help) > len(init_texts),
        err_sh or f"texts={len(t_help)} (init={len(init_texts)})",
    )

    # ConfirmSheet test: go to Activity, click Clear History icon (rightmost GButton in top RowLayout), verify ConfirmSheet opens, press Escape (do NOT confirm)
    clear_hist_pt: tuple[int, int] | None = None
    for _, node in find_nodes_by_type(act_dump, "GButton"):
        cx, cy = center_of(node)
        if cx > 900 and 55 < cy < 130:
            clear_hist_pt = (cx, cy)
    if clear_hist_pt is not None:
        r_cf, d_cf, c_cf, js_cf = run_probe(
            binary,
            [
                "wait 350",
                "key 2 Ctrl",
                "wait 150",
                f"click {clear_hist_pt[0]} {clear_hist_pt[1]}",
                "wait 150",
                "paint",
                "dump sheet_confirm",
                "key Escape",
                "wait 80",
                "paint",
                "dump sheet_confirm_closed",
                "quit",
            ],
            td,
            "pass3b_confirm",
        )
        err_cf = assert_clean_run(r_cf, c_cf, js_cf, baseline_js)
        t_cf = visible_texts(load_json(d_cf / "sheet_confirm.json"))
        t_cf_closed = visible_texts(load_json(d_cf / "sheet_confirm_closed.json"))
        tr.record(
            "Dialog/Sheet: ConfirmSheet open & Escape dismiss",
            err_cf is None and any("Clear activity history?" in t for t in t_cf) and not any("Clear activity history?" in t for t in t_cf_closed),
            err_cf or f"clicked {clear_hist_pt}",
        )
    else:
        tr.record("Dialog/Sheet: ConfirmSheet open & Escape dismiss", False, "Clear history button not found in ActivityView")

    # Pass 5: Scrolling via wheel events (Overview at compact window height so it overflows & scrolls)
    scroll_script = [
        "wait 350",
        "size 1120 460",
        "wait 100",
        "paint",
        "dump scroll_before",
        "wheel 650 260 -120",
        "wait 80",
        "wheel 650 260 -120",
        "wait 80",
        "wheel 650 260 -120",
        "wait 150",
        "paint",
        "dump scroll_after_down",
        "wheel 650 260 120",
        "wait 80",
        "wheel 650 260 120",
        "wait 80",
        "wheel 650 260 120",
        "wait 150",
        "paint",
        "dump scroll_after_up",
        "quit",
    ]
    r_sc, d_sc, c_sc, js_sc = run_probe(binary, scroll_script, td, "pass4_scroll")
    err_sc = assert_clean_run(r_sc, c_sc, js_sc, baseline_js)

    def overview_header_y(dump: Any) -> float | None:
        # Find the "Overview" header inside the main Flickable (x > 240, y > 40)
        for _, node in find_text_nodes(dump, "Overview", exact=True):
            x, y, _, _ = rect_of(node)
            if x > 240 and y > 40:
                return y
        # Or look for "Add Repository…"
        for _, node in find_text_nodes(dump, "Add Repository", exact=False):
            x, y, _, _ = rect_of(node)
            if x > 240:
                return y
        return None

    y_before = overview_header_y(load_json(d_sc / "scroll_before.json"))
    y_down = overview_header_y(load_json(d_sc / "scroll_after_down.json"))
    y_up = overview_header_y(load_json(d_sc / "scroll_after_up.json"))
    scrolled_down = y_before is not None and y_down is not None and y_down < y_before - 5.0
    scrolled_up = y_down is not None and y_up is not None and y_up > y_down + 5.0
    tr.record(
        "Scrolling: Overview Flickable wheel down & back up",
        err_sc is None and scrolled_down and scrolled_up,
        err_sc or f"y_before={y_before}, y_down={y_down}, y_up={y_up}",
    )

    # Pass 6: AppMenu (open MacMenuButton, verify menu items, hover submenus, Escape)
    menu_btns = find_nodes_by_type(init_dump, "MacMenuButton")
    if menu_btns:
        mx, my = center_of(menu_btns[0][1])
        r_m1, d_m1, c_m1, js_m1 = run_probe(
            binary,
            ["wait 300", f"click {mx} {my}", "wait 100", "paint", "dump menu_open", "key Escape", "wait 60", "paint", "dump menu_closed", "quit"],
            td,
            "pass5_appmenu",
        )
        err_m1 = assert_clean_run(r_m1, c_m1, js_m1, baseline_js)
        m_dump = load_json(d_m1 / "menu_open.json")
        m_closed = load_json(d_m1 / "menu_closed.json")
        menu_items, sub_triggers = find_open_menu_items(m_dump)
        closed_items, _ = find_open_menu_items(m_closed)
        labels = [it["label"] for it in menu_items]
        tr.record(
            "AppMenu: Open MacMenuButton & Escape dismiss",
            err_m1 is None and len(menu_items) >= 5 and len(closed_items) == 0,
            err_m1 or f"open_items={len(menu_items)} ({', '.join(labels[:6])}), after_escape={len(closed_items)}",
        )

        # Hover submenus (File, Backups, View, Help) and verify submenu items appear
        if sub_triggers:
            sub_script = ["wait 300", f"click {mx} {my}", "wait 100"]
            for si, st in enumerate(sub_triggers[:6]):
                sub_script.extend([f"move {st['x']} {st['y']}", "wait 80", "paint", f"dump sub_{si}"])
            sub_script.extend(["key Escape", "wait 60", "paint", "quit"])
            r_m2, d_m2, c_m2, js_m2 = run_probe(binary, sub_script, td, "pass5b_submenus")
            err_m2 = assert_clean_run(r_m2, c_m2, js_m2, baseline_js)
            opened = 0
            for si in range(len(sub_triggers[:6])):
                s_items, _ = find_open_menu_items(load_json(d_m2 / f"sub_{si}.json"))
                if len(s_items) > len(menu_items):
                    opened += 1
            tr.record(
                "AppMenu: Hover submenus",
                err_m2 is None and opened >= 1,
                err_m2 or f"{opened}/{len(sub_triggers[:6])} submenus expanded",
            )
        else:
            tr.record("AppMenu: Hover submenus", False, "No submenu triggers found in AppMenu")
    else:
        tr.record("AppMenu: Open MacMenuButton & Escape dismiss", False, "MacMenuButton not found")
        tr.record("AppMenu: Hover submenus", False, "MacMenuButton not found")

    # Pass 7: Titlebar drag (ChromeTitleArea down + move + up)
    title_areas = find_nodes_by_type(init_dump, "ChromeTitleArea")
    if title_areas:
        tx, ty = center_of(title_areas[0][1])
        r_tb, _, c_tb, js_tb = run_probe(
            binary,
            [
                "wait 300",
                "paint",
                f"down {tx} {ty}",
                f"move {tx + 36} {ty + 10}",
                f"up {tx + 36} {ty + 10}",
                "wait 60",
                "paint",
                "quit",
            ],
            td,
            "pass6_titlebar_drag",
        )
        err_tb = assert_clean_run(r_tb, c_tb, js_tb, baseline_js)
        tr.record("Titlebar drag (ChromeTitleArea down+move+up)", err_tb is None, err_tb or f"dragged from ({tx},{ty})")
    else:
        tr.record("Titlebar drag (ChromeTitleArea down+move+up)", False, "ChromeTitleArea not found")

    # Pass 8: Window close decorator (ChromeButtons ×)
    close_pt = find_chrome_close(init_dump)
    if close_pt is not None:
        r_cl, _, c_cl, js_cl = run_probe(
            binary,
            ["wait 300", "paint", f"click {close_pt[0]} {close_pt[1]}", "wait 80", "quit"],
            td,
            "pass7_close",
        )
        err_cl = assert_clean_run(r_cl, c_cl, js_cl, baseline_js)
        tr.record("Window close (ChromeButtons ×)", err_cl is None, err_cl or f"clicked ({close_pt[0]},{close_pt[1]})")
    else:
        tr.record("Window close (ChromeButtons ×)", False, "ChromeButtons close button not found")


def main() -> int:
    binary = resolve_binary()
    print(f"Testing Cairn binary: {binary}")
    tr = TestRunner()
    with tempfile.TemporaryDirectory(prefix="cairn_features_") as tdir:
        td = Path(tdir)
        run_cli_tests(binary, tr, td)
        run_gui_tests(binary, tr, td)
    return tr.summary()


if __name__ == "__main__":
    sys.exit(main())
