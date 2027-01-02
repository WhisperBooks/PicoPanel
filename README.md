# PicoPanel - a BookManager on a Pico

A BookManager in firmware on an RP2350 board with WiFi, a touch screen
and an SD card: the books on the card, served over WiFi to epubunum's
readers, and the server's own screen on the same board. What
[fpcBookManager](https://github.com/WhisperBooks/fpcBookManager)'s
`bookmanagerd` + `bookpanel` do on a Raspberry Pi, without Linux.

**Where it is: the spike's program, grown into the panel's firmware.** It
began as a measurement - how fast a book goes out over the boards' WiFi, with
the screen still, drawing, or off (notes/spike.md; fpcBookManager's
notes/kickstarter.md section 14 is where this began) - and now serves the
card's books, pairs, and has its own screens. Since delivery 104 it is named
for what it is: the folder `PicoPanel/`, the program `PicoPanel.uf2` (they were
`spike/speedtest_c` and `speedtest.uf2`; the older notes and CLAUDE.md's log of
deliveries say so still). The timings are still in it.

| Folder | What it is |
|---|---|
| `PicoPanel/` | THE FIRMWARE, in C on the Pico SDK: the link and the card's books, the WiFi's setup, the panel's screens (home, "Settings", the library, pairing) for the Presto's screen or the ResTouch's under a W board - and the timings it began with. `spike/speedtest_c` until delivery 104. |
| `lib/` | Third-party code, vendored with its licence: `no-OS-FatFS-SD-SDIO-SPI-RPi-Pico` (Carl Kugler's SD driver, without its SDIO half, and ChaN's FatFs - `VENDORED.txt`); `qrcodegen` (Nayuki's QR codes, MIT); `sqlite` (SQLite 3.55.0, public domain - the card's book catalogue, `VENDORED.txt`). |
| `licenses/` | The licenses of everything in the firmware from elsewhere (since delivery 67), WHICH THE PANEL SHOWS since delivery 112 ("Settings" > "System" > "Licenses..."): `index.txt` the list, `README.md` how it was made and what is open. After a change there, `python3 tools/make_licenses.py` makes `PicoPanel/licenses_data.h` anew. NO .uf2 FROM BEFORE DELIVERY 68 IS TO BE GIVEN TO ANYONE: GPL 3 code was in them. |
| `tools/` | `make_splash.py` (the splash's picture); `make_page.py` (the WiFi setup's page, from its .html); `make_font.py` (the screens' letters); `make_licenses.py` (the licenses the panel shows, from `licenses/`); `verify_fill.c` - checks a card filled by the Presto's `/fill` on Windows (notes/spike.md 18; built as `verify_fill.exe`). |
| `notes/` | `spike.md` - the boards, the questions, the order, the results; `toolchain.md` - VS Code's Pico extension, Thonny and the Debug Probe, on Windows; `code-review.md` - the review of build 50 and what delivery 51 fixed; `wifi-network.md` - which WiFi networks, names and passwords the panel takes, and which not. `customer-support.md` - what a panel can be brought back from, and with what: questions and what is known, nothing built (since 2026-12-20). |
| `version.h` | The build number: the delivery that last changed the repository. |
| `whatsnew.h` | What is new in that build, in plain words: the panel shows it after an update and under "System" > "What's New" (since delivery 112). Written anew with every delivery that changes what the panel does. |
| `wifi.cmake.example` | The WiFi for C builds: copied to `wifi.cmake`, which git ignores. |

## The boards

| Board | Chip, memory | Radio | Screen, touch | Card |
|---|---|---|---|---|
| Pimoroni Presto (a whole device) | RP2350B, 8 MB PSRAM, 16 MB flash | RM2 (CYW43439) | 4", 480 x 480, ST7701 fed every frame by the chip; capacitive | yes |
| Pimoroni Pico Plus 2 W on a Waveshare Pico-ResTouch-LCD-3.5 (headers being soldered) | RP2350B, 8 MB PSRAM, 16 MB flash | RM2 (CYW43439) | 3.5", 480 x 320, ILI9488 with its own memory; resistive (XPT2046) | yes - read by SPI, on the LCD's bus (delivery 47) |
| Raspberry Pi Pico 2 WH - GIVEN UP 2026-12-19 (no PSRAM: too little memory; CLAUDE.md) | RP2350A, 520 KB, 4 MB flash | CYW43439 | the ResTouch's, when on it | the ResTouch's |

The same radio on every W board. First numbers (notes/spike.md 4): a
Pico in C sends 1.4 - 1.7 MB/s by the router, about half a Zero 2 W's
3.1 in the same test (2026-12-16); MicroPython a third of a Pico in C.
Neither board's screen costs the sending anything that can be measured.

## The link

The firmware is to speak **the link** of
[epubunum](https://github.com/WhisperBooks/Epubunum) (its
`notes/Link-protocol.md`): to a reader it is a BookManager.
fpcBookManager's `server/` and `common/` (Free Pascal) are the working
reference - its `server/linktest.lpr` test vectors are this firmware's
check that its proofs are the same.

## Building the firmware

The Pico SDK (2.3.1 here) and an Arm toolchain (`arm-none-eabi-gcc`) -
from Raspberry Pi's VS Code extension, or by hand with `PICO_SDK_PATH`
set: **notes/toolchain.md** (Windows: VS Code's Raspberry Pi Pico extension). The WiFi: copy
`wifi.cmake.example` to `wifi.cmake` (git ignores it) and fill it in.

    cd PicoPanel
    cmake -B build -DPICO_BOARD=pimoroni_pico_plus2_w_rp2350     # or pimoroni_presto
    cmake --build build

`build/PicoPanel.uf2`: hold BOOT, plug in, drop it onto the drive.
**The WiFi password is compiled into the .uf2** - never pass one on.

**New firmware over the WiFi** (since delivery 85, notes/spike.md 45), once a
panel runs 85 or later: with `UPDATE_KEY` in `wifi.cmake`, from the folder of
the build,

    curl.exe -T PicoPanel.bin http://IP:8000/update/KEY

(the `.bin`, not the `.uf2`). It is looked at first - whole, and this board's -;
the panel then counts ten seconds down with "Cancel" on its screen (since
delivery 105: cancelled, nothing is written and the firmware that runs goes on;
"Updating" stands there for two seconds after, and nothing stops it then);
then it is written beside the one that runs, the screen dark meanwhile, and started on
trial: it stays once it has been on the network for 15 seconds; until then any
restart is the old one's again. `/update` says what runs; built without
`UPDATE_KEY`, it puts a code on the panel's screen, used in place of KEY. A
`.uf2` over USB works as before.

**On the Presto, do the MicroPython timings and copy its files off
first** - a C build may overwrite its launcher and examples
(notes/toolchain.md 5). The board prints to USB serial (any terminal):
its address, then each timing. Fetched from another computer as with
the MicroPython test:

    curl.exe -o NUL -w "%{size_download} bytes  %{time_total} s  %{speed_download} B/s`n" http://IP:8000/64

(PowerShell: `curl.exe`, not `curl`; notes/toolchain.md 6.)

**On the Presto the screen is on** (since delivery 06): the address is on
it at power-on, and a word after the number sets what the screen does
while it sends - `/64/off` (dark), `/64/still`, `/64/draw` (redrawn all
the time), `/64/half` (240 x 240 doubled). The board's line says which,
how fast it drew and how often the panel was fed (notes/spike.md 7).
The Plus 2 W build drives the ResTouch 3.5's screen the same
way (since delivery 09): `/64/off`, `/64/still`, `/64/draw` - no half
(notes/spike.md 8); `-DPICOPANEL_ROTATE_180=ON` at the configure turns
its picture 180 degrees (since delivery 48). Beside a book being sent
to a reader, a `/N/` test is held gentle (since delivery 49 - it left
lwIP short of memory) and its line says so: not the WiFi's own speed.
A second line says where the time went - how long nothing got through,
and what was sent again -, and `/resend/N` sets how soon lost data is
sent again, for tests, until a restart (since delivery 64, notes/spike.md
31).

**The WiFi from a phone** (since delivery 68, notes/spike.md 32): the
networks the panel knows are in the board's own flash, up to eight, with
the time zone; the strongest seen is joined. When none can be - or at
`/setup` - the panel makes a hotspot of its own and shows a QR code that
joins it; the page that opens on the phone takes the network and its
password. `wifi.cmake`'s network is still built in, the last to be tried.
Switched off and on, a panel in the setup tries its networks first again.
With no phone (since delivery 82, notes/spike.md 44): touch the code on the
panel, choose the network, type its password on the panel's own keyboard.
`/factory-reset` (since delivery 77, notes/spike.md 40) puts a code on the
panel's screen, and `/factory-reset/NNNN` with it makes the panel a new one:
its networks, time zone, id, name, nick and pairings erased, the books kept,
the setup first after. TEN SECONDS ARE COUNTED DOWN ON THE SCREEN, WITH
"CANCEL", before anything is erased (since delivery 105; five and no way to
stop it before). The setup's page has it too, and "Settings" > "System".
`/brightness` (since delivery 87, notes/spike.md 46) says how bright the screen is,
`/brightness/N` sets it, 1 to 100, kept in the panel (the Presto's since 88, 47) -
written to its flash when the screen next rests dark, no reader about (since 98, 99).

**The home screen** (since delivery 98, notes/spike.md 55) is what a panel shows
once it is on the WiFi: its name and the time, its books, its address and
signal, how many readers are paired, WHAT IS PLAYING ON WHICH READER (and who
copies a whole book) - or what was played last - (since delivery 112,
notes/spike.md 65; "who is sent what" before, a reader looking through the
library too; since 119 also a reader that plays a sound it takes by blocks, as
ReaderTizen does - until a minute after the last, notes/spike.md 70; since 120 what a reader says
itself, "paused" too, 71), and a code when one is to be read; one button, "Settings". THE
SCREEN IS DARK WHILE A READER IS SENT ANYTHING - a book, a page, a sound - and
comes back 3 seconds after; it goes dark when it was not touched for as long as
"Screen Blank" in "Settings" says, too (2 minutes until that is set). A touch
lights it (and does nothing else): for that long, or for 20 seconds while a
reader is sent something - and with "Settings" or a page under it open, the 20
seconds count from the last touch whenever it was, so a reader that begins to
fetch does not darken a page being used (since 112). "Screen Blank" at "Never":
never dark, for a reader neither. A code keeps it lit, and a `/N/...` timing
puts its own screen on in the mode asked. `/grab` of a dark screen is refused
and lights it: ask again. `/log` says each time the screen is lit or made dark,
and why - its lines begin "screen:" (since delivery 99, notes/spike.md 56).

**"Settings"** (since delivery 103, notes/spike.md 59) is the panel's menu:
"Library..." lists the card's books by name - drag the list or use its arrows,
touch a book for its page (what it is, its size, its date, its folder);
"Paired Readers..." is pairing, below; minus and plus set the brightness, and
"Screen Blank" - how long the screen stays lit untouched: 1, 2, 5, 10, 30
minutes, or "Never" - (both kept in the panel; written when the screen next
rests dark, or a minute after the last change); "System..." has "About"
(version, name, address, books, time up), "What's New" (below), "Licenses..."
(below), "Device..." and "Send Log", drawn as to come; "Device" has "Details"
(the timings' own screen, lines and graph - a touch there goes back to the home
screen), "Format Card" (since delivery 122: what is in the slot, and "Cancel" or
"Format"; ten seconds with "Cancel", then EVERYTHING on it is erased and it is FAT32,
an exFAT card or a blank one too - not while a reader has a book from it), "Factory Reset" (it says what goes, and asks: "Cancel" or "Reset" - no
code, the panel is in your hand; then ten seconds with "Cancel", as above) and,
to come, "Account" and "Update". (Since delivery 112, notes/spike.md 65: until
then "Details" was in "Settings" and "Device"'s rows in "System".) Developer
mode: touch the About page seven times, anywhere between its title and "Back",
no more than 3 s apart; from the third touch a line counts them down, then
"Developer mode is on" stands there; seven more turn it off (since delivery 106
- the first line alone before, too small a place). Nothing depends on it yet.
"Back"
at each foot.

**Pairing on the panel** (since delivery 100, notes/spike.md 57; one list since
107, 62): "Paired Readers..." in "Settings" lists who is paired, each with the
time its reader last asked for something ("not seen": not since the panel
started - the reader may be off, or not open; "unused" until delivery 113 - to
tell two of one name apart); touch one and "End it" - that reader gets no
books until it is paired again. A READER TO BE PAIRED IS LISTED THERE TOO, FIRST,
with "Pair" at its row's end, while its link panel is open (on the reader:
Menu -> Library -> Private): touch it, and type the code IT shows on the panel's
digits. The page says so itself in six lines (since delivery 111, notes/spike.md
64): under the list while it has no row or one, else behind "Help" at the foot's
right - a page of its own, "Back" returns to the list. A reader that asks for a code itself (an LG TV's) has it on the home
screen as before, now with "Refuse". From a PC, `/readers`, `/pair/N` and
`/code/NNNNNN` work as they did. THE PRESTO IS THE MAIN PANEL, the ResTouch the
backup (the owner 2026-12-20): the screens are drawn for the Presto first.
A reader asked from the panel has 30 seconds to show its code (since 112; 10
before, too few for a Fire Stick).

**Licenses and what is new** (since delivery 112, notes/spike.md 65): "System" >
"Licenses..." lists whose code and letters are in the firmware, from
`licenses/index.txt`; touch one for its own words on a page that scrolls - under
the finger, by its two arrows a screen at a time, and on while an arrow is held.
AFTER AN UPDATE the same kind of page says "Updated system to PicoPanel v..." and
what is new in that build (`whatsnew.h`); "Back" leads to the home screen, whose
box says "Updated to PicoPanel v..." too; "System" > "What's New" has the page
again.

`/touch` (since delivery 80, notes/spike.md 42) tries the touch panel out - the
ResTouch's is calibrated first - with the panel's own keyboard, a phone's
(since 81, 43); `/touch/stop` ends it.

**The card and the link** (the Presto's since deliveries 12 - 15, the
ResTouch boards' since 47): `/64/read` times the card alone, `/64/card`
card and WiFi; and the board is a BookManager to readers (epubunum's
link 2, ports 47820 / 47821), paired from the PC with `/readers`,
`/pair/N`, `/code/NNNNNN` (notes/spike.md 9, 10). Each panel has a name
of its own, `PicoPanel-` and the last four digits of its id, and may be
given a nick the readers show instead: `/nick` shows both, `/nick/TEXT`
sets it (`%20` for a blank), `/nick/` takes it away. Readers ask `/libraries` which library is
in, and name it in `/books`, `/book` and `/slice`: 409 when it is not the
one in the slot, 503 while its list is being read, never "no books" (since
delivery 117). No card is needed to pair or to give a nick. A reader that cannot listen (an LG
TV's) pairs itself: it asks, the code is on the PANEL'S screen and typed
on the reader (since delivery 60, notes/spike.md 27) - and
plays its sound by `/slice` (since delivery 62, notes/spike.md 29: three
listeners at a time, ahead of a book being sent, which crawls while a player
waits - or while a block of a book is sent beside it, since delivery 70, 34; what each sound got is in `/log` - since delivery 69, 33). `/down` makes the panel ignore the readers while it is
tested - the rest of port 8000 goes on -, `/up` or a restart ends it. The
screen always says which panel it is and how many books its card has. A
book is an `.epub`, or since delivery 73 an audiobook by itself, `.m4b`,
`.m4a` or `.mp3` (notes/spike.md 37; a folder of `.mp3` files
is one book on the panel, 69). On the ResTouch the
card shares the LCD's SPI bus (notes/spike.md 20).

**A crash or a hang restarts the board** (since delivery 35): the chip's
watchdog, and a crash handler over the card library's (which locked the
core up); `/log` keeps the lines from before, and its first line after
says why and where (notes/spike.md 16). A reader silent for 30 s is
given up; refusals are logged, with why (since delivery 49). A book asked while another is being
sent waits up to 5 s for the card (since delivery 36), then 503 - the
same while a `/N/read` has the card (since delivery 51). Each core's
stack is 4 KB, core 0's with a limit: a stack overflowing is a crash
too, and `/log` says so (since delivery 51, notes/code-review.md).

**The card comes and goes** (since delivery 39): STREAMING IS THE MAIN
JOB, AND BOOKS GET ON BY COPYING THEM TO THE CARD on a computer (the
owner, 2026-12-17) - a download over WiFi is the fallback. The panel
looks at the slot every 3 s (each second while no card is in use, since 124): a card put in is listed, one it cannot
read is named (exFAT, NTFS, ...) - and one that is exFAT, NTFS, GPT, Linux or
blank has the page "Format Card" come up by itself, once ("Cancel", "Format";
since delivery 123, notes/spike.md 74), over whatever page is on; any other card
put in brings its books up, or the home screen when it has none (since 124, 75) -, and "Format Card" ("Settings", "System...",
"Device...") or `/format` then `/format/NNNN` (a
code on the panel's screen) makes it FAT32 - erasing it (notes/spike.md
17). Each card's books are in its own SQLite catalogue,
`picopanel-books.db`, brought up to date after the card is put in
(notes/spike.md 19); a book left out of it - its path or name too long
- is named in `/log` (since delivery 51). The files the panel writes
are dated once NTP has the time (those it wrote before that, at a
power-on, are dated then - since delivery 57).

**The panel and the card's library are two things** (since delivery 117;
epubunum's `notes/Link-libraries.md`): the panel's id, nick and pairings are in
its flash (`ident.c`), the library's id and name on the card
(`.epubunum-library`, `cardlib.c`). Cards may be swapped between panels, no
reader pairs again. `/library` shows the card's library, `/library/TEXT` names
it, `/library/` takes the name away; `/library-new` gives a card whose library
file is damaged a new id. A card's `picopanel-link.txt` from before is erased.

## The MicroPython test

`spike/speedtest.py` - NOT IN THE REPOSITORY SINCE THE MOVE (it went with the
`spike` folder in 104's commit; `git show a853cda:spike/speedtest.py` has it) -
ran from Thonny, on Pimoroni's MicroPython (the Presto
comes with it; the Plus 2 W takes `pico_plus2-v1.29.0-2-...uf2`, the
Pico 2 W `pico2_w-v1.29.0-2-...uf2`, from `pimoroni-pico`'s releases).
How to run it is at its top. A third of C's speed (notes/spike.md 4).
