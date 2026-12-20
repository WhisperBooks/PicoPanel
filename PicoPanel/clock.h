/* clock.h - the time of day for the timing test (delivery 30, the owner
   2026-12-16 22:16: "NTP can go in ASAP"). NOT product code.

   The board has no clock of its own that keeps the date: NTP (lwIP's
   SNTP, main.c) gives UTC, and that is kept as an offset from the
   board's microsecond count since power-on (which never wraps). The
   local time comes from a POSIX time-zone rule - "GMT0BST,M3.5.0/1,
   M10.5.0" for the UK - so any zone can be set later (the owner 22:17:
   "Does imply the user will need to set Time Zone on first boot" - the
   WiFi setup's page on the phone can send the phone's own, delivery 31).
   Nothing here touches the SDK: tested on the PC. */

#ifndef CLOCK_H
#define CLOCK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The UK's rule, the default until one is set (assumed - the owner is in
   London): GMT, and BST (an hour on) from 01:00 UTC on the last Sunday
   of March to 01:00 UTC on the last Sunday of October. */
#define CLOCK_TZ_UK "GMT0BST,M3.5.0/1,M10.5.0"

/* Bytes of a zone's name ("GMT", "BST"), its closing NUL included. */
#define CLOCK_NAME_LEN 8

/* A change between standard and summer time: month (1 - 12), week (1 -
   5, 5 = the last), day (0 = Sunday), and the local time of day it
   happens, in seconds. */
typedef struct {
    /* The month. */
    int month;
    /* The week of the month (5: the last). */
    int week;
    /* The day of the week (0 Sunday - 6 Saturday). */
    int day;
    /* When on that day, in seconds of local time before the change. */
    int32_t secs;
} clock_change_t;

/* A time zone, read from a POSIX rule by clock_tz_parse. */
typedef struct {
    /* Standard time's name. */
    char std_name[CLOCK_NAME_LEN];
    /* Seconds standard time is ahead of UTC (GMT 0, CET 3600). */
    int32_t std_offset;
    /* The zone has summer time. */
    bool has_dst;
    /* Summer time's name. */
    char dst_name[CLOCK_NAME_LEN];
    /* Seconds summer time is ahead of UTC. */
    int32_t dst_offset;
    /* When summer time begins. */
    clock_change_t start;
    /* When it ends. */
    clock_change_t end;
} clock_tz_t;

/* A date and time of day, broken down. */
typedef struct {
    /* The year. */
    int year;
    /* The month, 1 - 12. */
    int month;
    /* The day of the month, 1 - 31. */
    int day;
    /* The hour, 0 - 23. */
    int hour;
    /* The minute, 0 - 59. */
    int minute;
    /* The second, 0 - 59. */
    int second;
} clock_civil_t;

/* Reads a POSIX rule - "std offset [dst [offset] [,start[/time],end[/time]]]",
   the changes in the Mm.w.d form only - into tz. Returns false (tz then
   the UK's) when it cannot be read. */
bool clock_tz_parse(const char *rule, clock_tz_t *tz);

/* Seconds the zone is ahead of UTC at utc_s (seconds since 1970), with
   the name in force put in *name (may be NULL). */
int32_t clock_tz_offset(const clock_tz_t *tz, int64_t utc_s, const char **name);

/* Seconds since 1970 as a date and time (no zone applied). */
void clock_civil(int64_t secs, clock_civil_t *out);

/* Sets the clock: utc_us (microseconds since 1970) was the time when the
   board's count since power-on was boot_us. */
void clock_set(uint64_t utc_us, uint64_t boot_us);

/* True once clock_set has been called. */
bool clock_known(void);

/* UTC in microseconds since 1970 at boot_us (time_us_64()); 0 when the
   clock is not set (delivery 46: SQLite's file layer asks it). */
uint64_t clock_utc_us(uint64_t boot_us);

/* Sets the zone from a POSIX rule (false, and the UK's kept, when it
   cannot be read). */
bool clock_set_zone(const char *rule);

/* The local time at the board's count boot_us, as "2026-12-16 22:16:05
   GMT" (with_date) or "22:16:05" - into buf of len bytes. "" when the
   clock is not set. */
void clock_format(uint64_t boot_us, bool with_date, char *buf, size_t len);

#endif
