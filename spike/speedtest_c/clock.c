/* clock.c - the time of day for the timing test (clock.h). NOT product
   code. The dates by Howard Hinnant's days_from_civil / civil_from_days
   (public domain, howardhinnant.github.io/date_algorithms.html), written
   again here. */

#include <stdio.h>
#include <string.h>

#include "clock.h"

/* UTC in microseconds when the board's count since power-on was 0. */
static uint64_t utc_at_boot_us;
/* clock_set has been called. */
static bool known;
/* The zone in force. */
static clock_tz_t zone;
/* zone has been read (the UK's rule at the first use otherwise). */
static bool zone_read;

/* Days since 1970-01-01 of a date. */
static int64_t days_from_civil(int y, int m, int d) {
    y -= m <= 2;
    int64_t era = (y >= 0 ? y : y - 399) / 400;
    int64_t yoe = y - era * 400;
    int64_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

/* The date of a day since 1970-01-01. */
static void civil_from_days(int64_t z, int *y, int *m, int *d) {
    z += 719468;
    int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    int64_t doe = z - era * 146097;
    int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    int64_t mp = (5 * doy + 2) / 153;
    *d = (int)(doy - (153 * mp + 2) / 5 + 1);
    *m = (int)(mp < 10 ? mp + 3 : mp - 9);
    *y = (int)(yoe + era * 400 + (*m <= 2));
}

/* Breaks seconds since 1970 down (clock.h). */
void clock_civil(int64_t secs, clock_civil_t *out) {
    int64_t days = secs >= 0 ? secs / 86400 : -((-secs + 86399) / 86400);
    int64_t rest = secs - days * 86400;
    civil_from_days(days, &out->year, &out->month, &out->day);
    out->hour = (int)(rest / 3600);
    out->minute = (int)(rest % 3600 / 60);
    out->second = (int)(rest % 60);
}

/* Reads a zone's name at *p - letters, or <...> - into name. */
static bool read_name(const char **p, char *name) {
    const char *s = *p;
    size_t n = 0;
    if (*s == '<') {
        s++;
        while (*s && *s != '>' && n < CLOCK_NAME_LEN - 1)
            name[n++] = *s++;
        if (*s != '>')
            return false;
        s++;
    } else {
        while (((*s >= 'A' && *s <= 'Z') || (*s >= 'a' && *s <= 'z')) && n < CLOCK_NAME_LEN - 1)
            name[n++] = *s++;
    }
    name[n] = '\0';
    *p = s;
    return n >= 3;
}

/* Reads [+-]hh[:mm[:ss]] at *p into *secs. */
static bool read_time(const char **p, int32_t *secs) {
    const char *s = *p;
    int sign = 1;
    if (*s == '+' || *s == '-')
        sign = *s++ == '-' ? -1 : 1;
    if (*s < '0' || *s > '9')
        return false;
    int32_t part[3] = {0, 0, 0};
    for (int i = 0; i < 3; i++) {
        while (*s >= '0' && *s <= '9')
            part[i] = part[i] * 10 + (*s++ - '0');
        if (*s != ':' || i == 2)
            break;
        s++;
    }
    *secs = sign * (part[0] * 3600 + part[1] * 60 + part[2]);
    *p = s;
    return true;
}

/* Reads a change Mm.w.d[/time] at *p (the other forms are not taken). */
static bool read_change(const char **p, clock_change_t *c) {
    const char *s = *p;
    if (*s++ != 'M')
        return false;
    int v[3] = {0, 0, 0};
    for (int i = 0; i < 3; i++) {
        if (*s < '0' || *s > '9')
            return false;
        while (*s >= '0' && *s <= '9')
            v[i] = v[i] * 10 + (*s++ - '0');
        if (i < 2 && *s++ != '.')
            return false;
    }
    if (v[0] < 1 || v[0] > 12 || v[1] < 1 || v[1] > 5 || v[2] > 6)
        return false;
    c->month = v[0];
    c->week = v[1];
    c->day = v[2];
    c->secs = 2 * 3600;                  /* POSIX's default: 02:00 */
    if (*s == '/') {
        s++;
        if (!read_time(&s, &c->secs))
            return false;
    }
    *p = s;
    return true;
}

/* Reads a POSIX rule (clock.h). */
bool clock_tz_parse(const char *rule, clock_tz_t *tz) {
    clock_tz_t t;
    memset(&t, 0, sizeof t);
    const char *s = rule;
    int32_t off;
    bool ok = s && read_name(&s, t.std_name) && read_time(&s, &off);
    if (ok) {
        t.std_offset = -off;             /* POSIX counts west of UTC as positive */
        if (*s) {
            t.has_dst = true;
            ok = read_name(&s, t.dst_name);
            t.dst_offset = t.std_offset + 3600;
            if (ok && *s && *s != ',') {
                ok = read_time(&s, &off);
                t.dst_offset = -off;
            }
            ok = ok && *s++ == ',' && read_change(&s, &t.start) && *s++ == ',' &&
                 read_change(&s, &t.end) && *s == '\0';
        }
    }
    if (!ok) {
        if (rule != NULL && strcmp(rule, CLOCK_TZ_UK) != 0)
            clock_tz_parse(CLOCK_TZ_UK, tz);   /* the UK's in its place */
        else {
            memset(tz, 0, sizeof *tz);   /* the UK's rule itself failing: GMT all year */
            strcpy(tz->std_name, "GMT");
        }
        return false;
    }
    *tz = t;
    return true;
}

/* The UTC second a change happens in year y; offset is the one in force
   before it. */
static int64_t change_utc(const clock_change_t *c, int y, int32_t offset) {
    int64_t first = days_from_civil(y, c->month, 1);
    int dow = (int)(((first % 7) + 7 + 4) % 7);     /* 1970-01-01 was a Thursday */
    int day = 1 + (c->day - dow + 7) % 7 + (c->week - 1) * 7;
    int next_month = c->month == 12 ? 1 : c->month + 1;
    int64_t month_days = days_from_civil(c->month == 12 ? y + 1 : y, next_month, 1) - first;
    while (day > month_days)
        day -= 7;                        /* week 5: the last one there is */
    return (first + day - 1) * 86400 + c->secs - offset;
}

/* The offset in force at utc_s (clock.h). */
int32_t clock_tz_offset(const clock_tz_t *tz, int64_t utc_s, const char **name) {
    bool dst = false;
    if (tz->has_dst) {
        clock_civil_t c;
        clock_civil(utc_s + tz->std_offset, &c);
        int64_t start = change_utc(&tz->start, c.year, tz->std_offset);
        int64_t end = change_utc(&tz->end, c.year, tz->dst_offset);
        dst = start < end ? (utc_s >= start && utc_s < end)      /* the north */
                          : (utc_s >= start || utc_s < end);     /* the south */
    }
    if (name)
        *name = dst ? tz->dst_name : tz->std_name;
    return dst ? tz->dst_offset : tz->std_offset;
}

/* Sets the clock (clock.h). */
void clock_set(uint64_t utc_us, uint64_t boot_us) {
    utc_at_boot_us = utc_us - boot_us;
    known = true;
}

/* Whether the clock is set (clock.h). */
bool clock_known(void) {
    return known;
}

/* UTC in microseconds at boot_us (clock.h). */
uint64_t clock_utc_us(uint64_t boot_us) {
    return known ? utc_at_boot_us + boot_us : 0;
}

/* Sets the zone (clock.h). */
bool clock_set_zone(const char *rule) {
    zone_read = true;
    return clock_tz_parse(rule, &zone);
}

/* The local time as text (clock.h). */
void clock_format(uint64_t boot_us, bool with_date, char *buf, size_t len) {
    if (len == 0)
        return;
    buf[0] = '\0';
    if (!known)
        return;
    if (!zone_read)
        clock_set_zone(CLOCK_TZ_UK);
    int64_t utc_s = (int64_t)((utc_at_boot_us + boot_us) / 1000000u);
    const char *name;
    int64_t local = utc_s + clock_tz_offset(&zone, utc_s, &name);
    clock_civil_t c;
    clock_civil(local, &c);
    if (with_date)
        snprintf(buf, len, "%04d-%02d-%02d %02d:%02d:%02d %s", c.year, c.month, c.day, c.hour, c.minute,
                 c.second, name);
    else
        snprintf(buf, len, "%02d:%02d:%02d", c.hour, c.minute, c.second);
}
