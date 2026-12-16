# For fpcBookManager's session - from PicoPanel's, 2026-12-16

The owner (22:19): "Notes needed for fpc version I guess". Written in
PicoPanel's session, which cannot change fpcBookManager: to be taken
over there (its own notes, its own words), then this file may go.
Nothing here is decided for fpcBookManager - each point is what the
owner said tonight and what PicoPanel did with it.

## 1. The time (the owner 22:12 - 22:19)

"What are we doing about time? A N[T]P lookup would be useful. Actually
I'm thinking more of reader here but it also applies to server." -
"NTP can go in ASAP". PicoPanel took it in its delivery 30: lwIP's SNTP
asks pool.ntp.org after the WiFi is joined and every hour; log lines
carry the local time.

For the Zero: Raspberry Pi OS normally keeps its clock by NTP itself
(systemd-timesyncd) once on a network - to check on the shipped image
(notes/kickstarter.md's read-only system), not assumed. Nothing in
fpcBookManager's notes or code mentions the time or a time zone today
(searched 2026-12-16).

## 2. The time zone - set from the phone (the owner 22:17 - 22:19)

"Does imply the user will need to set Time Zone on first boot" - "Phone
setting it is a good plan". The first start's WiFi setup is a page on
the user's phone (fpcBookManager's notes/kickstarter.md 4: the
hotspot, the QR code, the captive portal); the phone's browser knows
its own zone, so the page can send it with the network and its
password - no question asked. PicoPanel keeps the zone as a POSIX rule
("GMT0BST,M3.5.0/1,M10.5.0" for the UK - its default until set); on
the Zero, the same page can set the system's zone.

## 3. Parental controls - "needs some thought" (the owner 22:12 - 22:16)

"Daddy doesn't want kids using PicoPanel at certain times sort of thing
- need some thought though as it'll involve local accounts... as I said
it needs some thought". Not to be built yet. The points PicoPanel's
session put to him, for whoever designs it:

- A server can refuse only what it serves (streaming, downloads); a
  book already on a tablet can be held back only by the reader - so
  both ends.
- Rules on the paired DEVICE need no accounts (each reader is paired
  under its own id already); per-PERSON profiles (a shared tablet) mean
  accounts on the reader with a parent's PIN.
- A child can change a tablet's clock: the server's NTP time should
  count (a reader could ask it - /info), the reader's own only when
  offline.
- It needs the link protocol (a "not now - from 07:00" answer, rules
  per client): epubunum's notes/Link-protocol.md first, as always.
- Where the parent sets the rules: the desktop BookManager, a panel, or
  the reader behind a PIN.

The first choice to make: rules per device, or per person.

## 4. A line for a FAQ (the owner 21:43)

"most just use WiFi anyway - ... something to put in a FAQ": downloads
are fastest when the reader or the server is wired to the router; with
both on WiFi every byte crosses the air twice.
