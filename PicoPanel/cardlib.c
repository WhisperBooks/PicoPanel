/* cardlib.c - the card's library file (cardlib.h). NOT product code. */

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"
#include "pico/rand.h"

#include "card.h"
#include "cardlib.h"

/* The file. */
#define LIB_PATH "/.epubunum-library"
/* A write cut short leaves this one alone (card_write_new). */
#define LIB_NEW LIB_PATH ".new"
/* Bytes of the file kept: longer is not ours. */
#define LIB_MAX 1024
/* A read or a write that failed is tried again after this long, in ms. */
#define AGAIN_MS 5000u

/* How it stands. */
static cardlib_state_t state;
/* The id. */
static char lib_id[CARDLIB_ID_LEN];
/* The name. */
static char lib_name[CARDLIB_NAME_LEN];
/* The file as read: written back with only our own members changed, so that
   what a later program adds is kept. */
static char lib_text[LIB_MAX];
/* When it was last tried, in ms. */
static uint32_t tried_ms;

/* ---- the file's text ------------------------------------------------------- */

/* The end of the JSON string that begins at p (its opening quote): just after
   its closing one; NULL when it has none. */
static const char *string_end(const char *p) {
    for (p++; *p; p++) {
        if (*p == '\\' && p[1])
            p++;
        else if (*p == '"')
            return p + 1;
    }
    return NULL;
}

/* The value of the member key of the object t, NOT one inside another value:
   where it begins, its bytes into len. NULL when there is none, or t is no
   object. Only strings, numbers and plain words are told apart: enough for a
   file of a few members; one with an object or a list in it has them walked
   over whole. */
static const char *member(const char *t, const char *key, size_t *len) {
    const char *p = t + strspn(t, " \t\r\n");
    if (*p++ != '{')
        return NULL;
    size_t kl = strlen(key);
    for (;;) {
        p += strspn(p, " \t\r\n,");
        if (*p != '"')
            return NULL;                 /* the end, or no member */
        const char *name = p + 1, *e = string_end(p);
        if (!e)
            return NULL;
        bool is = (size_t)(e - 1 - name) == kl && strncmp(name, key, kl) == 0;
        p = e + strspn(e, " \t\r\n");
        if (*p++ != ':')
            return NULL;
        p += strspn(p, " \t\r\n");
        const char *v = p;
        int deep = 0;
        for (; *p; p++) {
            if (*p == '"') {
                p = string_end(p);
                if (!p)
                    return NULL;
                p--;
            } else if (*p == '{' || *p == '[') {
                deep++;
            } else if ((*p == '}' || *p == ']') && deep > 0) {
                deep--;
            } else if (deep == 0 && (*p == ',' || *p == '}')) {
                break;
            }
        }
        if (!*p)
            return NULL;                 /* cut short: not a whole object */
        if (is) {
            *len = (size_t)(p - v);
            while (*len > 0 && strchr(" \t\r\n", v[*len - 1]))
                (*len)--;
            return v;
        }
    }
}

/* A string member of t into out (cap bytes); false when there is none, it is no
   plain string (a backslash in it: neither an id nor a name of ours has one),
   or it does not fit. */
static bool member_text(const char *t, const char *key, char *out, size_t cap) {
    size_t n;
    const char *v = member(t, key, &n);
    if (!v || n < 2 || v[0] != '"' || v[n - 1] != '"' || n - 2 >= cap || memchr(v, '\\', n))
        return false;
    memcpy(out, v + 1, n - 2);
    out[n - 2] = '\0';
    return true;
}

/* A UUID with its dashes, made lower case. */
static bool id_good(char *t) {
    if (strlen(t) != 36)
        return false;
    for (int i = 0; i < 36; i++) {
        if (i == 8 || i == 13 || i == 18 || i == 23) {
            if (t[i] != '-')
                return false;
            continue;
        }
        if (t[i] >= 'A' && t[i] <= 'F')
            t[i] = (char)(t[i] + 32);
        if (!((t[i] >= '0' && t[i] <= '9') || (t[i] >= 'a' && t[i] <= 'f')))
            return false;
    }
    return true;
}

/* The file's text taken: true when it has an id. A name that cannot be shown is
   as none - the books are served all the same. */
static bool take(const char *t) {
    char id[CARDLIB_ID_LEN], name[CARDLIB_NAME_LEN];
    if (!member_text(t, "id", id, sizeof id) || !id_good(id))
        return false;
    if (!member_text(t, "name", name, sizeof name))
        name[0] = '\0';
    for (const char *p = name; *p; p++)
        if ((unsigned char)*p < 0x20 || *p == 0x7F) {
            name[0] = '\0';
            break;
        }
    memcpy(lib_id, id, sizeof lib_id);
    memcpy(lib_name, name, sizeof lib_name);
    return true;
}

/* The card can be read: its top folder answers. "No such file" of a card that
   was pulled out a moment ago is not believed. */
static bool certainly_none(void) {
    return card_text_get(LIB_PATH, lib_text, sizeof lib_text) == 0 && card_answers();
}

/* Writes a file with a new id. */
static void make(void) {
    uint8_t r[16];
    for (int i = 0; i < 16; i += 4) {
        uint32_t w = get_rand_32();
        memcpy(r + i, &w, 4);
    }
    r[6] = (uint8_t)((r[6] & 0x0F) | 0x40);   /* a version 4 UUID */
    r[8] = (uint8_t)((r[8] & 0x3F) | 0x80);
    char id[CARDLIB_ID_LEN];
    int n = 0;
    for (int i = 0; i < 16; i++) {
        if (i == 4 || i == 6 || i == 8 || i == 10)
            id[n++] = '-';
        snprintf(id + n, 3, "%02x", r[i]);
        n += 2;
    }
    snprintf(lib_text, sizeof lib_text, "{\"format\":1,\"id\":\"%s\",\"name\":\"\"}\n", id);
    if (!card_write_new(LIB_PATH, lib_text)) {
        state = CARDLIB_UNWRITTEN;
        printf("library: the card has no library file, and it could not be written\n");
        return;
    }
    memcpy(lib_id, id, sizeof lib_id);
    lib_name[0] = '\0';
    state = CARDLIB_GOOD;
    printf("library: a new one - id %s, kept on the card\n", lib_id);
}

/* The file read, or made. */
static void look(void) {
    tried_ms = to_ms_since_boot(get_absolute_time());
    lib_id[0] = '\0';
    lib_name[0] = '\0';
    state = CARDLIB_NONE;
    if (!card_mounted())
        return;
    int got = card_text_get(LIB_PATH, lib_text, sizeof lib_text);
    if (got == 0) {                      /* a write cut between its last two steps leaves its .new */
        int fresh = card_text_get(LIB_NEW, lib_text, sizeof lib_text);
        if (fresh < 0) {
            got = -1;
        } else if (fresh > 0 && take(lib_text)) {
            if (card_text_rename(LIB_NEW, LIB_PATH)) {
                printf("library: its file taken from its .new - a write had been cut short\n");
                got = 1;
            } else {
                lib_id[0] = '\0';
                lib_name[0] = '\0';
                got = -1;
            }
        }                                /* one that is not whole was never the library's: written over */
    }
    if (got < 0) {
        state = CARDLIB_UNREAD;
        printf("library: the card's library file could not be read - NOTHING WRITTEN, tried again\n");
    } else if (got > 0) {
        if (take(lib_text)) {
            state = CARDLIB_GOOD;
            printf("library: id %s, name \"%s\"\n", lib_id, lib_name);
        } else {
            state = CARDLIB_DAMAGED;
            printf("library: the card's library file has no id in it - left as it is; /library-new makes a new one\n");
        }
    } else if (certainly_none()) {
        make();
    } else {
        state = CARDLIB_UNREAD;
        printf("library: the card did not answer - NOTHING WRITTEN, tried again\n");
    }
}

/* ---- cardlib.h's ----------------------------------------------------------- */

/* The card changed. */
void cardlib_look(void) {
    look();
}

/* Tried again. */
bool cardlib_step(void) {
    if ((state != CARDLIB_UNREAD && state != CARDLIB_UNWRITTEN) || card_stream_busy() ||
        to_ms_since_boot(get_absolute_time()) - tried_ms < AGAIN_MS)
        return false;
    cardlib_state_t was = state;
    look();
    return state != was;
}

/* How it stands. */
cardlib_state_t cardlib_state(void) {
    return state;
}

/* The id. */
const char *cardlib_id(void) {
    return lib_id;
}

/* The name. */
const char *cardlib_name(void) {
    return lib_name;
}

/* Why it is not served. */
const char *cardlib_why(void) {
    switch (state) {
    case CARDLIB_UNREAD:
        return "card not read, trying again";
    case CARDLIB_DAMAGED:
        return "library file damaged";
    case CARDLIB_UNWRITTEN:
        return "card can't be written";
    default:
        return NULL;
    }
}

/* Named. */
bool cardlib_set_name(const char *name) {
    static char text[LIB_MAX];
    if (state != CARDLIB_GOOD || strlen(name) >= CARDLIB_NAME_LEN || strpbrk(name, "\"\\") || card_stream_busy())
        return false;
    /* the file AS IT IS, read again: not what was in memory of it */
    if (card_text_get(LIB_PATH, lib_text, sizeof lib_text) != 1)
        return false;
    char id[CARDLIB_ID_LEN];
    if (!member_text(lib_text, "id", id, sizeof id) || !id_good(id) || strcmp(id, lib_id) != 0)
        return false;                    /* another card's: it is looked at in a moment */
    size_t n;
    const char *v = member(lib_text, "name", &n);
    int put;
    if (v) {
        put = snprintf(text, sizeof text, "%.*s\"%s\"%s", (int)(v - lib_text), lib_text, name, v + n);
    } else {
        const char *open = strchr(lib_text, '{') + 1;   /* there is an id: not an empty object */
        put = snprintf(text, sizeof text, "%.*s\"name\":\"%s\",%s", (int)(open - lib_text), lib_text, name, open);
    }
    if (put < 0 || put >= (int)sizeof text || !card_write_new(LIB_PATH, text))
        return false;
    snprintf(lib_name, sizeof lib_name, "%s", name);
    printf("library: named \"%s\"\n", lib_name);
    return true;
}

/* A new id for a damaged one. */
bool cardlib_renew(void) {
    if (state != CARDLIB_DAMAGED || card_stream_busy())
        return false;
    make();
    if (state == CARDLIB_GOOD)
        return true;
    state = CARDLIB_DAMAGED;
    return false;
}
