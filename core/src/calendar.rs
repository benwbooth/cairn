//! systemd `OnCalendar=` expressions, parsed in process (no
//! `systemd-analyze calendar`): validation, the normalized form systemd
//! prints, and the next time it elapses.
//!
//! Grammar (systemd.time(7)): `[WEEKDAYS] [[YEAR-]MONTH-DAY] [HOUR:MINUTE[:SECOND]] [UTC]`
//! or a shorthand (minutely, hourly, daily, weekly, monthly, quarterly,
//! semiannually, yearly/annually). Each date/time field is `*` or a comma
//! list of `VALUE`, `A..B`, `VALUE/STEP` and `A..B/STEP` forms; the day may be `~N` (the Nth
//! last day of the month); seconds may have a fraction. Weekdays: names
//! (Mon or Monday), lists and `A..B` ranges. Time zones other than UTC (and
//! the local one) aren't supported.

use chrono::{DateTime, Datelike, Duration, Local, LocalResult, NaiveDate, NaiveDateTime, TimeZone, Timelike, Utc};

/// One `start[..stop][/repeat]` piece of a field.
#[derive(Clone, Debug, PartialEq)]
struct Piece {
    start: u32,
    stop: Option<u32>,
    repeat: u32,
}

impl Piece {
    fn matches(&self, v: u32) -> bool {
        if v < self.start {
            return false;
        }
        if let Some(stop) = self.stop {
            if v > stop {
                return false;
            }
        }
        if self.repeat == 0 {
            return self.stop.is_some() || v == self.start;
        }
        (v - self.start) % self.repeat == 0
    }
}

/// A field: None = `*` (anything).
type Field = Option<Vec<Piece>>;

fn field_matches(f: &Field, v: u32) -> bool {
    f.as_ref().is_none_or(|ps| ps.iter().any(|p| p.matches(v)))
}

#[derive(Clone, Debug)]
pub struct Calendar {
    /// Bit 0 = Monday … bit 6 = Sunday; 0 = any day.
    weekdays: u8,
    year: Field,
    month: Field,
    day: Field,
    /// `~`: days counted back from the month's end.
    end_of_month: bool,
    hour: Field,
    minute: Field,
    /// In microseconds (fractions allowed).
    second: Field,
    utc: bool,
}

const DAYS: [&str; 7] = ["Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"];
const FULL_DAYS: [&str; 7] = ["monday", "tuesday", "wednesday", "thursday", "friday", "saturday", "sunday"];

fn weekday(s: &str) -> Option<u32> {
    let l = s.to_ascii_lowercase();
    (0..7).find(|&i| l == DAYS[i].to_ascii_lowercase() || l == FULL_DAYS[i]).map(|i| i as u32)
}

fn parse_weekdays(s: &str) -> Option<u8> {
    let mut bits = 0u8;
    for part in s.split(',').filter(|p| !p.is_empty()) {
        match part.split_once("..").or_else(|| part.split_once('-')) {
            Some((a, b)) => {
                let (a, b) = (weekday(a)?, weekday(b)?);
                if a > b {
                    return None;
                }
                for d in a..=b {
                    bits |= 1 << d;
                }
            }
            None => bits |= 1 << weekday(part)?,
        }
    }
    (bits != 0).then_some(bits)
}

/// A number, or (for seconds, `micro`) a decimal in microseconds.
fn number(s: &str, micro: bool) -> Option<u32> {
    if s.is_empty() {
        return None;
    }
    if micro {
        let (int, frac) = s.split_once('.').unwrap_or((s, ""));
        if int.is_empty() || !int.bytes().all(|b| b.is_ascii_digit()) || !frac.bytes().all(|b| b.is_ascii_digit()) || frac.len() > 6 {
            return None;
        }
        let f: u32 = format!("{frac:0<6}").parse().ok()?;
        return int.parse::<u32>().ok()?.checked_mul(1_000_000)?.checked_add(f);
    }
    if !s.bytes().all(|b| b.is_ascii_digit()) {
        return None;
    }
    s.parse().ok()
}

/// One field: `*`, or a comma list of `V`, `A..B`, `V/S`, `A..B/S`.
/// `max` is the largest value allowed (in the field's units).
fn parse_field(s: &str, min: u32, max: u32, micro: bool) -> Result<Field, String> {
    if s == "*" {
        return Ok(None);
    }
    let bad = || format!("“{s}” isn't a valid value");
    let mut pieces = Vec::new();
    for part in s.split(',') {
        let (range, repeat) = match part.split_once('/') {
            Some((r, st)) => (r, Some(number(st, micro).filter(|&v| v > 0).ok_or_else(bad)?)),
            None => (part, None),
        };
        // (systemd has no `*/N`: a repeat starts at a value, `0/N`.)
        let (start, stop) = {
            match range.split_once("..") {
                Some((a, b)) => {
                    let (a, b) = (number(a, micro).ok_or_else(bad)?, number(b, micro).ok_or_else(bad)?);
                    if a > b {
                        return Err(bad());
                    }
                    (a, Some(b))
                }
                None => (number(range, micro).ok_or_else(bad)?, None),
            }
        };
        if start < min || start > max || stop.is_some_and(|b| b > max) {
            return Err(format!("“{s}” is out of range"));
        }
        pieces.push(Piece { start, stop, repeat: repeat.unwrap_or(0) });
    }
    Ok(Some(pieces))
}

fn shorthand(s: &str) -> Option<&'static str> {
    Some(match s.to_ascii_lowercase().as_str() {
        "minutely" => "*-*-* *:*:00",
        "hourly" => "*-*-* *:00:00",
        "daily" => "*-*-* 00:00:00",
        "weekly" => "Mon *-*-* 00:00:00",
        "monthly" => "*-*-01 00:00:00",
        "quarterly" => "*-01,04,07,10-01 00:00:00",
        "semiannually" | "semi-annually" => "*-01,07-01 00:00:00",
        "yearly" | "annually" => "*-01-01 00:00:00",
        _ => return None,
    })
}

impl Calendar {
    pub fn parse(expr: &str) -> Result<Calendar, String> {
        let expr = expr.trim();
        if expr.is_empty() {
            return Err("Calendar expression cannot be empty.".into());
        }
        let mut toks: Vec<&str> = expr.split_whitespace().collect();
        let mut utc = false;
        if toks.len() > 1 && toks.last().is_some_and(|t| t.eq_ignore_ascii_case("utc")) {
            utc = true;
            toks.pop();
        }
        let joined = toks.join(" ");
        let base = shorthand(&joined).map(str::to_string).unwrap_or(joined);
        let mut toks: Vec<&str> = base.split_whitespace().collect();
        let mut cal = Calendar { weekdays: 0, year: None, month: None, day: None, end_of_month: false,
                                 hour: None, minute: None, second: None, utc };
        if let Some(first) = toks.first() {
            if !first.contains(':') && !first.contains('*') && !first.starts_with(|c: char| c.is_ascii_digit()) {
                cal.weekdays = parse_weekdays(first).ok_or_else(|| format!("“{first}” isn't a weekday"))?;
                toks.remove(0);
            }
        }
        let (mut date, mut time) = (None, None);
        for t in toks {
            if t.contains(':') && time.is_none() {
                time = Some(t);
            } else if (t.contains('-') || t.contains('~')) && date.is_none() && time.is_none() {
                date = Some(t);
            } else if let Some(other) = shorthand(t).filter(|_| date.is_none() && time.is_none()) {
                // "Mon daily" isn't systemd's either; be strict.
                return Err(format!("“{t}” can't be combined (it means {other})"));
            } else {
                return Err(format!("“{t}” isn't a date or a time"));
            }
        }
        if let Some(d) = date {
            // [YEAR-]MONTH-DAY or MONTH~DAY.
            let (ym, dd, eom) = match d.rsplit_once('~') {
                Some((ym, dd)) => (ym, dd, true),
                None => match d.rsplit_once('-') {
                    Some((ym, dd)) => (ym, dd, false),
                    None => return Err(format!("“{d}” isn't a date")),
                },
            };
            let (y, m) = match ym.split_once('-') {
                Some((y, m)) => (Some(y), m),
                None => (None, ym),
            };
            if let Some(y) = y {
                cal.year = parse_field(y, 1970, 2199, false)?;
            }
            cal.month = parse_field(m, 1, 12, false)?;
            cal.day = parse_field(dd, 1, 31, false)?;
            cal.end_of_month = eom;
        }
        match time {
            Some(t) => {
                let parts: Vec<&str> = t.split(':').collect();
                if parts.len() < 2 || parts.len() > 3 {
                    return Err(format!("“{t}” isn't a time"));
                }
                cal.hour = parse_field(parts[0], 0, 23, false)?;
                cal.minute = parse_field(parts[1], 0, 59, false)?;
                cal.second = match parts.get(2) {
                    Some(s) => parse_field(s, 0, 59_999_999, true)?,
                    None => Some(vec![Piece { start: 0, stop: None, repeat: 0 }]),
                };
            }
            None => {
                let zero = || Some(vec![Piece { start: 0, stop: None, repeat: 0 }]);
                (cal.hour, cal.minute, cal.second) = (zero(), zero(), zero());
            }
        }
        Ok(cal)
    }

    /// systemd's normalized form ("Mon..Fri *-*-* 03:30:00").
    pub fn normalized(&self) -> String {
        let mut out = String::new();
        if self.weekdays != 0 {
            let mut parts = Vec::new();
            let mut d = 0;
            while d < 7 {
                if self.weekdays & (1 << d) == 0 {
                    d += 1;
                    continue;
                }
                let mut e = d;
                while e + 1 < 7 && self.weekdays & (1 << (e + 1)) != 0 {
                    e += 1;
                }
                match e - d {
                    0 => parts.push(DAYS[d].to_string()),
                    1 => { parts.push(DAYS[d].to_string()); parts.push(DAYS[e].to_string()); }
                    _ => parts.push(format!("{}..{}", DAYS[d], DAYS[e])),
                }
                d = e + 1;
            }
            out.push_str(&parts.join(","));
            out.push(' ');
        }
        let f = |field: &Field, width: usize, micro: bool| -> String {
            let Some(ps) = field else { return "*".into() };
            let num = |v: u32| if micro {
                if v % 1_000_000 == 0 { format!("{:02}", v / 1_000_000) } else { format!("{:02}.{:06}", v / 1_000_000, v % 1_000_000) }
            } else {
                format!("{v:0width$}")
            };
            ps.iter().map(|p| {
                let mut s = num(p.start);
                if let Some(b) = p.stop { s += &format!("..{}", num(b)); }
                if p.repeat > 0 { s += &format!("/{}", if micro { num(p.repeat).trim_start_matches('0').to_string() } else { p.repeat.to_string() }); }
                s
            }).collect::<Vec<_>>().join(",")
        };
        out.push_str(&format!("{}-{}{}{} {}:{}:{}",
            f(&self.year, 4, false), f(&self.month, 2, false), if self.end_of_month { "~" } else { "-" }, f(&self.day, 2, false),
            f(&self.hour, 2, false), f(&self.minute, 2, false), f(&self.second, 2, true)));
        if self.utc {
            out.push_str(" UTC");
        }
        out
    }

    fn date_matches(&self, d: NaiveDate) -> bool {
        if self.weekdays != 0 && self.weekdays & (1 << d.weekday().num_days_from_monday()) == 0 {
            return false;
        }
        if !field_matches(&self.year, d.year() as u32) || !field_matches(&self.month, d.month()) {
            return false;
        }
        let day = if self.end_of_month {
            // ~1 = the last day.
            let last = days_in_month(d.year(), d.month());
            last - d.day() + 1
        } else {
            d.day()
        };
        field_matches(&self.day, day)
    }

    /// The first matching time of day at or after `from` seconds.
    fn first_time(&self, from: u32) -> Option<u32> {
        for h in 0..24u32 {
            if !field_matches(&self.hour, h) || (h + 1) * 3600 <= from {
                continue;
            }
            for m in 0..60u32 {
                if !field_matches(&self.minute, m) || h * 3600 + (m + 1) * 60 <= from {
                    continue;
                }
                for s in 0..60u32 {
                    let t = h * 3600 + m * 60 + s;
                    if t >= from && self.second_matches(s) {
                        return Some(t);
                    }
                }
            }
        }
        None
    }

    fn second_matches(&self, s: u32) -> bool {
        // Whole seconds only (a fractional second elapses within it).
        let Some(ps) = &self.second else { return true };
        let (lo, hi) = (s * 1_000_000, s * 1_000_000 + 999_999);
        ps.iter().any(|p| (lo..=hi).any(|us| us % 1000 == 0 && p.matches(us)) || p.matches(lo))
    }

    /// The next time after `now` this elapses (local time unless UTC).
    pub fn next_after(&self, now: DateTime<Local>) -> Option<DateTime<Local>> {
        let now_naive = if self.utc { now.with_timezone(&Utc).naive_utc() } else { now.naive_local() } + Duration::seconds(1);
        let mut day = now_naive.date();
        let mut from = now_naive.time().num_seconds_from_midnight();
        // Up to the last year a field allows (Feb 29 on a Monday is rare).
        for _ in 0..(366 * 230) {
            if self.date_matches(day) {
                let mut f = from;
                while let Some(t) = self.first_time(f) {
                    let ndt = NaiveDateTime::new(day, chrono::NaiveTime::from_num_seconds_from_midnight_opt(t, 0)?);
                    let at = if self.utc {
                        Some(Utc.from_utc_datetime(&ndt).with_timezone(&Local))
                    } else {
                        match Local.from_local_datetime(&ndt) {
                            LocalResult::Single(t) => Some(t),
                            LocalResult::Ambiguous(a, _) => Some(a),
                            // In a DST gap: the next matching time.
                            LocalResult::None => None,
                        }
                    };
                    if at.is_some() {
                        return at;
                    }
                    f = t + 1;
                }
            }
            day = day.succ_opt()?;
            from = 0;
            if day.year() > 2199 {
                break;
            }
        }
        None
    }
}

fn days_in_month(y: i32, m: u32) -> u32 {
    let (ny, nm) = if m == 12 { (y + 1, 1) } else { (y, m + 1) };
    NaiveDate::from_ymd_opt(ny, nm, 1).and_then(|d| d.pred_opt()).map(|d| d.day()).unwrap_or(28)
}

/// (normalized form, next elapse "Thu 2026-12-10 03:30:00"), or why it
/// isn't valid.
pub fn validate(expr: &str) -> Result<(String, String), String> {
    let cal = Calendar::parse(expr).map_err(|e| format!("Invalid calendar expression: {e}"))?;
    let next = cal.next_after(Local::now()).ok_or("This calendar expression never elapses.")?;
    Ok((cal.normalized(), next.format("%a %Y-%m-%d %H:%M:%S").to_string()))
}

#[cfg(test)]
mod tests {
    use super::*;

    fn norm(e: &str) -> String {
        Calendar::parse(e).unwrap().normalized()
    }

    #[test]
    fn normalizes_like_systemd() {
        for (e, n) in [
            ("daily", "*-*-* 00:00:00"),
            ("hourly", "*-*-* *:00:00"),
            ("weekly", "Mon *-*-* 00:00:00"),
            ("quarterly", "*-01,04,07,10-01 00:00:00"),
            ("Sun *-*-* 03:30:00", "Sun *-*-* 03:30:00"),
            ("Mon..Fri 9:5", "Mon..Fri *-*-* 09:05:00"),
            ("Mon,Tue 12:00", "Mon,Tue *-*-* 12:00:00"),
            ("Sat,Sun,Mon 1:2:3", "Mon,Sat,Sun *-*-* 01:02:03"),
            ("*-*-01 04:00:00", "*-*-01 04:00:00"),
            ("*-*-* 00/4:00:00", "*-*-* 00/4:00:00"),
            ("2027-1..3-5 1:2:3.5", "2027-01..03-05 01:02:03.500000"),
            ("*-02~01 12:00", "*-02~01 12:00:00"),
            ("03:30 UTC", "*-*-* 03:30:00 UTC"),
            ("*:0/15", "*-*-* *:00/15:00"),
        ] {
            assert_eq!(norm(e), n, "{e}");
        }
    }

    #[test]
    fn rejects_nonsense() {
        for e in ["", "*-*-* */4:00", "Funday 03:00", "25:00", "*-13-01", "1..", "*-*-* 1:2:3:4", "every day"] {
            assert!(Calendar::parse(e).is_err(), "{e}");
        }
    }

    #[test]
    fn next_elapse() {
        let at = |s: &str| Local.from_local_datetime(&NaiveDateTime::parse_from_str(s, "%Y-%m-%d %H:%M:%S").unwrap()).single().unwrap();
        let next = |e: &str, now: &str| Calendar::parse(e).unwrap().next_after(at(now)).map(|t| t.format("%Y-%m-%d %H:%M:%S").to_string());
        assert_eq!(next("Sun *-*-* 03:30:00", "2026-12-04 18:00:00").as_deref(), Some("2026-12-06 03:30:00"));
        assert_eq!(next("daily", "2026-12-04 18:00:00").as_deref(), Some("2026-12-05 00:00:00"));
        assert_eq!(next("*-*-* 00/4:00:00", "2026-12-04 18:00:00").as_deref(), Some("2026-12-04 20:00:00"));
        assert_eq!(next("*-02~01 12:00", "2027-01-10 00:00:00").as_deref(), Some("2027-02-28 12:00:00"));
        assert_eq!(next("*-02-29", "2026-03-01 00:00:00").as_deref(), Some("2028-02-29 00:00:00"));
        assert_eq!(next("*:0/15", "2026-12-04 18:07:00").as_deref(), Some("2026-12-04 18:15:00"));
        assert_eq!(next("*-02-30", "2026-03-01 00:00:00"), None);
    }
}

#[cfg(test)]
mod parity {
    /// CAIRN_CAL_EXPRS="expr|expr|…": prints "expr => normalized | next" (compare with systemd-analyze calendar).
    #[test]
    #[ignore]
    fn print() {
        for e in std::env::var("CAIRN_CAL_EXPRS").unwrap_or_default().split('|') {
            match super::validate(e) {
                Ok((n, x)) => println!("OURS {e} => {n} | {x}"),
                Err(err) => println!("OURS {e} => ERR {err}"),
            }
        }
    }
}
