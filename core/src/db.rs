//! Shared SQLite state database (`~/.local/state/cairn/cairn.db`) in WAL mode
//! so the Qt GUI, CLI commands, and systemd-triggered runs can read and write
//! operation logs, snapshot caches, and repository stats concurrently.

use crate::live;
use crate::paths;
use anyhow::{Context, Result};
use chrono::Utc;
use rusqlite::{params, Connection, OptionalExtension};
use serde::{Deserialize, Serialize};
use std::fs;
use std::path::Path;

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct OperationRecord {
    pub id: i64,
    pub kind: String,
    pub repo_id: String,
    pub plan_id: Option<String>,
    pub snapshot_id: Option<String>,
    pub trigger: String,
    pub status: String,
    pub started_at: i64,
    pub finished_at: Option<i64>,
    pub pid: u32,
    pub files_new: u64,
    pub files_changed: u64,
    pub files_unmodified: u64,
    pub total_files: u64,
    pub bytes_added: u64,
    pub total_bytes: u64,
    pub percent_done: f64,
    pub summary_json: String,
    pub log_text: String,
    pub error_message: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct CachedSnapshot {
    pub repo_id: String,
    pub snapshot_id: String,
    pub short_id: String,
    pub time: String,
    pub hostname: String,
    pub username: String,
    pub paths: Vec<String>,
    pub tags: Vec<String>,
    pub plan_id: Option<String>,
    pub total_files: u64,
    pub total_bytes: u64,
    pub bytes_added: u64,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct CachedRepoStats {
    pub repo_id: String,
    pub total_size: u64,
    pub total_file_count: u64,
    pub snapshots_count: u64,
    pub raw_size: u64,
    pub updated_at: i64,
}

pub struct Db {
    conn: Connection,
}

impl Db {
    pub fn open() -> Result<Self> {
        Self::open_at(&paths::db_file())
    }

    pub fn open_at(path: &Path) -> Result<Self> {
        if let Some(parent) = path.parent() {
            fs::create_dir_all(parent)?;
        }
        let conn = Connection::open(path)
            .with_context(|| format!("opening SQLite database {}", path.display()))?;
        conn.pragma_update(None, "journal_mode", "WAL")?;
        conn.pragma_update(None, "busy_timeout", 5000i64)?;
        conn.pragma_update(None, "synchronous", "NORMAL")?;
        let db = Db { conn };
        db.migrate()?;
        Ok(db)
    }

    fn migrate(&self) -> Result<()> {
        self.conn.execute_batch(
            "
            CREATE TABLE IF NOT EXISTS operations (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                kind TEXT NOT NULL,
                repo_id TEXT NOT NULL,
                plan_id TEXT,
                snapshot_id TEXT,
                trigger_src TEXT NOT NULL DEFAULT 'manual',
                status TEXT NOT NULL DEFAULT 'running',
                started_at INTEGER NOT NULL,
                finished_at INTEGER,
                pid INTEGER NOT NULL DEFAULT 0,
                files_new INTEGER NOT NULL DEFAULT 0,
                files_changed INTEGER NOT NULL DEFAULT 0,
                files_unmodified INTEGER NOT NULL DEFAULT 0,
                total_files INTEGER NOT NULL DEFAULT 0,
                bytes_added INTEGER NOT NULL DEFAULT 0,
                total_bytes INTEGER NOT NULL DEFAULT 0,
                percent_done REAL NOT NULL DEFAULT 0.0,
                summary_json TEXT NOT NULL DEFAULT '',
                log_text TEXT NOT NULL DEFAULT '',
                error_message TEXT NOT NULL DEFAULT ''
            );
            CREATE INDEX IF NOT EXISTS idx_ops_started ON operations(started_at DESC);
            CREATE INDEX IF NOT EXISTS idx_ops_repo ON operations(repo_id, started_at DESC);
            CREATE INDEX IF NOT EXISTS idx_ops_plan ON operations(plan_id, started_at DESC);

            CREATE TABLE IF NOT EXISTS snapshots_cache (
                repo_id TEXT NOT NULL,
                snapshot_id TEXT NOT NULL,
                short_id TEXT NOT NULL,
                time TEXT NOT NULL,
                hostname TEXT NOT NULL DEFAULT '',
                username TEXT NOT NULL DEFAULT '',
                paths_json TEXT NOT NULL DEFAULT '[]',
                tags_json TEXT NOT NULL DEFAULT '[]',
                plan_id TEXT,
                total_files INTEGER NOT NULL DEFAULT 0,
                total_bytes INTEGER NOT NULL DEFAULT 0,
                bytes_added INTEGER NOT NULL DEFAULT 0,
                PRIMARY KEY (repo_id, snapshot_id)
            );
            CREATE INDEX IF NOT EXISTS idx_snaps_repo_time ON snapshots_cache(repo_id, time DESC);

            CREATE TABLE IF NOT EXISTS repo_stats_cache (
                repo_id TEXT PRIMARY KEY,
                total_size INTEGER NOT NULL DEFAULT 0,
                total_file_count INTEGER NOT NULL DEFAULT 0,
                snapshots_count INTEGER NOT NULL DEFAULT 0,
                raw_size INTEGER NOT NULL DEFAULT 0,
                updated_at INTEGER NOT NULL DEFAULT 0
            );
            ",
        )?;
        Ok(())
    }

    /// Reap any 'running' operation whose PID is no longer alive (e.g. crash/reboot).
    pub fn reap_stale_running(&self) -> Result<()> {
        let mut stmt = self
            .conn
            .prepare("SELECT id, pid FROM operations WHERE status = 'running'")?;
        let rows: Vec<(i64, u32)> = stmt
            .query_map([], |r| Ok((r.get(0)?, r.get::<_, i64>(1)? as u32)))?
            .flatten()
            .collect();
        let now = Utc::now().timestamp_millis();
        for (id, pid) in rows {
            if !live::pid_alive(pid) {
                self.conn.execute(
                    "UPDATE operations SET status = 'error', finished_at = ?1, error_message = CASE WHEN error_message = '' THEN 'Interrupted before completion' ELSE error_message END WHERE id = ?2",
                    params![now, id],
                )?;
                live::remove_live(id);
            }
        }
        Ok(())
    }

    pub fn start_operation(
        &self,
        kind: &str,
        repo_id: &str,
        plan_id: Option<&str>,
        snapshot_id: Option<&str>,
        trigger: &str,
    ) -> Result<i64> {
        let now = Utc::now().timestamp_millis();
        let pid = std::process::id() as i64;
        self.conn.execute(
            "INSERT INTO operations (kind, repo_id, plan_id, snapshot_id, trigger_src, status, started_at, pid) VALUES (?1, ?2, ?3, ?4, ?5, 'running', ?6, ?7)",
            params![kind, repo_id, plan_id, snapshot_id, trigger, now, pid],
        )?;
        Ok(self.conn.last_insert_rowid())
    }

    pub fn update_operation_pid(&self, op_id: i64, pid: u32) -> Result<()> {
        self.conn.execute(
            "UPDATE operations SET pid = ?1 WHERE id = ?2",
            params![pid as i64, op_id],
        )?;
        Ok(())
    }

    pub fn finish_operation(&self, rec: &OperationFinish) -> Result<()> {
        let now = Utc::now().timestamp_millis();
        self.conn.execute(
            "UPDATE operations SET
                status = ?1,
                finished_at = ?2,
                snapshot_id = COALESCE(?3, snapshot_id),
                files_new = ?4,
                files_changed = ?5,
                files_unmodified = ?6,
                total_files = ?7,
                bytes_added = ?8,
                total_bytes = ?9,
                percent_done = ?10,
                summary_json = ?11,
                log_text = ?12,
                error_message = ?13
             WHERE id = ?14",
            params![
                rec.status,
                now,
                rec.snapshot_id,
                rec.files_new as i64,
                rec.files_changed as i64,
                rec.files_unmodified as i64,
                rec.total_files as i64,
                rec.bytes_added as i64,
                rec.total_bytes as i64,
                rec.percent_done,
                rec.summary_json,
                rec.log_text,
                rec.error_message,
                rec.op_id,
            ],
        )?;
        live::remove_live(rec.op_id);
        Ok(())
    }

    pub fn list_operations(
        &self,
        repo_id: Option<&str>,
        plan_id: Option<&str>,
        limit: usize,
    ) -> Result<Vec<OperationRecord>> {
        let _ = self.reap_stale_running();
        let mut sql = String::from(
            "SELECT id, kind, repo_id, plan_id, snapshot_id, trigger_src, status,
                    started_at, finished_at, pid, files_new, files_changed, files_unmodified,
                    total_files, bytes_added, total_bytes, percent_done, summary_json,
                    log_text, error_message
             FROM operations WHERE 1=1",
        );
        let mut binds: Vec<rusqlite::types::Value> = Vec::new();
        if let Some(r) = repo_id.filter(|s| !s.is_empty()) {
            sql.push_str(" AND repo_id = ?");
            binds.push(r.to_string().into());
        }
        if let Some(p) = plan_id.filter(|s| !s.is_empty()) {
            sql.push_str(" AND plan_id = ?");
            binds.push(p.to_string().into());
        }
        sql.push_str(" ORDER BY started_at DESC LIMIT ?");
        binds.push((limit.clamp(1, 500) as i64).into());

        let mut stmt = self.conn.prepare(&sql)?;
        let rows = stmt
            .query_map(rusqlite::params_from_iter(binds), row_to_op)?
            .collect::<std::result::Result<Vec<_>, _>>()?;
        Ok(rows)
    }

    pub fn get_operation(&self, id: i64) -> Result<Option<OperationRecord>> {
        self.conn
            .query_row(
                "SELECT id, kind, repo_id, plan_id, snapshot_id, trigger_src, status,
                        started_at, finished_at, pid, files_new, files_changed, files_unmodified,
                        total_files, bytes_added, total_bytes, percent_done, summary_json,
                        log_text, error_message
                 FROM operations WHERE id = ?1",
                params![id],
                row_to_op,
            )
            .optional()
            .map_err(Into::into)
    }

    pub fn last_plan_backup(&self, plan_id: &str) -> Result<Option<OperationRecord>> {
        self.conn
            .query_row(
                "SELECT id, kind, repo_id, plan_id, snapshot_id, trigger_src, status,
                        started_at, finished_at, pid, files_new, files_changed, files_unmodified,
                        total_files, bytes_added, total_bytes, percent_done, summary_json,
                        log_text, error_message
                 FROM operations WHERE plan_id = ?1 AND kind = 'backup'
                 ORDER BY started_at DESC LIMIT 1",
                params![plan_id],
                row_to_op,
            )
            .optional()
            .map_err(Into::into)
    }

    pub fn replace_snapshots(&self, repo_id: &str, snaps: &[CachedSnapshot]) -> Result<()> {
        let tx = self.conn.unchecked_transaction()?;
        tx.execute("DELETE FROM snapshots_cache WHERE repo_id = ?1", params![repo_id])?;
        {
            let mut stmt = tx.prepare(
                "INSERT INTO snapshots_cache
                 (repo_id, snapshot_id, short_id, time, hostname, username, paths_json, tags_json, plan_id, total_files, total_bytes, bytes_added)
                 VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9, ?10, ?11, ?12)",
            )?;
            for s in snaps {
                stmt.execute(params![
                    repo_id,
                    s.snapshot_id,
                    s.short_id,
                    s.time,
                    s.hostname,
                    s.username,
                    serde_json::to_string(&s.paths)?,
                    serde_json::to_string(&s.tags)?,
                    s.plan_id,
                    s.total_files as i64,
                    s.total_bytes as i64,
                    s.bytes_added as i64,
                ])?;
            }
        }
        tx.commit()?;
        Ok(())
    }

    pub fn list_cached_snapshots(
        &self,
        repo_id: Option<&str>,
        plan_id: Option<&str>,
    ) -> Result<Vec<CachedSnapshot>> {
        let mut sql = String::from(
            "SELECT repo_id, snapshot_id, short_id, time, hostname, username,
                    paths_json, tags_json, plan_id, total_files, total_bytes, bytes_added
             FROM snapshots_cache WHERE 1=1",
        );
        let mut binds: Vec<rusqlite::types::Value> = Vec::new();
        if let Some(r) = repo_id.filter(|s| !s.is_empty()) {
            sql.push_str(" AND repo_id = ?");
            binds.push(r.to_string().into());
        }
        if let Some(p) = plan_id.filter(|s| !s.is_empty()) {
            sql.push_str(" AND plan_id = ?");
            binds.push(p.to_string().into());
        }
        sql.push_str(" ORDER BY time DESC");
        let mut stmt = self.conn.prepare(&sql)?;
        let rows = stmt
            .query_map(rusqlite::params_from_iter(binds), |r| {
                let paths_s: String = r.get(6)?;
                let tags_s: String = r.get(7)?;
                Ok(CachedSnapshot {
                    repo_id: r.get(0)?,
                    snapshot_id: r.get(1)?,
                    short_id: r.get(2)?,
                    time: r.get(3)?,
                    hostname: r.get(4)?,
                    username: r.get(5)?,
                    paths: serde_json::from_str(&paths_s).unwrap_or_default(),
                    tags: serde_json::from_str(&tags_s).unwrap_or_default(),
                    plan_id: r.get(8)?,
                    total_files: r.get::<_, i64>(9)? as u64,
                    total_bytes: r.get::<_, i64>(10)? as u64,
                    bytes_added: r.get::<_, i64>(11)? as u64,
                })
            })?
            .collect::<std::result::Result<Vec<_>, _>>()?;
        Ok(rows)
    }

    pub fn save_repo_stats(&self, st: &CachedRepoStats) -> Result<()> {
        self.conn.execute(
            "INSERT INTO repo_stats_cache (repo_id, total_size, total_file_count, snapshots_count, raw_size, updated_at)
             VALUES (?1, ?2, ?3, ?4, ?5, ?6)
             ON CONFLICT(repo_id) DO UPDATE SET
                total_size = excluded.total_size,
                total_file_count = excluded.total_file_count,
                snapshots_count = excluded.snapshots_count,
                raw_size = excluded.raw_size,
                updated_at = excluded.updated_at",
            params![
                st.repo_id,
                st.total_size as i64,
                st.total_file_count as i64,
                st.snapshots_count as i64,
                st.raw_size as i64,
                st.updated_at,
            ],
        )?;
        Ok(())
    }

    pub fn get_repo_stats(&self, repo_id: &str) -> Result<Option<CachedRepoStats>> {
        self.conn
            .query_row(
                "SELECT repo_id, total_size, total_file_count, snapshots_count, raw_size, updated_at
                 FROM repo_stats_cache WHERE repo_id = ?1",
                params![repo_id],
                |r| {
                    Ok(CachedRepoStats {
                        repo_id: r.get(0)?,
                        total_size: r.get::<_, i64>(1)? as u64,
                        total_file_count: r.get::<_, i64>(2)? as u64,
                        snapshots_count: r.get::<_, i64>(3)? as u64,
                        raw_size: r.get::<_, i64>(4)? as u64,
                        updated_at: r.get(5)?,
                    })
                },
            )
            .optional()
            .map_err(Into::into)
    }

    pub fn delete_repo_cache(&self, repo_id: &str) -> Result<()> {
        self.conn
            .execute("DELETE FROM snapshots_cache WHERE repo_id = ?1", params![repo_id])?;
        self.conn
            .execute("DELETE FROM repo_stats_cache WHERE repo_id = ?1", params![repo_id])?;
        Ok(())
    }

    pub fn delete_operation(&self, op_id: i64) -> Result<usize> {
        let n = self.conn.execute(
            "DELETE FROM operations WHERE id = ?1 AND status != 'running'",
            params![op_id],
        )?;
        Ok(n)
    }

    pub fn clear_errors(&self) -> Result<usize> {
        let _ = self.reap_stale_running();
        let n = self.conn.execute(
            "DELETE FROM operations WHERE status IN ('error', 'warning', 'cancelled')",
            [],
        )?;
        Ok(n)
    }

    pub fn clear_operations(&self) -> Result<usize> {
        let _ = self.reap_stale_running();
        let n = self
            .conn
            .execute("DELETE FROM operations WHERE status != 'running'", [])?;
        Ok(n)
    }

    /// Seed rich realistic demo history and snapshots when CAIRN_DEMO=1.
    pub fn seed_demo_if_empty(&self, repo_ids: &[&str], plan_ids: &[&str]) -> Result<()> {
        let count: i64 = self
            .conn
            .query_row("SELECT COUNT(*) FROM operations", [], |r| r.get(0))?;
        if count > 0 {
            return Ok(());
        }
        let now = Utc::now().timestamp_millis();
        let hour = 3_600_000i64;
        if let (Some(r0), Some(p0)) = (repo_ids.first(), plan_ids.first()) {
            self.conn.execute(
                "INSERT INTO operations (kind, repo_id, plan_id, snapshot_id, trigger_src, status, started_at, finished_at, pid, files_new, files_changed, files_unmodified, total_files, bytes_added, total_bytes, percent_done, log_text)
                 VALUES ('backup', ?1, ?2, 'a4f91e0c8d2b4f1a', 'scheduled', 'success', ?3, ?4, 0, 14, 27, 18412, 18453, 48234496, 12845056000, 1.0, 'snapshot a4f91e0c saved (46.0 MiB added)')",
                params![r0, p0, now - 3 * hour, now - 3 * hour + 42_000],
            )?;
            self.conn.execute(
                "INSERT INTO operations (kind, repo_id, plan_id, snapshot_id, trigger_src, status, started_at, finished_at, pid, files_new, files_changed, files_unmodified, total_files, bytes_added, total_bytes, percent_done, log_text)
                 VALUES ('backup', ?1, ?2, '7b22c19e3a01f442', 'scheduled', 'success', ?3, ?4, 0, 8, 19, 18398, 18425, 22190080, 12810000000, 1.0, 'snapshot 7b22c19e saved (21.2 MiB added)')",
                params![r0, p0, now - 27 * hour, now - 27 * hour + 35_000],
            )?;
            self.save_repo_stats(&CachedRepoStats {
                repo_id: (*r0).into(),
                total_size: 4_820_000_000,
                total_file_count: 18_453,
                snapshots_count: 14,
                raw_size: 12_845_056_000,
                updated_at: now - 3 * hour,
            })?;
            self.replace_snapshots(
                r0,
                &[
                    CachedSnapshot {
                        repo_id: (*r0).into(),
                        snapshot_id: "a4f91e0c8d2b4f1a9910c321456789abcdef0123".into(),
                        short_id: "a4f91e0c".into(),
                        time: (Utc::now() - chrono::Duration::hours(3)).to_rfc3339(),
                        hostname: "hearth-workstation".into(),
                        username: "ben".into(),
                        paths: vec!["/home/ben/Documents".into(), "/home/ben/src".into()],
                        tags: vec![format!("cairn:plan:{p0}"), "workstation".into()],
                        plan_id: Some((*p0).into()),
                        total_files: 18_453,
                        total_bytes: 12_845_056_000,
                        bytes_added: 48_234_496,
                    },
                    CachedSnapshot {
                        repo_id: (*r0).into(),
                        snapshot_id: "7b22c19e3a01f4428821b00123456789abcdef45".into(),
                        short_id: "7b22c19e".into(),
                        time: (Utc::now() - chrono::Duration::hours(27)).to_rfc3339(),
                        hostname: "hearth-workstation".into(),
                        username: "ben".into(),
                        paths: vec!["/home/ben/Documents".into(), "/home/ben/src".into()],
                        tags: vec![format!("cairn:plan:{p0}"), "workstation".into()],
                        plan_id: Some((*p0).into()),
                        total_files: 18_425,
                        total_bytes: 12_810_000_000,
                        bytes_added: 22_190_080,
                    },
                ],
            )?;
        }
        if let (Some(r1), Some(p1)) = (repo_ids.get(1), plan_ids.get(1)) {
            self.conn.execute(
                "INSERT INTO operations (kind, repo_id, plan_id, snapshot_id, trigger_src, status, started_at, finished_at, pid, files_new, files_changed, files_unmodified, total_files, bytes_added, total_bytes, percent_done, log_text)
                 VALUES ('backup', ?1, ?2, 'e91d4c3b2a109f88', 'manual', 'success', ?3, ?4, 0, 312, 4, 42100, 42416, 892_000_000, 84_500_000_000, 1.0, 'snapshot e91d4c3b saved (850.7 MiB added)')",
                params![r1, p1, now - 14 * hour, now - 14 * hour + 128_000],
            )?;
            self.save_repo_stats(&CachedRepoStats {
                repo_id: (*r1).into(),
                total_size: 79_200_000_000,
                total_file_count: 42_416,
                snapshots_count: 6,
                raw_size: 84_500_000_000,
                updated_at: now - 14 * hour,
            })?;
            self.replace_snapshots(
                r1,
                &[CachedSnapshot {
                    repo_id: (*r1).into(),
                    snapshot_id: "e91d4c3b2a109f887766554433221100ffeeddcc".into(),
                    short_id: "e91d4c3b".into(),
                    time: (Utc::now() - chrono::Duration::hours(14)).to_rfc3339(),
                    hostname: "hearth-workstation".into(),
                    username: "ben".into(),
                    paths: vec!["/home/ben/Pictures".into()],
                    tags: vec![format!("cairn:plan:{p1}"), "photos".into()],
                    plan_id: Some((*p1).into()),
                    total_files: 42_416,
                    total_bytes: 84_500_000_000,
                    bytes_added: 892_000_000,
                }],
            )?;
        }
        Ok(())
    }
}

pub struct OperationFinish {
    pub op_id: i64,
    pub status: String,
    pub snapshot_id: Option<String>,
    pub files_new: u64,
    pub files_changed: u64,
    pub files_unmodified: u64,
    pub total_files: u64,
    pub bytes_added: u64,
    pub total_bytes: u64,
    pub percent_done: f64,
    pub summary_json: String,
    pub log_text: String,
    pub error_message: String,
}

fn row_to_op(r: &rusqlite::Row) -> rusqlite::Result<OperationRecord> {
    Ok(OperationRecord {
        id: r.get(0)?,
        kind: r.get(1)?,
        repo_id: r.get(2)?,
        plan_id: r.get(3)?,
        snapshot_id: r.get(4)?,
        trigger: r.get(5)?,
        status: r.get(6)?,
        started_at: r.get(7)?,
        finished_at: r.get(8)?,
        pid: r.get::<_, i64>(9)? as u32,
        files_new: r.get::<_, i64>(10)? as u64,
        files_changed: r.get::<_, i64>(11)? as u64,
        files_unmodified: r.get::<_, i64>(12)? as u64,
        total_files: r.get::<_, i64>(13)? as u64,
        bytes_added: r.get::<_, i64>(14)? as u64,
        total_bytes: r.get::<_, i64>(15)? as u64,
        percent_done: r.get(16)?,
        summary_json: r.get(17)?,
        log_text: r.get(18)?,
        error_message: r.get(19)?,
    })
}
