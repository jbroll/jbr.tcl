# User manual

Covers `cron` and `strtod`. The other modules are not described here yet.

## cron

```tcl
package require jbr::cron

cron "Mon at 09:30" { puts "weekly" }
```

`cron when action` runs `action` each time the schedule `when` comes round. It
needs a running event loop (`vwait` or Tk).

| `when` | Runs |
|---|---|
| `Mon at 09:30`, `Monday at 09:30` | weekly, on that day at that local time |
| `09:30` | daily, at that local time |
| `every 1h at 45m` | every interval, at that offset into it |
| `every hour at 45 minutes` | hourly, at that minute |
| `every minute at 30 seconds` | every minute, at that second |

- A weekday is its three-letter abbreviation or its full name, capitalized:
  `Tue` or `Tuesday`, not `Tues`.
- A time of day is 24-hour `HH:MM`, two digits each.
- An interval or offset is a whole number and a unit: `s`, `m`, `h`, `d`, `w`,
  `t` (30 days) or `y` (365 days). Intervals are counted from midnight UTC on
  1970-01-01, so `every 1d at 9h` runs at 09:00 UTC.

Any other `when` is an error: `No match for cron request ...`.

`cron` returns the `after` id of the first run. Cancelling it stops the schedule
only before that run. If `action` raises an error, the schedule ends.

## strtod

```tcl
package require jbr::strtod

strtod 12:30:00      ;# 12.5
strtod -00:30:00     ;# -0.5
sexagesimal -0.5     ;# -00:30:0.0000
```

`strtod x` converts `h:m:s` or `d:m:s` to a decimal number. A leading `-` applies
to the whole value, including when the first field is zero. Anything without
exactly three fields is returned unchanged.

`sexagesimal x ?format?` converts a decimal number to `d:m:s`. `format` is the
`format` specifier for the seconds, `%05.4f` by default.
