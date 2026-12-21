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

## 5. How many readers the Zero serves at once (asked 2026-12-21 14:08)

The owner, after three readers played three books from the Presto at once
(PicoPanel's notes/spike.md 66's end): "3 at once is fine and we're leaving some
head-room for the Pico. What are the limits for the Pi Zero 2W". READ FROM
fpcBookManager's code at 1ec56fc ("Audiobooks"), NOT RUN:
- bookmanagerd sets NO LIMIT of its own: fphttpserver with Threaded := True (a
  thread for each connection), QueueSize 64 waiting (server/uServer.pas, its
  delivery 65). DoSlice and DoBook open the file and hand fphttpserver a
  TWindowStream on it - no count of sounds, no "one download at a time" (the
  Presto has both: 3 sounds, one whole copy).
- So the limits are the Zero's own. Memory: a thread and a file each, small
  beside its 512 MB. THE WIFI: 2.4 GHz only (notes/kickstarter.md), about 2.5
  MB/s for a real book through bookmanagerd and 3.1 by curl beside the router
  (PicoPanel's spike.md 4) - all readers together. An audiobook plays at 8 - 16
  KB/s: by that alone well over a hundred; in a house the readers share the
  same 2.4 GHz air.
- WHAT WILL BE FELT FIRST is the start: each play reads its book's audio index
  first (6 - 16 MB on the books seen), so readers that start together share the
  2.5 MB/s - the more of them, the longer each waits for its first sound.
  Several whole downloads at once share it too.
- NEVER TRIED: more than one or two readers at once on a Zero. A run as the
  Presto's (three sounds and a copy) with bookmanagerd's log would say.

## 6. bookpanel's screen brought in line with PicoPanel's (the owner 14:08)

"(needs its UI bringing in line with PicoPanel)" - noted, nothing decided.
fpcBookManager's panel is a Display HAT Mini with four buttons (panel/), not a
touch screen: what follows is what PicoPanel's screen shows as of its delivery
113, to be matched where buttons allow. PicoPanel's README.md and its
notes/spike.md 55 - 66 have each screen and why.
- HOME: the name (nick), the time; books on the card; the address and the
  signal; readers paired; WHAT IS PLAYING ON WHICH READER ("<book> / playing on
  <reader>", "copying to <reader>: N of M MB") or "Nothing is playing" / "Last
  played"; one way in to "Settings". Dark while readers are sent anything (see
  PicoPanel's notes/customer-support.md 3).
- SETTINGS: Library (the books by name, a book's page: kind, size, date,
  folder), Paired Readers, Brightness, Screen Blank (1 - 30 min, Never; kept),
  System.
- PAIRED READERS: one list - readers asking to be paired first ("Pair", the
  code the reader shows typed on the panel), then the pairings with when each
  was last seen ("not seen" since a restart); one touched can be ended. How a
  reader is paired, in six lines of the owner's words, or on a "Help" page.
- SYSTEM: About (facts; seven touches turn developer mode on), What's New
  (the latest build's changes; shown by itself after an update: "Updated system
  to PicoPanel v0.0.N"), Licenses (each text scrollable), Device (Details,
  Account, Update, Factory Reset - a ten-second count with Cancel before it
  erases), Send Log (to come).

The owner 14:24, after the Zero's: "How would a Pi 3+ do then. Far more
capable". NOT MEASURED HERE - from the boards' published make-up, beside the one
Pi measured in his house (PicoPanel's spike.md 4: the Pi 5 by curl, wired 117
MB/s, its WiFi 15 - 26): the 3B+ has 1 GB, four 1.4 GHz cores, WiFi on 2.4 AND
5 GHz (802.11ac, one stream - the Pi 5's radio's family) and Ethernet that
shares one USB 2.0 bus with the card reader or a USB drive (some 30 MB/s
between them). On 5 GHz some several times the Zero's 2.5 MB/s is to be
expected, on the wire some ten times; the Pi 5's 15 - 26 on WiFi is the
ceiling for that radio here, the 3B+'s slower bus to it likely below. WIRED
TO THE ROUTER IS THE BIGGER GAIN: each byte then crosses the air once, not
twice (4 above). bookmanagerd sets no limit (above): the readers' own WiFi
would be the limit. To time it as the Zero was: curl, then a real book, by
the router and where it would sit.

The owner 14:47: "how about compute modules? What OS do they use?" - looked up
2026-12-21, nothing tried. The same chips as the boards, so the same Raspberry
Pi OS (Linux): bookmanagerd would be built as for a Pi. Each needs a carrier
board (bought or designed). CM0 (2025): a Zero 2 W as a solder-down module,
512 MB, optional eMMC, 2.4 GHz WiFi only - the Zero's limits, sold in China
(and on EDATEC's own board outside it). CM4: a Pi 4's chip, gigabit Ethernet
on the module, optional dual-band WiFi, eMMC options. CM5: a Pi 5's chip, 2 -
16 GB, eMMC 0 - 64 GB, optional dual-band WiFi with a socket for an outside
antenna, gigabit Ethernet. FOR A PRODUCT: the system on the module's eMMC and
the card left wholly for books - kickstarter.md's question of hiding the boot
partition on the user's card would not arise. Its WiFi in a box: an antenna
outside it.
