# CLAUDE.md - working rules for this repository

Read README.md first, then this file, then notes/spike.md. Keep all three
up to date with every change. The rules follow fpcBookManager's and
epubunum's CLAUDE.md (same owner, same conventions); where this file is
silent, those apply.

## SESSION HANDOVER (written 2026-12-21 15:34 with delivery 115, which is this text and no code)

For a session starting cold: THIS FIRST, then "THE LAST DAY IN ONE PAGE" below
(the 2026-12-20 handover, kept: where it differs, this is right), then Rules and
Deliveries, then the parts of notes/spike.md named. The session of 2026-12-21
made 111 - 115 and wrote this at its end (the owner 15:34: "write session
handover").

GITHUB'S main WAS 110 STILL (e976b1c "Update countdown with cancel") WHEN 115
WAS MADE (fetched 15:34): 111 - 115 are delivered and not pushed, so 115's zip
has ALL of their files and goes onto 110, 111, 112, 113 or 114. `git fetch`
FIRST, ALWAYS; the zip is what differs from origin/main. THIS CLONE holds all of
it uncommitted (`git status`), NEVER A COMMIT OR A PUSH.

THE DAY, DELIVERY BY DELIVERY (each in the log below and notes/spike.md 64 - 66)
- 111: "Paired Readers" - how a reader is paired in HIS SIX LINES ("Open a
  Reader then select... / Menu -> Library -> Private / ..."), under the rows
  with none or one, else "Help" at the foot's right, a page of its own, "Back".
- 112: SEVEN THINGS IN ONE MESSAGE (10:20), one delivery - a reader asked from
  the panel has 30 s to show its code; after an update the page "Updated"
  ("Updated system to PicoPanel v0.0.N" and whatsnew.h's words) and "System" >
  "What's New"; the home screen's box says WHAT PLAYS ON WHICH READER ("<book>
  / playing on <reader>", "copying to ...", "Nothing is playing", "Last
  played") - blocks no longer named; "Screen Blank" in "Settings" (1, 2, 5, 10,
  30 min, Never; kept in flash); "Device" under "System" (Details, Account,
  Update, Factory Reset); "Licenses..." - the fourteen texts, each on a page
  that scrolls (textui.c; licenses_data.h made by tools/make_licenses.py).
  DECIDED FOR HIM AND SAID: "Device" under "System", not beside it; "Never" is
  never (lit for readers too); the home screen keeps 99's dark-at-once; "Last
  played" kept for sounds.
- 113: a pairing not seen since the panel started said "unused" (13:28: "The
  "unused" reader is actually just offline or specifically not open") - "not
  seen" now; "Not seen / Last seen / Seen since ..." before ending one. The
  times are still in memory only.
- 114, NOTES: "Screen Blank has no effect" WAS THE READER RULE (a Fire Stick
  still playing) - his 14:08: "makes sense and there is a good reason for it";
  FOR THE FAQ: notes/customer-support.md 3. The Zero 2 W's limits from
  fpcBookManager's code; PicoPanel's screens listed for bookpanel
  (handoff-fpcBookManager.md 5, 6).
- 115, NOTES: this; the hardware questions of the afternoon (below).
- NEW RULE WITH 112: whatsnew.h WRITTEN ANEW by every delivery that changes what
  the panel does (Rules, VERSIONS); notes alone leave it. After any change in
  licenses/: `python3 tools/make_licenses.py`.

SEEN ON HIS PRESTO TODAY (his logs and pictures; nothing of the ResTouch today)
- 111 updated and kept; a Fire Stick paired from the panel's list (the first ask
  timed out at 10 s - 112's 30 s), ended at the panel, 401, paired again; dark at
  once for a reader; dark 2 min after the last touch (spike.md 65).
- 112 RUNS (copy B, 111 the other); with two pairings "Help" at the foot, the six
  lines gone (13:22 - 13:26; spike.md 66).
- THREE READERS, A SOUND EACH, AT ONCE (Fire Stick, SHIELD, MONSTER) WITH A WHOLE
  COPY TO THE SHIELD AND A READER'S BLOCKS BESIDE THEM (13:33; "it was for a
  photo"): nomem 0, no player waited a second (751 ms), the sound first - a
  sound's index 0.81 MB/s while the copy fell to 0.02; the SHIELD's sound beside
  its own book's copy 0.42; one 503 (a second whole copy - one at a time).
  "Seventh Gate ... sounded great". "3 AT ONCE IS FINE and we're leaving some
  head-room for the Pico": SLICES_MAX STAYS 3 (spike.md 66's end).
- 112's "dark 20 s after the touch" while readers play, on the home screen; Screen
  Blank holds with nothing playing (his word, 14:08).
- NOT HEARD YET: the update's trial and the page "Updated" (112's and 113's own
  coming); "What's New"; "Licenses..." (newlib's 370 screens, an arrow held);
  Screen Blank kept over a restart; "Device"; 113 on a panel at all; the ResTouch
  with 111 - 115. Item 10 of "TO BE HEARD" below has the list.

WHAT IS TO BE MADE NEXT, IN THIS ORDER UNLESS HE SAYS OTHERWISE
0. SINCE THIS WAS WRITTEN (delivery 116, 2026-12-21 evening): THE CHECK ITSELF IS
   MADE - PicoPanel/fatcheck.c, read-only, tried on images, and run on the PC by
   tools/card_check.c; NOT IN THE FIRMWARE YET (notes/spike.md 67). Below, "116"
   is now 117: the page, "Eject Card", the mark made clean.
1. 116: THE CARD'S CHECK AND "EJECT CARD" - as planned in item 1 of "THE LAST DAY"
   below (read-only FAT check, the dirty mark cleared only when nothing is wrong,
   the row only while the mounted card is marked dirty, then the card let go;
   tried on a card image on the PC with faults put in, first on a card he can
   fill again). Its row: "System" was said, "Device" exists since 112 - ask, or
   put it in "Device" and say so. NOTHING OF IT IS WRITTEN.
2. THEMES (one const table of colours; the same #defines in seven files today).
3. "ACCOUNT", "UPDATE", "SEND LOG": his to say what each does.
4. Which of port 8000's endpoints get a row; what developer mode shows.

OPEN, HIS TO SAY (today's; the older ones are in "OPEN" below)
- "Device" beside "System" in "Settings" (six rows then) rather than under it.
- Whether "Never" should still go dark while a reader plays.
- Whether "Last played" is wanted at all; "marked pair" or "Pair" (111).
- A pairing's last call kept on the card by the day, so a restart does not forget
  it and "not seen" can say "20 Dec" (113).

THE AFTERNOON'S QUESTIONS - ANSWERED AS NOTES, NOTHING BUILT ("just asking")
- How many sounds at once: by the WiFi dozens; by memory the cap is 3 by choice -
  six would want some 10 KB more for connections, all the Presto's free heap,
  unless conns go to PSRAM; the START (each index read first) is what slows
  (spike.md 66's end).
- The Pi Zero 2 W: bookmanagerd sets no limit of its own (a thread a connection,
  read at fpcBookManager 1ec56fc); its 2.4 GHz WiFi's ~2.5 MB/s shared is. Faster
  than a Pico (3.13 against 2.00 by curl) by its 4-bit SDIO to the same radio
  family, not its CPU. A Pi 3B+: 5 GHz and Ethernet, NOT MEASURED; wired is the
  bigger gain. Compute modules: the same Raspberry Pi OS; CM0 a Zero 2 W to
  solder (2.4 GHz only), CM4, CM5 (dual band, an outside antenna, eMMC so the
  card holds books only). All in handoff-fpcBookManager.md 5, 6.
- The Pico 2 W with PSRAM added: the memory goes; its 4 MB flash does not take
  update.c's two 3 MB copies (the build refuses) - the Pico Plus 2 W IS that
  board with the parts added.
- A BOARD OF OUR OWN FOR THE KICKSTARTER (spike.md's last lines): the Plus 2 W's
  spec runs this firmware unchanged and the RM2 brings its certification; WIFI 5
  has no radio with a driver for the RP2350 (Elecrow's Pico W5 is dual-band
  802.11n through a second processor - a rewrite of the network side) and would
  give compatibility with 5 GHz-only networks, not much speed, less range through
  walls. AN ANTENNA: NONE CAN BE ATTACHED - the RM2's is on the module, certified
  so; another maker's CYW43439 module with an antenna pin (same driver) and a
  listed antenna, or the RM2 at the case's edge. Worth settling before the
  board's layout. Whether the Presto's radio is an RM2: not looked at.

THE WORKSPACE (not in the repository; goes with it)
- The repository at /home/claude/picopanel; the toolchain and SDK 2.3.1 at
  /home/claude/tc (build-pimoroni_presto, build-pimoroni_pico_plus2_w_rp2350;
  PICO_SDK_PATH=/home/claude/tc/pico-sdk).
- THE BENCHES: /home/claude/bench (pairui.c and canvas.c, 248 checks; pic.c draws
  the list and the end page) and /home/claude/bench2 (home.c, menu.c, pairui.c,
  textui.c, licenses.c, canvas.c - 306 checks; bench_blank.c the owner's Screen
  Blank case, 324; tbench.c textui's lines over every license, 531,329; sbench.c
  store.c's kept time; bbench.c main.c's blank steps cut out). Faults put in, one
  at a time, are in their mut/ folders.
- fpcBookManager read-only at /home/claude/whisperbooks/fpcbookmanager (1ec56fc):
  public, cloned through the proxy; MAKE NO ZIP FOR IT (as for epubunum).
- THE C HEAP: the Presto 11.6 KB, the Plus 2 W 34.7 (112 - 115 alike). The Presto
  .bin 1.23 MB of its 3.

HOW HE WORKED TODAY
- Logs and /grabs with a line or seven things at once; a delivery for each, said
  in his order with what was decided for him.
- From 13:53 questions rather than changes - each answered and written as a note,
  no code ("WHEN HE IS 'JUST ASKING', A NOTE IS WHAT HE WANTS").
- He reads the "SEEN HERE / NOT SEEN" lines: say once what was built and benched,
  and what only a board shows.

THE LAST DAY IN ONE PAGE (2026-12-20, deliveries 98 - 110; THE HANDOVER OF 2026-12-20 23:25, KEPT -
where it differs from the one above, the one above is right)

WHERE THE CODE IS. The firmware is in PicoPanel/ since 104 and is PicoPanel.uf2 /
PicoPanel.bin (the owner 21:06: "The app is in a folder called spike and the code
is speedtest_c - it should be PicoPanel"). Everything written before - this
file's log, notes/spike.md - says spike/speedtest_c and speedtest.uf2 / .bin: THE
SAME FILES (spike.md 60). spike/speedtest.py is gone from GitHub with the spike
folder (his commit 619a2f7; asked whether that was meant, NOT ANSWERED; README
and toolchain.md say where git has it). "NOT product code" still stands at each
file's head: whether it comes off was asked, NOT ANSWERED.
GITHUB'S main WAS 106 (e3d6a59 "About") WHEN LAST FETCHED, 23:20. Delivered and
not yet there: 107, 108, 109, 110 - each zip has all that GitHub lacks, so 110's
goes onto 106, 107, 108 or 109. `git fetch` FIRST, ALWAYS: the zip is what
differs from origin/main.

WHAT THE PANEL SHOWS NOW (the Presto first; all of it drawn for both sizes)
- THE HOME SCREEN (home.c, 98): name, time, books, address and signal, readers,
  WHAT IS PLAYING ON WHICH READER and what was played last (112; who was sent
  what before, blocks too); ONE BUTTON, "Settings" (103). Dark while a reader is
  sent anything, back 3 s after; dark after "Screen Blank"'s time untouched (2
  min unless set); a touch lights it - and with a page open, a reader that
  comes leaves it lit till 20 s after the last touch (112).
- "SETTINGS" (menu.c, 103; AS IT IS SINCE 112): "Library...", "Paired
  Readers...", "Brightness" and "Screen Blank" (each minus, what it is at, plus;
  the second is how long the screen stays lit untouched - 1 to 30 min, "Never";
  both kept in flash), "System...". A row is a line in menu.c's `items`; five
  are shown, and since 112 no page of them has more.
- "LIBRARY" (library.c, 103): the card's books by the name shown (catalog_sorted
  - two SQL questions, every book looked at for each row scrolled), five rows,
  dragged or by two arrows; a book's page (kind, size, date, folder - "root").
- "PAIRED READERS" (pairui.c, 100; ONE LIST since 107): the readers heard that
  are not paired first ("Pair": touched, asked, the code typed on digits), then
  the pairings with when last seen - "not seen": not since the panel started,
  113 (touched: "End it"). HOW A READER IS PAIRED,
  in his six lines (111): under the rows with none or one, else "Help" at the
  foot's right - a page of its own, "Back" to the list.
- "SYSTEM" (as it is since 112): "About" (facts; SEVEN TOUCHES ANYWHERE ON IT
  turn developer mode on, seven more off, a line counts from the third - 106;
  NOTHING IS BEHIND IT YET), "What's New" (whatsnew.h's words under the
  version), "Licenses..." (licenses/index.txt's fourteen, each one's text on a
  page that scrolls - textui.c), "Device...", and "Send Log", ONLY DRAWN, "to
  come". "DEVICE": "Details" (the timings' own screen), "Factory Reset" (asked,
  "Cancel" / "Reset"), and "Account", "Update", to come.
- AFTER AN UPDATE (112): the page "Updated" by itself - "Updated system to
  PicoPanel v0.0.N" and what is new; "Back" to the home screen.
- THE COUNT (count.c, 105, 108): ten seconds with "Cancel" before the factory
  reset erases and before new firmware is written, however asked for; then
  "Updating ... DO NOT PULL THE PLUG." (109) for two seconds, and the dark.

SEEN ON HIS PANELS: 98's home screen and the dark (both, 99); 100's list and
digits (Presto); 103 - 105 built and run ("After refactor (OK)"); the count
before an update, its "Cancel" (nothing written, the link up again) and two
updates after it, across speedtest.bin -> PicoPanel.bin (THE RESTOUCH, 22:09,
"That worked well ... a very clean process"). SAID TO WORK BY NOBODY YET: the
library on a board (how long a row takes; whether the Plus 2 W's SQLite has the
memory - the Presto's has 4 MB), "Factory Reset" from the panel, developer
mode's touches with 106, the one list of 107, 108's and 109's pages on the
Presto, "More", a book's page.

WHAT IS TO BE MADE NEXT, IN THIS ORDER UNLESS HE SAYS OTHERWISE
1. THE CARD'S CHECK AND "EJECT CARD" (the next delivery with code - 113, since
   111 and 112 were what he asked for first; its row goes in "Device" or
   "System" - his to say, "System" was said before "Device" was). HE CHOSE
   (22:17, asked with two questions): CHECK FIRST - a read-only check of the FAT
   (each file's and folder's chain, cross-links, lost clusters, the two FATs
   alike), THE DIRTY MARK MADE CLEAN ONLY WHEN NOTHING IS WRONG - and THE ROW ONLY
   WHILE THE MOUNTED CARD IS MARKED DIRTY (in "System"). Then the card is let go:
   not mounted again until it has been out. NOTHING OF IT IS WRITTEN. What was
   thought out: card.c reads the two markers at each mount and never changes them
   (delivery 44; FAT[1] bits 27 and 26, the boot sector's byte 0x41 bit 0); FatFs
   has no check; the walk needs a bit for each cluster (488 KB for his 128 GB
   card, in PSRAM - update.c's 2 MB room could be lent; a 1 TB card may be more
   than there is: REFUSED THEN, not guessed); the whole FAT read twice is some
   20 - 30 s there, so a page like the count's with progress and "Cancel", the
   link down meanwhile, the catalogue closed; the mark written AFTER f_unmount
   (FatFs's own window must not write an old FAT sector over it), to each copy
   of the FAT and the boot sector; card_watch must leave an ejected card alone
   while it is still in the slot. TO BE TRIED ON A CARD IMAGE ON THE PC, with
   faults put in, before a board - AND FIRST ON A CARD HE CAN FILL AGAIN: it is
   the first raw write the panel makes outside FatFs. Told him so.
2. THE LICENSES ON THE PANEL - MADE, 112 (spike.md 65: the list and the texts
   made at build time by tools/make_licenses.py, const in flash, a page that
   scrolls). As it was planned: (20:58: "this will allow license complicance"): the
   row is there. licenses/ has the texts and index.txt since 67 - 104 KB, 78 of
   them newlib's; its README: the screen is made from index.txt, not from a list
   in code. So: the list made at build time, each text to scroll through; 21:01:
   "Most of this can live in static, long-term, data along with fonts etc" -
   const data in the flash. Nothing written.
3. THEMES (21:00: "We could also have Themes (table driven) as this works well
   in Readers"): the colours are #defines at the head of each screen's file
   (home.c, menu.c, library.c, pairui.c, count.c, wifiui.c, keys.c - the same
   values seven times); one const table, a row a theme. Nothing written.
4. "ACCOUNT", "UPDATE" (new firmware from the website, one day - 20:45), "SEND
   LOG": what each is to do is HIS TO SAY. "Update" will wait in the count.
5. WHICH OF PORT 8000'S ENDPOINTS GET A ROW (20:39; spike.md 59's end lists
   them): the WiFi's setup, the name, the touch's calibration, /format, a
   restart are offered; the timings and /grab behind developer mode. HIS TO SAY,
   with what developer mode shows or hides.

ASKED AND ANSWERED, NOT TO BE BUILT UNLESS HE SAYS: a pulled plug during an update
(recoverable) and a Free Pascal tool that puts firmware back - both in
notes/customer-support.md (new, 22:31: "I'm just looking into things and asking a
question. Make a note"); the ResTouch turned to portrait (22:55 - it can be, 320 x
480, a third layout for nine screens, the details' lines do not fit, the
keyboard's keys 4.9 mm: spike.md 63). WHEN HE IS "JUST ASKING", A NOTE IS WHAT HE
WANTS, NOT A DELIVERY.

HOW HE WORKED TODAY, AND WHAT IT ASKS OF A SESSION
- A line every minute or two, each a change: taken one at a time, each its own
  small delivery, a picture of the Presto's screen with it. He flashes at once
  and says what he sees; "Refresh git (105) and check" - he pushes, the session
  fetches and compares.
- A DELIVERY IS UNPACKED WITH `tar -xmf the.zip` AT THE REPOSITORY'S TOP
  (notes/toolchain.md): a zip gives each file its old time, and ninja does not
  compile what is older than its last build - the ResTouch kept 106 with 107
  unpacked (22:06). `--clean-first` once when it has happened. Told; whether he
  does it now is not known.
- A ZIP CANNOT MOVE OR DELETE: `git mv` on his PC first (104), VS Code closed
  ("Permission denied" was Windows, the folder open).
- HIS UPDATE SCRIPT IS OUTSIDE THE REPOSITORY: it sends PicoPanel.bin now; it
  builds the ResTouch with -DPICOPANEL_ROTATE_180=ON into build-plus2w (never
  built so here - the option touches restouch_screen.c and touch.c alone).
- THE RESTOUCH FIRST FOR WHAT COULD GO WRONG ("I'll try it on ResTouch first"):
  it is the backup; the Presto is the main panel and the one drawn for.
- THE PRESTO'S C HEAP IS 11.7 KB (the Plus 2 W 34.8), from 14.5 at 102: each
  screen's `now` and `shown` cost; the library's rows went to PSRAM for it.
- THIS CLONE: `git reset origin/main` (mixed) after a fetch keeps the work and
  makes the zip's list `git diff --name-only origin/main` plus the untracked;
  every changed file is touched before it is zipped. NEVER A COMMIT OR A PUSH.

HOW IT CAME TO STAND SO, 85 - 103, EACH LINE AS IT WAS WRITTEN THEN (the page above
is what holds now: "Pair" on the home screen, "Pairings...", two lists of readers
are 100's and 103's words for what 103 and 107 changed; 104 - 110 are in this
file's log and notes/spike.md 60 - 63)
- BOTH PANELS TAKE UPDATES OVER THE WIFI (the owner 23:21: "OK, both update"; 23:25:
  86, the number alone new, "gives me a way to verify update with no code changes
  (it did)" - ONE WITH NO CODE IN IT IS WORTH SENDING FOR THAT). They go onto power
  supplies (23:28), off the PC's USB: what they print is had by /log. FROM NOW ON A
  DELIVERY NEEDS NO USB CABLE: he builds and runs his script.
- GITHUB'S HEAD (a45043b "Brightness fixed", 2026-12-20 00:44) IS DELIVERY 89, file
  for file (looked 12:46): 90 was made on it.
- 83, 84 and 86 are notes only; 84 the Pico 2 W given up; 85 the update; 87 (this)
  the brightness, the USB left properly, and this handover.
- 88: THE PRESTO'S BRIGHTNESS DID NOTHING IN 87 (the owner 23:44: "/brightness/NNN
  doesn't work" - curl said "brightness 30 of 100", the screen was as before, at 30,
  10 and 1); THE RESTOUCH'S DOES (00:00: "ResTouch works"). The Presto's backlight
  wants a slow PWM: 114 Hz now, not Pimoroni's 24 kHz (spike.md 47). IT DIMS (00:20).
- 89: BOTH BACKLIGHTS ARE DARK BELOW A SHORTEST PULSE (the owner 00:32, the first N
  that showed a picture: "Presto = 3, ResTouch = 24"). The percents count up from
  just over it now, so that 1 is a dim picture on both (spike.md 48). On both
  panels (their logs, 13:01 and 13:15); of 1, 30 and a flicker nothing said yet.
- 90: THE PRESTO'S TOUCH IS SEEN, by finger: 52 of 53 keys right (13:01; 13:16:
  "Presto seemed fine with finger"). THE RESTOUCH COULD NOT BE CALIBRATED (13:15):
  the fifth cross was judged by the last reading, which foils give wrong as they
  part - the corner, twice. By the middle of its readings now; the last three
  readings of a touch are held back from the keys too; a pause between crosses
  (spike.md 49). SEEN ON THE RESTOUCH 13:28: calibrated at the first try, 52 of 52
  keys right; one reading of nonsense as the foils part, the last.
- 91, NOTES ONLY: that, and for the reader's session notes/handoff-epubunum.md 15 -
  THE SHIELD'S ASK TO PAIR DID NOT REACH THE PANEL (13:48: "nothing shown in the log
  when Shield tries to pair first"), its box asked for digits all the same; asked
  from the panel (/pair/1) the reader's box names the panel, not its nick. Both
  the reader's to mend. HE 13:48: "reader asking to pair with ResTouch is the
  correct way to do things". THE FIRST OF THOSE WAS WRONG (the ask had come, 13:37:03
  in /log; a second one was not logged): put right in 92's handoff. THE READER'S
  SESSION HAD NOT READ 15 (its notes/picopanel.md, 14:14); pairing works since its
  zip 822 (14:21: "pairing is good now").
- 92: A BOOK OF SOUND "REALLY slow to start" (14:21), and 14:22: "PICOPANEL IS
  STREAMINGFIRST - it should at least stream fairly well". 78 s to the sound: 39 the
  reader's before it asked (handoff-epubunum.md 16), 38 for a 16 MB index at 0.28 -
  0.63 MB/s beside blocks. Blocks beside a waiting sound have two segments now,
  not four (spike.md 50).
- 93: THE SOUND ALONE WAS HALF A BOOK'S SPEED (0.43 - 0.64 MB/s; the whole book 1.4
  the same minute: the log of 14:38). Its bytes were read from the card two or
  three segments at a time, 739 card commands a MB; in whole 8 KB pieces now, 160
  (spike.md 51). HE 14:40: "yes but if reader goes to library stop - this was an
  issue before" - nothing is read before it is asked for. Counted on the PC with
  the real FatFs; NOT SEEN ON A PANEL, and what it gives there is reckoned only.
  SEEN 15:03, THE PRESTO: IT GAVE NOTHING - the sound alone 0.63 - 0.67 MB/s, as
  before. The reckoning was wrong. It stops with the return to the library.
- 94: THE SECOND GUESS, AND MEASURED THIS TIME: core 0 reads a sound's card between
  the sendings (a book's is read by core 1 meanwhile) - half a second a MB. Now
  the next pieces are read while the last are on the way (spike.md 52), which may
  give little; A LINE AFTER A SOUND'S "over" ("its card: ...") SAYS WHERE ITS TIME
  WENT - ASK FOR IT. The reader's zip 823 works (four blocks, no other book while
  a sound is waited for): from the key to the sound 24.5 s, 16.8 the index.
- 95, NOTES ONLY (he 15:15: "now"): handoff-epubunum.md 17 - the panel's word on what
  epubunum's notes/picopanel.md (3a614d0, read at his word 15:12) leave open: the
  sound's index kept on the device by its (b), the reader for the index and the
  panel's /slice for the sound, not (a); the sound asked early: nothing against;
  `&nick=`: not needed. HIS TO CHOOSE STILL. EPUBUNUM'S REPOSITORY IS PUBLIC AND
  CAN BE READ FROM A SESSION: github.com/WhisperBooks/Epubunum.
- 96 (he 15:32, no log of 94 yet: "continue"): A SOUND'S CARD IS READ BY CORE 1, as
  the stream's - core 0 asks for the next piece and only sends (spike.md 53). Two
  cores on card.c's pieces: tried on the PC with threads under the race checker,
  NOT ON A PANEL. 94's core 0 reading ahead is gone with it; 94's line in /log
  stays and says "by core 1" and "by core 0 at the asking".
  SEEN 16:02, THE PRESTO: A SOUND AT 0.80 - 0.88 MB/s (0.63 - 0.67 before); the
  screen and the graph as they were; nomem 0. Its line: core 0 still read three
  pieces of five; 13.5 of 14 segments on the way; nothing else short.
- 97: CORE 1 ASKED FOR THE NEXT PIECE AS THE BYTES ARE GIVEN OUT, not once a round;
  sixteen segments of a sound on the way (14) - spike.md 54.
  SEEN ON BOTH, 16:17 - 16:27: A SOUND AT A BOOK'S SPEED - the Presto 1.12 - 1.13
  MB/s, the ResTouch 1.16 - 1.30; core 1 reads nineteen pieces of twenty; nomem 0;
  "Stable screen". THE STREAMING'S SPEED IS DONE: what is left of the wait for a
  sound is its index, 6 - 16 MB every play - the reader's to keep (handoff 16, 17).
- THE OWNER 16:09, FOR THE SCREENS: "when listening it's fine to turn off the
  screen. Should only really need to watch for touch. Most of the time nobody will
  look at the screen anyway." 16:30, to "plain facts, dark while a sound plays?":
  "Yes, we'll see how it looks. The screen can blank when CPU needed. When reader
  stops requesting bring it back for now - although we'll also time-out to no
  screen as well. The only thing that really needs watching is touch (which will
  put screen back on)".
- 98: THE HOME SCREEN (home.c; spike.md 55) - name, time, books, WiFi, readers
  paired, who is sent what or what was sent last, a code large; minus and plus
  for the brightness; "Details" is the spike's own screen (a timing puts it on by
  itself). THE SCREEN DARK WHILE A READER IS SENT ANYTHING, back 3 s after, dark
  after two minutes untouched; a touch lights it and does nothing else. Its rules
  run on the PC in made-up time, its pictures looked at; main.c's part RUN
  NOWHERE; NOT SEEN ON A PANEL.
- 98 ON BOTH, 18:05 (spike.md 56): the home screen is there, the brightness's
  buttons work, the screen goes dark for a reader and a touch lights it. HIS FOUR
  LINES: "Presto Details button switched to text, ResTouch doesn't. ResTouch
  screen blanks, Presto appears to take a lot longer. ResTouch does not De-Sleep
  screen, Presto does. /grab wakes the screen". The Presto's sound as 97's; THE
  RESTOUCH'S BLOCKS AND SOUND SLOWER (0.66 - 0.90, 0.94 - 1.10 MB/s).
  THE THREE FAULTS COULD NOT BE EXPLAINED FROM THE LOGS OR THE CODE - 98 logged
  nothing of the screen.
- 99: THE LOG SAYS WHY THE SCREEN IS LIT OR DARK ("screen: ..."); THE RESTOUCH'S
  TOUCH TAKES NO READING WITHOUT PRESSURE FOR A TOUCH (it did, whenever its line
  said "touched" - falsely too) and asks the foils only after three looks; dark at
  once when a reader comes; "Details" not left in its first 0.6 s; the brightness
  written when the screen rests; readers' names whole. NOT SEEN ON A PANEL.
  SEEN ON BOTH, 18:59: "went dark instantly, played, went bright (2s)"; the names
  whole; the Presto's speed as 97's. The ResTouch's sound 1.0 MB/s - HE, 19:11:
  "ResTouch has consistently been slower than Presto" - NOT CHASED.
- THE PRESTO IS THE MAIN PANEL, THE RESTOUCH THE BACKUP (he, 19:12: "Presto is also
  a far nicer design and has capacative touch so I'm going with that as the main
  device and ResTouch as the backup"). SCREENS ARE DRAWN FOR THE PRESTO'S 240 x 240
  FIRST; the ResTouch is built, and looked at on the PC, with every delivery.
- 100: PAIRING ON THE PANEL (pairui.c; spike.md 57) - "Pair" on the home screen:
  the readers heard, one touched, the code IT shows typed on digits; "Paired": who
  is, and ending one; "Refuse" under a reader's own code (6a). Its flows run on
  the PC with the link's part made up; LINK.C'S FOUR NEW CALLS RUN NOWHERE; NOT
  SEEN ON A PANEL.
- 100 SEEN ON BOTH, 19:39, as far as "Paired readers": the Presto lists the SHIELD
  twice, the ResTouch MONSTER twice - "Multiple pairings?" TWO IDS OF ONE NAME:
  a pairing is kept by the reader's id (spike.md 58; the reader's side asked in
  handoff-epubunum.md 19).
- 101: each pairing's row says when it was last used ("18:58", "unused"), the
  question before ending one the beginning of its id. NOT SEEN ON A PANEL.
- 20:09: THE DIGITS SEEN ON THE PRESTO (the SHIELD asked from the panel, its code
  to be typed). "Make the Backspace key look like a Backspace Key - the one on
  /touch looks a lot better": 102 - the keyboard's own sign on it.
  HE LOOKS AT HOW IT LOOKS: what the keyboard (keys.c) has is the measure.
- 20:35 - 20:56: "The screen is getting too cramped" - 103: THE HOME SCREEN HAS ONE
  BUTTON, "Settings"; in it "Library..." (the card's books by name, scrolling; a
  book's page), "Pairings...", the brightness, "Details", "System..." ("About",
  "Factory Reset"; "Licenses", "Account", "Update", "Send Log" shown as to come;
  "More" where a page has over five). Developer
  mode: seven touches on About's first line, seven more off - nothing behind it
  yet. "There will be more menu items ... we'll be altering it as we go": a row
  is a line in menu.c's `items` (spike.md 59, with the endpoints listed for which
  of them want a row). NOT SEEN ON A PANEL.
- 20:58 "Did I mention Licenses should also be in System - this will allow license
  complicance": THE NEXT DELIVERY (104) - licenses/ (since 67) shown on the panel,
  the list made from index.txt at build time. 21:00 "We could also have Themes
  (table driven) as this works well in Readers": after it; the colours are
  #defines in six files now (spike.md 59's end).
- HE 16:33: "What if multiple readers are playing different books?" - three sounds
  at most, two that start together share (core 1 reads ahead for one), the copies
  of whole books one after another: BY THE CODE, NEVER RUN (spike.md 54's end).
- A panel today: an SD card of books (.epub, .m4b, .m4a, .mp3) served to
  epubunum's readers over WiFi, streamed and copied; its WiFi set from a phone,
  or on its own screen; /factory-reset. The spike's program grown: PicoPanel/
  since 104 (spike/speedtest_c before). Its files still say "NOT product code":
  the owner has not said otherwise.

| Seen on the owner's panels | Build | spike.md |
|---|---|---|
| Both play an audio-only .m4b; "nomem" 0 with a copy and a /grab | 75 | 38 |
| /factory-reset, the code to the restart; the 9 books listed again | 77 | 40 |
| The reader stops its copy, and lets its player go, on the way back | 75 | 38 |
| New firmware over the WiFi, on both - his word, no log of it seen | 85 | 45 |
| /brightness/N on the ResTouch ("ResTouch works"): dark below 24 | 87 | 46 |
| /brightness/N on the Presto: it dims; dark at 1 and 2 | 88 | 47 |
| /brightness/70 set and kept, the Presto (/log) | 89 | 48 |
| The update kept the network, on both (/log: "1 networks kept") | 89 | 45 |
| Touch and the keyboard on the Presto, by finger: 52 of 53 right | 89 | 49 |
| The ResTouch calibrated, its keys 52 of 52; the update's trial in a log | 90 | 49 |
| A reader pairs itself (6a) from the SHIELD; a sound's index at 0.63, not near 1 | 90 | 50 |
| A sound alone, nothing beside it: 0.63 - 0.67 MB/s; it stops with the library | 93 | 51, 52 |
| A sound's card read by core 1: 0.80 - 0.88 MB/s; screen, graph, nomem as before | 96 | 53 |
| A sound at a book's speed, both: the Presto 1.12, the ResTouch 1.16 - 1.30 MB/s | 97 | 54 |
| The home screen on both; minus and plus; dark for a reader, a touch lights it | 98 | 56 |
| Dark the second a reader comes, back 3 s after it has gone, on both; names whole | 99 | 56 |

| MADE, ON BOTH PANELS, NOTHING HEARD OF IT YET | Build | spike.md |
|---|---|---|
| Pairing on the panel: a reader asked, its code typed; one ended; "Refuse" | 100 | 57 |
| A pairing's row with its last use; the dead one of two ended | 101 | 58 |
| "Details" on the ResTouch; a touch on a dark panel | 99 | 56 |
| Two readers playing two books, begun together | 97 | 54 |
| An Android phone told "Sign in to network", not given the second code | 78 | 41 |
| The ResTouch touched while a book is sent; a pen on the Presto | 80 | 42 |
| The WiFi chosen and typed on the panel: /setup, the code touched | 82 | 44 |
| /brightness/1 a dim picture on both; 30 alike on both; a flicker, a hum (Presto) | 89 | 48 |
| Windows still knowing a panel on its USB after many restarts | 87 | 46 |
| The ResTouch: an update's ten seconds, "Cancel" - not written; then two updates | 107, 108 | 61 |

TOUCH AND THE KEYBOARD ARE SEEN ON BOTH PANELS (49): the home screen (98) is, and the
pairing can be, built on them. Not seen: the WiFi's own screens (82, /setup), the ResTouch
touched while a book is sent, a pen on the Presto.

THE UPDATE, IN SHORT (update.c, update.h; spike.md 45)
- `curl.exe -T PicoPanel.bin http://ADDRESS:8000/update/KEY` (speedtest.bin until
  104), KEY being UPDATE_KEY
  in his wifi.cmake; `/update` says what runs. His script, kept outside the
  repository, one a board, sends it and asks /update until the trial is over
  (23:06; put to him with the key read from wifi.cmake).
- THE KEY IS A SECRET like the others: never asked for, never printed, not in a note.
- Two copies in flash, A and B; the new one on trial, kept after 15 s on the
  network; else the old one is started again and says so.
- FOR GOOD, now that both boards have the table: the places of the copies in
  update.c and tools/partitions.json DO NOT CHANGE (3 MB each; the firmware has
  1.07), the image's mark (mark_t) and the version in its header stay as they are -
  the firmware on the board looks for them in the one sent. NO FIRMWARE FROM BEFORE
  85 ON THESE BOARDS: it crashes at each start; 85 or later over USB mends it.
- A DELIVERY THAT BREAKS THE START OR THE WIFI IS TO UNDO ITSELF - seen with the
  chip's boot ROM in an emulator, not yet on a panel. One that breaks
  /update itself, or crashes later than the 15 s, is not: then USB. Whatever
  touches main.c's on_recv, start_answer or trial_step is tried with curl first.
- NOT HEARD: whether the networks were kept (a panel that came back on the network
  has them, or wifi.cmake's), how long the screen was dark, a trial that failed.
- HE ASKED (22:27) whether it wears the device: the flash is good for some 100,000
  erasures a block by its kind's data sheets, an update is one - told so.

TO BE HEARD FROM HIS PANELS (what to make is "THE LAST DAY IN ONE PAGE", above).
THE SOUND IS AT A BOOK'S SPEED (97), THE HOME SCREEN AND THE DARK ARE SEEN (98,
99), THE COUNT AND THE UPDATE ACROSS THE NAMES ARE SEEN (the ResTouch, 22:09).
1. 109, 108 ON THE PRESTO: the count before an update, "Updating", the capitals.
2. 107, "Paired Readers": his Pixel's row with its time; a reader not paired,
   its link panel opened - its row within half a second, touched, the code
   typed, "Paired with ..."; one ended, and what the reader does then (401 "not
   paired": handoff-epubunum.md 18); an LG TV's code with "Refuse". link.c's
   calls of 100 have a log only from the Presto's list and digits.
3. 106: About touched seven times - "N more", then "Developer mode is on"; if
   not, his /log's "settings: About touched" lines, or their absence.
4. 105: "Settings" > "System" > "Factory Reset" > "Reset" > the count > "Cancel":
   "System" stands again. One let run, on the ResTouch.
5. 103: the library with his books - how long a row takes to scroll, the order
   of the names, a book's page; on the ResTouch whether it lists at all (SQLite's
   memory there). "More" in "System".
6. 101: of two pairings of one name one has a time, one "unused" - that one
   ended, the reader goes on. Why a reader has two ids: its session's (handoff
   19).
7. STILL NOT TRIED: "Details" on the ResTouch, a touch on a dark panel (99 - its
   "screen:" lines say what happened).
8. TWO READERS, TWO BOOKS, BEGUN TOGETHER (his 16:33): never run. Both logs'
   "after ..." lines; if the shared start is too slow, core 1's reading ahead is
   for one sound only (sound_ahead) - that is where to look.
   SEEN 2026-12-21 13:33, THE PRESTO (a picture, then its /log; spike.md 66's
   end; "it was for a photo" - not a listening test): THREE READERS WITH A
   SOUND EACH (a Fire Stick, the SHIELD, MONSTER), A WHOLE BOOK COPIED TO THE
   SHIELD BESIDE THEM AND A READER'S BLOCKS OF FOUR MORE. Nomem 0; no player
   waited a second (751 ms the longest); a sound's index beside all that 0.81
   MB/s (1.12 alone), the copy and the blocks at 0.02 meanwhile - the sound
   first, as meant; THE SHIELD'S SOUND BESIDE ITS OWN BOOK'S COPY 0.42 MB/s
   (core 0's card reads 35 ms each behind the copy's). ONE 503: MONSTER's whole
   copy of another book, held 5 s - one copy at a time, the reader's to try
   again. NOT IN IT: the Fire Stick's lines; two indexes asked in the same
   seconds; from a key to the sound. 112's "20 s after the touch" seen on the
   home screen.
9. 111, "Paired Readers": his six lines under one row (his Pixel's); a second
   row - the lines gone, "Help" at the foot's right; its page, "Back" to the
   list; whether "above" and "on the list" read as he meant. (111 ran on the
   Presto 10:00 - 10:07 and paired a Fire Stick; of these nothing was said.)
10. 112: a Fire Stick asked from the panel - its code within the 30 s, "Asking"
   and its second line meanwhile; "Screen Blank" set, kept over a restart
   ("settings: ... kept" in /log, a blink a minute after the last change when
   the screen is lit); "Never" while a book plays; a page open as a reader
   begins to fetch - lit, dark 20 s after the last touch ("screen: dark - a
   reader is sent something, 20 s after the touch"); the home screen touched
   while a book plays - "<book> / playing on <reader>", and "Last played" after;
   "System" > "Licenses..." - a short one and newlib's, an arrow held, the
   finger; AND FIRST OF ALL, as 112 itself comes over the WiFi: some 15 s after
   it has joined, "update: build 112 works - it stays", the page "Updated" with
   "Updated system to PicoPanel v0.0.112" and what is new, "Back" to the home
   screen and its box's "Updated to PicoPanel v0.0.112".
The three times are home.h's #defines (two minutes, 20 s, 3 s).

TWO BOARDS: THE PRESTO AND THE PLUS 2 W. The owner 22:02: "OK, scrap pico2w" -
told that it has no PSRAM, so that SQLite's 65 KB are in its 520 KB of SRAM with all
else, and 6.2 KB of C heap were left in 82. It is not built, not tested and not
reckoned with any more. Its code is still there, unbuilt (SQL_PSRAM 0, CARD_SLOTS
3, CONNS_MAX 4, the small found bitmap): out when a file is worked on anyway, not
for its own sake. Notes older than this that weigh its memory no longer bind.
THE C HEAP THAT IS LEFT (__HeapLimit less end, from the .elf), 112: THE PRESTO 11.6
KB, the Plus 2 W 34.7 (the text page's `now` and `shown`; the licenses' 103 KB
are const, in flash - the .bin is 1.23 MB of its 3). 110 and 111: THE PRESTO 11.7
KB, the Plus 2 W 34.8 (103: 12.2 and 35.3 - the menu, the library; 107: the one
list's four more rows). 100: the Presto 14.5 KB, the Plus 2 W 37.6 (85: 17.4 and 40.6; 97: the Presto 17.0 - the home screen's
facts, kept twice, are 1.3, the pairing page's 1.1; A NEW SCREEN'S `now` AND
`shown` ARE WHAT COSTS - the Presto is the main panel and the one with less); the setup's hotspot takes 4.1 (portal_t), each sound or
block beside the stream 0.6. The Presto is the one to watch now; what is large and
not for DMA can go to its PSRAM.
THE PSRAM, 8 MB on both: SQLite 4 (set aside; what it really uses was never
measured), the update's image 2, the found books' bits 1/8; 1.9 MB free. The 2 MB
are used only while an update comes in: a screen's pictures could have them too.
THE FLASH, 16 MB: spike.md 45 has the table; 6 MB past the copies are free.

TOUCH AND SCREENS, HOW THEY ARE MADE
- touch.c reads the chip (touch_poll often; touch_at: pixels). aim.c calibrates.
  keys.c is the keyboard. wifiui.c is the pattern for a new screen: a state
  `now`, a copy `shown` that CORE 1 DRAWS FROM, changed only while screen_ready();
  screen_paint(paint, y0, y1) for the rows that changed; a button counts when let
  go on it; the touch that opened a screen does nothing on it (armed).
- home.c (98) IS THE HOME SCREEN AND WHAT TURNS THE SCREEN OFF AND ON: the main loop
  calls home_step each time round (not during the touch test), fills its facts 4
  times a second (home_fill) and does what it asks. show_status and post_status
  DRAW ONLY WHILE "Details" IS ON AND LIT (home_details); show_status lights the
  screen (home_wake). WHAT TAKES THE SCREEN ITSELF (screen_show, a splash) ENDS
  WITH show_status OR home_redraw, or the home screen does not come back. WHAT
  STOPS THE MAIN LOOP FOR LONG says so on the spike's screen first
  (home_to_details: a timing, the format) - the home screen is drawn by the loop.
- pairui.c (100) IS A PAGE UNDER home.c: home_step calls pairui_step while it is on
  and lit, and still turns the screen off and on. A NEW PAGE GOES THE SAME WAY -
  open, redraw, step (false: left), close (what was typed wiped).
- canvas.c draws: screen_round, screen_label and Roboto at 12, 16, 24, 36
  (tools/make_font.py). The Presto's picture is 240 x 240, the ResTouch's 480 x
  320: every measure twice, `big` - but only a third higher: home.c's layout().
- WHAT IS TYPED IS NEVER LOGGED, and wiped at the end. Only /touch logs keys, of
  lines it gives itself.

LEARNED THE HARD WAY, 67 - 85
- NOTHING ASKS THE RADIO (cyw43_...) INSIDE LWIP'S CALLBACKS or from the screen's
  code: the driver hands packets on meanwhile, 17 calls deep, and the stack of 4
  KB overflows (34).
- lwIP's heap is 48 KB: a book's 16 segments and a sound's 14 fill it. Ask
  lwip_stats.mem before reading the card for a write (38).
- WHAT IS READ OF THE FLASH BESIDE THE PROGRAM ITSELF is read at XIP_NOCACHE_NOALLOC_
  NOTRANSLATE_BASE: at XIP_BASE there is the running copy's 3 MB and no more (45).
- THE FLASH IS WRITTEN WITH THE SCREEN DARK (store.h), and image_t in store.c DOES
  NOT CHANGE: another layout loses every kept network. New things go behind it, as
  the calibration did (42).
- WHAT IS KEPT WITHOUT A NETWORK BESIDE IT (calibration, brightness) carries "alone",
  else a panel on wifi.cmake's network starts into the setup (store_emptied; 46).
- SINCE 117 NOTHING OF THE PANEL'S IS ON THE CARD (ident.c, cardlib.c): what is
  said below of picopanel-link.txt was so until then; it is erased where met.
- picopanel-link.txt HAS A .new BESIDE IT after a write cut short, and it is read:
  whatever deletes one deletes both, the .new first (40).
- A hotspot has no internet: Android keeps mobile data for its browser (41). An
  iPad opens no page by itself (36).
- scratch registers are lost with the power: what is to outlast the plug is kept
  in the flash (store_emptied).
- A MAKER'S OWN DRIVER IS NOT PROOF THAT A THING WORKS: Pimoroni's backlight curve,
  copied in 87, does next to nothing on a Presto - theirs neither, by their forum.
  Its AP3031 dims by PWM under 1 kHz (47). Look for what owners say before copying.
- A BACKLIGHT HAS A SHORTEST PULSE THAT LIGHTS IT (the Presto's some 93 us, the
  ResTouch's some 65): asked of the panel, not reckoned - 87 and 88 began at a
  hundredth of the time, dark on both (48).
- FOILS GIVE A WRONG PLACE AS THEY PART, AND GIVE IT STEADILY: the last reading of
  a touch is not where it was - the middle of its readings is (49). A made-up
  panel that lets go cleanly proves nothing of that: 80's did.

THE READER (epubunum; another session works on it - MAKE NO ZIP FOR IT)
- notes/handoff-epubunum.md 10 - 14 are for it and not in its repository when last
  looked (4df68b1, 22:49: zip 820, "Forget everything"; its notes/picopanel.md ends
  at 9). THE ONE THAT MATTERS, 13: with nothing paired, a house with a
  panel alone cannot pair the Delphi reader. 14: pairing thought through again - a
  proposal; that the library shows the code and the reader types it had his
  "Yeah" (18:21).
- THE LINK SITE: "probably a premium option" (18:21). The panel needs none of it.
- The SHIELD forgot everything at 17:30 (reader 0.0.820); then paired with the
  pi5 (18:18). With the Presto: not heard.

THE PANELS, as last known (2026-12-20)
- The Presto, http://192.168.1.120:8000 ($p): the main panel. Builds 103 - 106
  run on it at least (his pictures, 21:46, are 106's); a Google Pixel 10a paired,
  used 20:24; the SHIELD's two pairings of 19:39 may be there still. 9 books.
- The ResTouch (the Plus 2 W under the Waveshare 3.5), http://192.168.1.66:8000
  ($r): the backup, built with the picture turned 180. Its log of 22:14: build
  107 from copy B, the other copy 106; PicoPanel-08ea, nick "ResTouch", 8 books,
  3 pairings, the touch calibrated, the time zone GMT0BST; then updated twice
  (108, 109 - which is on it now was not said). ITS CARD IS MARKED DIRTY (FAT[1]
  0x7fffffff, boot sector flags 0x01): 122 GB, FAT32 - the card the check and
  "Eject Card" are asked for.
- Both take updates over the WiFi and are off the PC's USB: /log is how they are
  read.

OPEN, HIS TO SAY
- 2026-12-20: was spike/speedtest.py meant to go; does "NOT product code" come off
  the files' heads; what developer mode hides or shows; which endpoints get a
  row; what "Account" and "Send Log" do; a softer word than "DO NOT PULL THE
  PLUG." (the plug pulled loses the update, not the panel - offered).
- The id, name and pairings: with the card or in the flash? ANSWERED 2026-12-24:
  in the flash, the card a library of its own (delivery 117).
- The PC's test programs (below) into tools/bench? Offered, not answered.
- For the product: updates signed, and fetched from the internet or taken off the
  card; nothing of it made (45's end).
- wifi.txt on the card as another way in: offered (79), not answered.
- A panel to be given away wants a build without
  wifi.cmake's network (40).
- WPA3 alone, 64-digit keys, names in other letters: notes/wifi-network.md.

THE DAY'S BENCHES (2026-12-20; not in the repository, written again by whoever goes
on): home.c, pairui.c, menu.c, library.c and canvas.c with a made-up screen,
touch, clock, link and catalogue - a step each millisecond of made-up time, the
screens written out as pictures and looked at; menu.c and count.c each alone
(their statics looked at: developer mode's 19 cases, the count's 24); pairui.c
alone (what is typed is wiped); catalog.c's two SQL questions cut out by a script
and asked of the PC's SQLite against an independent sort. Faults were put into
the new code one at a time to see the bench fail. The firmware: two build
folders, -DWIFI_SSID=test -DWIFI_PASSWORD=testtest, every .c touched before the
last build of a delivery, the output read for "warning".

THE BENCHES ARE NOT IN THE REPOSITORY and go with the workspace. All run the
firmware's own files on the PC over made-up hardware:
- the setup: setup.c, portal.c, store.c, factory.c and the touch files with lwIP
  over a TAP device, a made-up radio and clock, the page in Chromium, the finger
  from a file;
- the link: link.c the same way, a reader in Python, the radio's speed and delay
  set, MEM_SIZE made smaller to find what starves;
- the keyboard and the calibration: touch.c, aim.c, keys.c, touchtest.c over
  made-up chips with noise, the screens written out as pictures AND LOOKED AT;
- the update: update.c over a made-up flash, and the chip's own boot ROM
  (github.com/raspberrypi/pico-bootrom-rp2350, tags A2 and A4, built with
  -DUSE_64K_BOOTROM=1 -DPICO_REAL_LAYOUT=0 it prints what it decides) in Unicorn;
- card.c's text files: the real FatFs on an image in memory, the power cut at
  each write.
They found faults that reading did not. Write them again for what is changed. The
stack: CFLAGS=-fstack-usage at the first cmake, the deepest path added up from the
.su files and the .elf's calls; main's worst is 3.9 KB of 4 (85).

## What this is

PicoPanel: a BookManager in firmware on an RP2350 board - the books on
an SD card, served over WiFi by epubunum's link, with the server's own
screen and touch on the same board. fpcBookManager (Free Pascal,
bookmanagerd + bookpanel on a Raspberry Pi) is the working reference
for everything a reader sees; epubunum's notes/Link-protocol.md is the
link's own text.

THE SPIKE FIRST (notes/spike.md): measure before building. Nothing of
the product exists yet.

## Rules

- LANGUAGES (the owner 2026-12-15 14:09): C/C++ on Raspberry Pi's Pico
  SDK for the firmware; MicroPython for throwaway measurements only
  (spike/*.py) - never product code in Python. The spike's C is C11.
  DECIDED (the owner 2026-12-17 16:09): "Either C or C++ is fine, I
  suspect some things will want C++ though anyway towards the end" -
  C11 goes on; C++17 written plainly where something wants it, without
  asking again.
- The Pico SDK is the floor: 2.3.1 is what was built here. Libraries
  only from the SDK (cyw43-driver, lwIP, mbedTLS, TinyUSB, btstack) or
  named in notes with why (a PIO SDIO driver, Pimoroni's Presto drivers)
  - nothing else brought in silently. SQLite 3.55.0 (lib/sqlite,
  VENDORED.txt; public domain) since delivery 46 - the card's catalogue
  (the owner 2026-12-17 16:12 - 16:14; notes/spike.md 19). In the spike so far: Pimoroni's
  ST7701 driver written again in C (presto_screen.c, MIT - their notice
  kept in it and in presto_st7701.pio), Daniel Hepper's font8x8
  (public domain) - notes/spike.md 7; and the ResTouch's setup values
  and command format from Waveshare's demo (LCD_Driver.c), not their
  code - notes/spike.md 8; and Carl Kugler's no-OS-FatFS-SD-SDIO-SPI-
  RPi-Pico with ChaN's FatFs, VENDORED in lib/ (VENDORED.txt: tag,
  commit, what was taken) - notes/spike.md 9. Vendored code is not held
  to this file's rules (ASCII, comments) and is built with the SDK's
  flags; FatFs's settings are ours (PicoPanel/ffconf.h). ITS
  crash.c TAKES THE HARDFAULT VECTOR and ends in a breakpoint - a
  locked-up core with no debugger; main.c puts its own crash_isr over it
  in the SRAM vector table at the start (delivery 35) - the vendored
  file not touched. Read a vendored library's handlers before trusting
  a crash to say anything.
- LICENSES (delivery 67, the owner 2026-12-19 00:25): whatever is added to
  the firmware from elsewhere gets its text and its line in licenses/ in the
  same delivery (licenses/README.md). Look at the license of EACH FILE taken,
  not only the repository's: the SD driver says Apache 2.0, and its SDIO
  files were after GPL 3 code (taken out in 68). Those texts are not ASCII-only and may hold
  e-mail addresses: never edited. SINCE 112 THE PANEL SHOWS THEM: after any
  change in licenses/, `python3 tools/make_licenses.py` (PicoPanel/
  licenses_data.h is made from them and kept in the repository).
- NOTHING ASKS THE RADIO FROM INSIDE LWIP'S CALLBACKS, nor from the screen's
  code (delivery 70; notes/spike.md 34).
- NOTHING ON A BOARD IS SEEN HERE: the cloud workspace builds (below) but
  has no board. Say in every delivery, ONCE, what was built here and
  what only the boards can show.
- THE OWNER BUILDS AND TESTS EACH DELIVERY AS IT COMES (fpcBookManager's
  rule): "next" after a delivery means it built and was right; what is
  wrong he says. Never ask him for a build before going on.
- ASCII-only sources; a comment on every declaration (a function, a
  type, a field, a constant, a #define).
- No warnings: a build here with a warning is not delivered. Our own
  sources build with -Wall -Wextra (CMakeLists.txt; the SDK's as it
  builds them).
- SECRETS (fpcBookManager's rules, the same): a token, the link site's
  key, a pairing code or an activation key is never logged, never
  printed, never in an answer other than the one that hands it over. The
  WiFi password of a spike build is compiled in from wifi.cmake (git
  ignores it) - never in a tracked file, never printed.
- STREAMING FIRST (the owner 2026-12-17 13:36): "Download/Upload is
  not the main focus of the PicoPanel - streaming is. To get media on
  the thing the recommended method will be to copy them to the SD.
  File transfer is a fallback method." Measure blocks and two streams,
  not a book's MB/s (notes/spike.md 17).
- NO EXFAT, EVER (the owner 2026-12-15 14:36; Microsoft: "a license is
  required in order to implement exFAT and use it in a product or
  device", open source or not - only the Linux kernel's own driver is
  covered, by the GPLv2, and this is not Linux). The card is FAT32:
  FatFs with FF_FS_EXFAT 0. An exFAT card is reported, not read; the
  firmware may offer to format it FAT32 (asked first - it erases the
  card). A book is at most 4 GB (FAT32's limit) - none seen is near it.
  LOOKED AT AGAIN 2026-12-18 (the owner 10:11; notes/spike.md 25): US
  patents seen run to 2028-06-24, not 2027; the OIN covers Linux
  packages, not this firmware. The rule stands.
- MEASURING (2026-12-15, notes/spike.md 4): never on the owner's desk (a
  laptop and two monitors cut a board to a sixth); by the router (the
  hall, a metre or two off) and where a box would sit; two or three
  rounds of the modes by the loop, the board untouched, the best kept;
  the RSSI written down where it can be seen. A result goes into
  spike.md 4 with its board, code, place and date. The hall is NOT "the
  Zero's spot" (the owner 2026-12-16 11:19: the Zero usually sits at
  the end of the bed). Where the signal is weak one run says little
  (40 % between rounds at the end of the bed).
  A WEAK SIGNAL IS A REAL PLACEMENT, NOT A BAD TEST (the owner
  2026-12-18 00:42, to "rssi -71 is fine for these checks, but not for
  timings"): "rssi of -71 is perfectly valid. It won't be fast but it
  will provide a real-world usage sample" - a PicoPanel next to the TV,
  "both will be WiFi with bad signals in rooms distant from the
  router. This is exactly the kind of placement than can be expected
  in home use." So: never call a weak-signal timing invalid. It is not
  to be set beside the by-the-router numbers as if alike - it is its
  own result, with its place and rssi, two or three rounds - and it is
  the HARDER TEST of the firmware (resends, slow acknowledgements, the
  30 s give-up, lwIP short of memory).
  TWO SETTINGS ARE COMPARED ON A PANEL THAT IS NOT TOUCHED (the owner
  2026-12-18 23:15, of 62 against 63): "To change firmware you have to
  physically move the device and load new firmware then put it back. It
  will therefore never be exactly the same physical test conditions." So:
  an endpoint that changes the setting while the board runs, short runs of
  each in turn with the order turned round each round, the rssi beside each
  (spike.md 31 has the script).
- THE PICO 2 W IS GIVEN UP (the owner 2026-12-19 22:02: "OK, scrap pico2w"):
  not built, not tested. What is said of it below and in the notes is history.
- THE BOARDS (2026-12-15 18:28): the Presto; a Pico Plus 2 W getting
  headers, then ON THE RESTOUCH (the Presto's twin but for the screen); a
  Pico 2 WH from 12-16 (the cheaper board); a Pico Plus 2 WITHOUT WiFi
  (no-network work: the card, touch). Never say a board has a radio, or
  what goes where, without the owner saying so - the "Plus 2 W" on the
  ResTouch was a Plus 2 (an afternoon lost), and delivery 04 put the
  Pico 2 WH on the ResTouch where the owner meant the Plus 2 W.
- WHAT A CALLER SAYS IS CHECKED BEFORE IT IS USED: numbers clamped before
  use, a path served only when it is a book (.epub; .m4b, .m4a,
  .mp3 since deliveries 73 - 74) of the catalogue.
- A change to what a reader sees is a change to the link: it belongs in
  epubunum's notes/Link-protocol.md first.
- No absolute paths, user names, machine names, e-mail addresses or
  WiFi names in tracked files.
- VERSIONS: every delivery sets PICOPANEL_BUILD in version.h. AND EVERY DELIVERY
  THAT CHANGES WHAT THE PANEL DOES WRITES whatsnew.h ANEW (delivery 112, the
  owner 2026-12-21 10:20: "A small changelog of only the latest modifications
  could be displayed"): that delivery's changes alone, plain words for who uses
  a panel, a "- " and a line each, ASCII - the panel shows it after the update
  and under "System" > "What's New". A delivery of notes alone leaves it.
- NO BOARD SWITCHES (the owner 2026-12-19 00:36): "There are no board
  switches - each has its own pico-build-<board>.ps1 script". Each script
  passes -DPICO_BOARD itself, so a delivery with CMakeLists.txt changes
  nothing for him: never say "Switch Board" in a delivery. (Until then, with
  the VS Code extension, such a zip put the board line back - 2026-12-16
  09:03.) The board's first serial line still names the board built for.

## Deliveries

The repository is WhisperBooks/PicoPanel. Zips are
PicoPanel-NN-topic.zip: only the files changed since the one before,
paths from the repository's root. Never commit or push. The owner
builds on Windows (2026-12-15 14:30) and applies each zip in the
repository's root (PowerShell: `Expand-Archive -Force
$HOME\Downloads\PicoPanel-NN-topic.zip .`; or `unzip -o` where there is
one).

- THE CLOUD WORKSPACE BUILDS THE FIRMWARE (delivery 01): `apt-get install
  cmake gcc-arm-none-eabi libnewlib-arm-none-eabi
  libstdc++-arm-none-eabi-newlib build-essential`; the Pico SDK cloned
  (`git clone --depth 1 https://github.com/raspberrypi/pico-sdk.git`,
  then `git submodule update --init --depth 1` for lib/cyw43-driver,
  lib/lwip, lib/mbedtls, lib/tinyusb, lib/btstack); PICO_SDK_PATH set;
  picotool is fetched and built by the SDK at the first build. Build for
  BOTH BOARDS (pimoroni_presto, pimoroni_pico_plus2_w_rp2350; not pico2_w
  since 84)
  before delivering, with a made-up WiFi (-DWIFI_SSID=test
  -DWIFI_PASSWORD=testtest). NOT THE NO-COPY BUILD (the owner
  2026-12-17 22:07: "Ignore no-copy for builds - it has been found to
  offer no superior performance"; spike.md 10, settled 13:42): the
  option SPEEDTEST_NO_COPY stays in CMakeLists.txt, unbuilt.
- THE OWNER'S TOOLCHAIN IS WINDOWS ONLY (2026-12-15 14:30 - 14:31: "windows
  build host", "should not need the Pi5 either"): VS Code's Raspberry Pi
  Pico extension, Thonny, a Raspberry Pi Debug Probe - notes/toolchain.md.
  Never write a step that needs a Mac, a Pi or WSL. Commands for him are
  PowerShell (curl.exe, not curl).
- EVERY CMakeLists.txt OF A PROGRAM BEGINS WITH THE EXTENSION'S BLOCK
  ("DO NOT EDIT THE FOLLOWING LINES ...") word for word, versions from
  its bundle for the SDK used (pico-vscode's data/<version>/
  versionBundles.json: SDK 2.3.1 = toolchain 15_2_Rel1, picotool
  2.3.1), so the extension takes it as it is. Test it here with a fake
  .pico-sdk folder in a fake HOME (its scripts/pico-vscode.cmake, the SDK
  as sdk/2.3.1, /usr as toolchain/15_2_Rel1) and PICO_SDK_PATH unset.

## Where things stand

HANDOVER: "SESSION HANDOVER" at this file's beginning (2026-12-19, after
delivery 82); notes/handover.md has what is older and still holds. Below, the
running record; the delivery log has each step's why.

(The handover of 2026-12-16 23:33 follows.)

THE STATE AT 23:42 (delivery 33 the last - this handover put right;
build 32 on the Presto, seen at 23:41 - its clock fits, NTP works).
2026-12-17 10:11 (delivery 34, notes only): THE MORNING'S COMPARISON -
builds 17 - 32 cleared (NEXT 1 done; spike.md 10's end).
2026-12-17 11:30 (delivery 35): THE WATCHDOG - the Presto died (black,
off the network) when the reader was reloaded mid-book; a crash now
restarts the board and says where in /log, a stop of either core
restarts it by the watchdog, a silent reader is given up after 30 s,
refusals are logged (spike.md 16). Build 35 on the Presto at the desk
11:34 - 11:39: a reader closed mid-book - "stopped by the reader",
carried on (once); a Download refused because the reader's background
block reads held the stream (both logs - spike.md 16).
2026-12-17 11:45 (delivery 36): A BOOK HELD FOR THE STREAM - a /book
asked while the stream is busy waits up to 5 s, then 503. ON THE
PRESTO 11:47 (delivery 37's notes): a held block sent after 4593 ms,
the Cancel seen in a second - the panel right; the reader took 60 s to
end its Cancel, its Download hidden meanwhile (handoff-epubunum.md 4).
2026-12-17 12:20 (delivery 38): the graph's "max" the book's best
second, not the tallest merged column; noon's no-copy run in spike.md
10 (loop medians 1.56 - 1.63, book 1.36 - no sign of a gain; the copy's
half not yet run). The owner out (the shopping); on his return, NEXT 2.
2026-12-17 13:42 NO-COPY SETTLED: no gain (books 1.36, 1.39 either side
of the copy's 1.51) - dropped with the bigger window (spike.md 10).
2026-12-17 ~14:10 (delivery 39): STREAMING FIRST - the card watched
every 3 s (taken out, put in, swapped; what it is named when not
FAT32), the link started when a card comes, /format + an on-screen
code makes a card FAT32 (spike.md 17). 14:44 ON THE PRESTO: a Steam
Deck card named "GPT - not read"; /format failed after 15 s, FatFs 1 (a
disk error) - the driver's own messages thrown away.
2026-12-17 14:55 (delivery 40): the driver's messages into /log ("card
driver: ..."), a 10 s wait for a busy card while formatting, one retry.
Not yet on a board.
14:53 BUILD 40: the same, 22.8 s a try, no driver line - about 13 s of
writing every time, then the card stuck (spike.md 17). Suspect: the
driver's one open multi-block write over f_mkfs's 31 MB of FATs.
2026-12-17 15:05 (delivery 41): the format's writes watched -
card.write_blocks wrapped, the run closed every 1 MB (try 2: every
write), progress each 8 MB, a refused write said in full. 15:03 BUILD
41: try 2 FORMATTED (37.9 s, 122070 MB FAT32); try 1 refused nothing -
the driver's CMD9 (the card's size, asked by f_mkfs at the end) with a
write still open. And a card put in while running got the id in memory
written over its own.
2026-12-17 15:15 (delivery 42): every format write closed; a card's
own id and pairings taken when it has them (spike.md 17).
2026-12-17 15:25 (delivery 43): /fill - the card filled to the brim,
every block its own (fill_pattern.h); tools/verify_fill.c (C, sent
built as verify_fill.exe) checks it on Windows (spike.md 18). Not yet
on a board or on Windows.
15:24 - 15:42 BUILD 43: swaps work (the card's own id taken - the
SHIELD back); the Deck card formatted in 15.5 s; Windows asked to scan
and fix it - fsutil "Dirty", chkdsk "no problems" (spike.md 17). The
pairing token was pasted into the chat - re-pair asked.
2026-12-17 15:50 (delivery 44): the dirty markers said at every mount;
a card that will not start tried 3 times. Not yet on a board.
15:52 - 15:59: the panel's card ejected and 72 GB of books copied on in
Windows - more than 64. 2026-12-17 16:10 (delivery 45): 1024 books,
the list in PSRAM, /books sent a book at a time (spike.md 17). Not yet
on a board.
2026-12-17 16:40 (delivery 46 - SWITCH BOARD: CMakeLists.txt changed):
THE SQLITE CATALOGUE - /picopanel-books.db on each card, scanned after
a mount (8 deep, a few entries a time), /books and /book from it;
SQLite on its own 16 KB stack, its heap in PSRAM, its files over FatFs
under a lock both cores take (spike.md 19). Checked on the PC with the
real FatFs on a card image.
16:42 - 17:03 BUILDS 45 AND 46 ON THE PRESTO (spike.md 19): the card
put in while running, 115 books, streamed to the SHIELD; SQLite
started, the catalogue made and scanned again; the first open 10.3 s
(once - FatFs's free-cluster search, likely). Then /format and /fill
begun 17:04:56 - about 16.3 h, due about 09:30 2026-12-18.
2026-12-17 17:40 (delivery 47 - SWITCH BOARD: CMakeLists.txt changed):
THE RESTOUCH'S CARD - the card on the LCD's SPI1 (shared, strip by
strip), the card, link, catalogue, format and fill built for the Plus 2
W and the Pico 2 W; the catalogue's found set a bitmap (the Pico 2 W ran
out of memory at 540 books on the PC), 1 KB pages on the Pico 2 W; a
scan that cannot be kept keeps the old list served (spike.md 20).
Checked on the PC.
17:52 - 18:26 BUILD 47 ON THE PLUS 2 W AND RESTOUCH (spike.md 20): the
card works on the shared bus (the pads are SPI as shipped); 7 books,
the link up - with the Presto's id, carried by the card: the link file
deleted, a new id, paired. Still: memory 1.89, card 1.65 MB/s (the
card waiting for the WiFi), a book from 1.85. DRAW: the book fell to
0.3 MB/s - core 1 read one slot a picture. nomem 1614 (new; likely
/1/draw's send beside the book - unproved).
2026-12-17 18:40 (delivery 48 - SWITCH BOARD: CMakeLists.txt changed):
core 1 reads the card between every two strips; the 180-degree turn a
build option (-DPICOPANEL_ROTATE_180=ON). Not yet on a board.
2026-12-17 21:53 (delivery 49): THE OWNER'S /LOG OF BUILD 47 TO 18:52
read (spike.md 20): the DRAW book 0.72 MB/s, all of it DRAW's stretch
(1.50 outside it); NOMEM was /1/draw's and /1/still's 1 MB sends
beside the book (the only two magenta columns; the /grabs none); the
same book after a /reset, still, 1.48, nomem 0. And three /slice
refused 401 "not paired", then the book asked from 0 four times while
it was being sent (handoff-epubunum.md 5). 49: the memory test held to
GRAB_IN_FLIGHT beside a link book, its line says so; /log says why a
call was refused. Not yet on a board. No CMakeLists.txt.
23:10 - 23:36 BUILD 49 ON THE PLUS 2 W (spike.md 20): the same book in
DRAW 1.21 MB/s, STILL 1.22, back to back - 48's change works; DRAW
5x the resends and two near-stalls (one run). MONSTER (Win64) paired
after its old config was moved aside - books moved between servers can
be hidden (handoff-epubunum.md 6).
2026-12-17 23:45 (delivery 50, notes only): THE HANDOVER FOR A CODE
REVIEW - the owner 23:39 "I want Fable to do Code Review";
notes/handover.md says what, where to look, how to report.
Still to see on a board:
- The Presto serves epubunum books from its card over link 2 (paired with
  the SHIELD - pairings on the card), shows a splash with a status line
  until the WiFi is joined (and rejoins, never gives up), a status
  screen with a live speed graph (columns coloured: magenta lwIP short
  of memory, red a resend, blue the reader's window shut), the time by
  NTP (UK rule by default), and answers on the test port 8000: /N/mode
  timings, /N/card, /N/read, /N/stream, /readers /pair/N /code/NNNNNN,
  /grab (the screen as a BMP), /log (the last 8 KB printed, stamped,
  kept over a /reset), /reset.
- CMakeLists.txt's board line is pimoroni_presto since 25 (as the
  owner's commit has it). The owner now also builds from the command
  line (notes/toolchain.md's last section) - not yet tried by him; the
  VS Code extension works.
- GitHub (checked 23:42): commits of build 5, build 16 ("0.0.16",
  ffdbf23) and build 32 ("0.0.30", a5d0c4b - its files are delivery
  32's, the message says 30). He commits and pushes himself: check
  GitHub's head against the delivery log before trusting this line.

THE SPEED QUESTION (notes/spike.md 10 - its end has tonight's table):
- A book card -> SHIELD: 1.61 MB/s once (build 16, 18:25), else 1.11 -
  1.20 (builds 17 - 28, the evening). The card is never the limit (it
  waits for the sending half the time); the SHIELD is not either (card
  -> PC 1.15, the same evening). From memory to the PC: 1.9 at midday,
  1.33 - 1.6 tonight - THE SAME FIRMWARE (build 11, rebuilt) A QUARTER
  SLOWER AT NIGHT. Builds 12 - 16 cost nothing.
- 2026-12-17 09:28 - 10:10, by the router: 32, 11, 32 back to back -
  medians 1.5, 1.75, 1.7. BUILDS 17 - 32 COST NOTHING; 32's first run
  was a slow spell (twenty minutes moved the WiFi 10 - 25 %). 11 about
  1.75 this morning against 1.9 yesterday noon. The evening's slow
  books were the evening.
- FOUND: LWIP_NETIF_TX_SINGLE_PBUF 1 makes every tcp_write copy into
  lwIP's 48 KB heap whatever its flags - delivery 19's "no copy" did
  nothing; my "copied twice" and "a bigger window is cheap" were wrong.
  The cyw43 driver does not need it. Delivery 25's option
  SPEEDTEST_NO_COPY=ON (TX_SINGLE_PBUF 0) is the trial - NEVER YET RUN
  ON A BOARD.
- THE GRAPH SHOWED: a ceiling near 1.2 all through a book, with dips;
  dips are red (resends - 28 in a book) or amber (nothing TCP sees: the
  radio, or the main loop); never blue or magenta. The card path costs
  about 14 % against memory (the card's and the WiFi's transfers likely
  compete in the chip).

2026-12-18 00:07 (delivery 51): THE CODE REVIEW of build 50
(notes/code-review.md - ten findings, the owner "fix all") AND ITS
FIXES: a refused /N/card no longer stops a link book's stream; /N/read
and a link book no longer share the card's file; core 0's stack 4 KB
with a limit, the crash handler able to say a stack overflowed; the
card's settings file written whole or not at all and taken only with
a valid id; a pairing's answer only to the PC that asked; a send
asked again when lwIP ran short; a reader's token checked; the card's
files dated from NTP; books left out of the catalogue named in /log.
UNSEEN ON A BOARD - code-review.md 6 says what to look at first.

2026-12-18 00:43 (delivery 52, notes only): BUILD 51 STARTED ON THE
PLUS 2 W (the owner's /log of 00:32, his own script's build - core 0's
stack 4 KB in its map): a clean start, the stack limit held through
the card, SQLite, the WiFi and the link; the fixes' own paths not yet
run (spike.md 21). And the rule above: a weak signal is a real
placement.

2026-12-18 09:06 (delivery 56): 51's EMPTY-FILE TEST PASSED on the
Plus 2 W and its files are dated (the owner 08:44 - 08:57, spike.md
21's end). EACH PANEL A NAME OF ITS OWN ("PicoPanel-" and its id's
last four) AND A NICK (/nick/TEXT); /books AND /book ANSWER 503 WITH NO
CARD IN (an empty list made the readers fetch every book again at each
card change) - spike.md 22. EVERY PAIRING MADE BEFORE 56 IS UNDER THE
OLD NAME: pair again. Unseen on a board.

2026-12-18 10:30 (delivery 59): A FAILED READ OF THE CATALOGUE IS NOT "NO
BOOKS" - 56's 503 had a hole (200 with an empty list), seen on the PC
with the Pico 2 W's memory and 115 books; a nick only UTF-8; nicks and
pairings refused with no card in (spike.md 24). THE FILL COMPLETE AND
VERIFIED (spike.md 18's end). exFAT's patents looked at (25). The boards
(the owner 10:11): the ResTouch's Plus 2 W on 51, the Presto on 46 -
56, 57 and 59 not yet on a board.

2026-12-18 (delivery 60): THE TWO PANELS SIDE BY SIDE ON 59 (spike.md 26;
set B and the books still running as it was made); /down and /up; the
panel's name and books always on its screen; a reader that pairs itself
(the LG TV's); an answer after a long card read no longer given up
(spike.md 27). Unseen on a board. /slice is 62's: without it that TV
has no sound.
2026-12-18 (delivery 61): THE SIGNAL LIVE on the screen (spike.md 28) -
a few metres and a fan moved took the Presto from 0.13 to 0.96 MB/s, and
nothing on the screen could show where was good. Unseen on a board.
2026-12-18 (delivery 62): /slice - A READER'S PLAYER PLAYS FROM THE PANEL,
three at a time, beside a book (spike.md 29). Unseen on a board.
2026-12-18 (delivery 63): LOST PACKETS SENT AGAIN SOONER - lwIP's steps 100
ms, not 500: some twice the speed in a lossy room ON THE PC (spike.md 30);
on the owner's desk a tenth at most, not proved.
2026-12-18 (delivery 64): /resend/N - that step changed while the board runs,
so two are compared with the panel not touched; each timing says how long
nothing got through (spike.md 31). SEEN 23:35 - 23:45, the Presto in the
bedroom's best place: at 100 ms half the silence of 500, the longest gap
0.5 s for 1.5; 5% more speed, which luck could give. The bad place: to do.

NEXT (the owner set himself a reminder for noon 2026-12-17):
1. DONE 2026-12-17 09:28 - 10:10 (delivery 34): 32, 11, 32 by the
   router - 17 - 32 cost nothing (spike.md 10's end). The ResTouch's
   build 9 as a day-to-day control was offered, not run. Books the same
   morning: 1.34 in HALF, 1.49 in STILL - time books in still.
1b. Build 35 on the Presto (delivery 35): the reader reloaded mid-book
   again - does the board restart by itself, and what does /log's
   restart line say (keep that build's speedtest.elf for the pc)? A
   Cancel and an at-once retry - the 503's lines.
2. The no-copy build (-DSPEEDTEST_NO_COPY=ON, its own folder): the loop
   and a book, /grab and /log at the end - ROUND THE CURRENT BUILD (32,
   no-copy, 32), as the morning showed. HALF DONE 12:17 (no-copy first:
   loop 1.56 - 1.63, book 1.36); NEXT: build 38 (the copy) the same -
   the loop, /1/still, the book - then no-copy's loop again. If 38
   comes out the same, the copy costs nothing: the no-copy line and the
   bigger window dropped. DONE 13:42 - DROPPED.
2b. Delivery 39 on the Presto with the spare cards (spike.md 17's TO
   TRY): exFAT named, /format timed, Windows reads it, a card put back
   while running, the NTFS card named. 14:44: GPT named; the format
   FAILED (FatFs 1) - delivery 40 to say why; 14:53 still silent -
   delivery 41 watches the writes; 15:03 FORMATTED (try 2) - delivery
   42 makes that the way. Then: Windows reads the card; the original
   card put back while running keeps its id (the SHIELD still paired).
2c. The fill (spike.md 18): /fill on the formatted card (about 15 h),
   verify_fill on the PC; a quick look first (a few GB, /fill/stop,
   verify_fill <drive> 2). DONE 2026-12-18: complete 09:29:07 (127.97 GB,
   2.17 MB/s), verify_fill PASSED on Windows (spike.md 18's end).
2d. Build 44: /format, "card: FAT32 marked clean" or DIRTY, then
   Windows (Eject before taking a card out of the PC); the SHIELD
   paired again (its token was pasted into the chat 15:40).
2d2. Build 45 with the 72 GB card: "FAT32 marked clean" (Ejected),
   "N books listed" (all of them), the SHIELD's library lists them all,
   a book streamed. DONE 16:42 (115 books, clean, streamed); whether the
   SHIELD listed all 115 - asked, not answered.
2d3. Delivery 47 on the ResTouch: DONE on the Plus 2 W 17:52 - 18:26
   (spike.md 20). Next, delivery 48 there: a book in DRAW (/1/draw
   first, then the book, nothing else sending) - its speed against
   0.3, and nomem; the picture turned if he wants it
   (-DPICOPANEL_ROTATE_180=ON in his pico-build-plus2w.ps1's configure
   line). 47's /log to 18:52 read at 21:53 (spike.md 20): nomem was the
   /1/ sends beside the book - 49 holds them gentle; so 49 (48's change
   in it) is the build to try: /1/draw, then the book; /1/still after. Then the Pico 2 W (pico-build-pico2w.ps1; 14 KB of C heap -
   the tightest).
2e. Offered, waiting for "now or after the fill": a progress BAR on the
   screen for the format (and the fill) - the owner 15:35 "we'll need
   a progress indicator for format - a bar filling up type thing". If it holds, the send window
   (TCP_SND_BUF, 23 KB) can grow towards the card's 128 KB ring.
   After a loop: /1/still, then /grab (spike.md 14).
3. THE NEXT THING TO BE MADE (the owner 2026-12-18 23:53), with
   /factory-reset (23:55): the WiFi set by QR code at the first start,
   several networks kept, setup when all fail, the time zone from the
   phone (notes/spike.md 13, its plan; MADE in delivery 68 - 32; /factory-reset in 77 - 40); the signal meter (bars by
   rssi - noted, his "nice feature for the UI"); the graph always at
   224 columns (asked whether worth it - no answer yet); the main loop's
   longest pause per column (for the amber dips).
4. Not now: parental controls ("needs some thought" -
   notes/handoff-fpcBookManager.md 3); OTP at the very end (11);
   audiobooks without sync - his question at 20:32, two ways set out
   (EPUB-wrapped vs .m4b served) - 2026-12-18 11:53 DECIDED that they
   are to be served, later; which files not said (handover.md's Open); a touch
   keypad; /slice.
- notes/handoff-fpcBookManager.md is for him to take to fpcBookManager's
  session (time, the zone from the phone, parental controls, a FAQ line);
  notes/handoff-epubunum.md to epubunum's (the reader's hidden download
  after a Cancel, a 503 answered with a retry, block reads refused
  during a download).

LESSONS OF THIS SESSION (the owner caught each):
- Say only what was checked. Twice I stated as fact what I had not
  looked up (the screen showing "lwIP in SRAM"; a refusal I took for a
  stuck flag) - "I hate it when you lie to me". Check the code, or say
  it is unchecked.
- A PC check starts from the board's state at power-on, not a tidy one
  (the graph's width 0 until a second book - delivery 23).
- Read the library before building on it: TX_SINGLE_PBUF forced the copy
  (19 did nothing).
- A TEST THAT CAN DESTROY SOMETHING IS WRITTEN WHOLE BEFORE THE OWNER
  BEGINS IT (2026-12-18 01:24, "If instructions were clear I would have
  done it right" - the empty-file test lost the Plus 2 W's id and three
  pairings): every step numbered; the state it needs said first (the
  panel powered throughout, what must not be done); A COPY TAKEN FIRST
  of whatever it empties or erases; the way back if it goes wrong. A
  warning in the next message is too late - he works from the one he
  has.
- Core 0's stack is 4 KB since delivery 51 (PICO_STACK_SIZE 0x1000 in
  CMakeLists.txt; 2 KB before, and the code review found it at some 3.1
  KB - notes/code-review.md 1.3), with MSPLIM at its bottom: big arrays
  static still, and NO BIG ARRAY IN A FUNCTION THAT GETS INLINED into
  main or a callback (noinline where it would be). Check with
  -fstack-usage (CFLAGS in the environment, not -DCMAKE_C_FLAGS) when
  a function with a buffer is added.
- -DCMAKE_C_FLAGS on the command line replaces the SDK's flags - use a
  CMake option.
- Compare builds back to back in one sitting: the hour moves the WiFi by
  a quarter.
- Never put WiFi names in notes or messages (his scan pasted at 23:11 -
  left out).

Delivery 01 (the repository's first): THE SPIKE'S START. Files:
README.md, CLAUDE.md, .gitignore, version.h (1), wifi.cmake.example,
notes/spike.md, notes/toolchain.md, spike/speedtest.py,
spike/speedtest_c/ (CMakeLists.txt, pico_sdk_import.cmake from SDK
2.3.1, lwipopts.h, main.c).
- WHY (the owner, 2026-12-15): 13:26 - 14:09 in fpcBookManager's
  session (its deliveries 77 - 78): the ResTouch 3.5 on the Pico Plus 2
  W and the Presto, both on his desk by 14:05; "this should go in a new
  repo ... C/C++ seems a better fit after Python tests"; 14:16 this
  repository (an empty .gitignore); 14:17 "I'll need to sort out the
  toolchains = C/C++ + MicroPython" - notes/toolchain.md.
- spike/speedtest.py: the MicroPython timing given in that session
  (14:05) - WiFi joined, power saving off, GET /N answered with N MB from
  memory; MODE off / still / draw for the Presto's screen.
- spike/speedtest_c: the same in C - lwIP's raw API by polling, the body
  pointed at (tcp_write without copy) from a static 64 KB pattern, 16
  segments in flight (lwipopts.h), timed from the header given to lwIP to
  the last byte acknowledged; prints on USB serial. One connection at a
  time. No screen started.
- SEEN HERE: speedtest_c built for pimoroni_pico_plus2_w_rp2350 and
  pimoroni_presto (SDK 2.3.1, arm-none-eabi-gcc 13.2.1), no warnings;
  speedtest.py parses (CPython's compiler - not MicroPython's).
- NOT SEEN: either test on a board; the toolchain steps on the Mac or the
  Pi.

Delivery 02 (on top of 01): WINDOWS ONLY. Files: notes/toolchain.md
(written anew), spike/speedtest_c/CMakeLists.txt, spike/speedtest_c/main.c
and spike/speedtest.py (the curl line they print), README.md,
notes/spike.md, .gitignore, CLAUDE.md, version.h (2).
- WHY (the owner 2026-12-15): 14:30 "windows build host so toolchain is
  bad"; 14:31 "This should not need the Pi5 either"; 14:33 "I also have
  a PicoProbe upstairs" (a Raspberry Pi Debug Probe).
- NOW: toolchain.md is Windows alone - VS Code's Raspberry Pi Pico
  extension (it fetches SDK, toolchain, CMake, Ninja, picotool, OpenOCD
  into %USERPROFILE%\.pico-sdk; Import Project), Thonny for
  MicroPython, the Debug Probe by SWD (Debug Project; cmsis-dap), USB
  serial by VS Code's Serial Monitor or PuTTY, the timing by curl.exe in
  PowerShell, the 128 GB cards to FAT32 by Rufus. CMakeLists.txt begins
  with the extension's own block (read from pico-vscode's
  scripts/pico_project.py and pico-vscode.cmake, extension 0.23.1), and
  PICO_BOARD is a cache entry (the extension's board choice).
- SEEN HERE: speedtest_c built for both boards by PICO_SDK_PATH, and for
  the Presto by the extension's layout alone (a fake .pico-sdk, no
  PICO_SDK_PATH) - no warnings.
- NOT SEEN: anything on Windows; whether Import leaves CMakeLists.txt
  alone; where the Plus 2 W's debug connector is with the ResTouch on;
  the Presto's SWD.

Delivery 03 (on top of 02): NO EXFAT. Files: CLAUDE.md (the rule),
notes/spike.md, notes/toolchain.md (7), version.h (3).
- WHY (the owner 2026-12-15 14:36): Microsoft says a licence is required
  to implement exFAT in a product or device; its licensing pages agree
  (fpcBookManager delivery 79, kickstarter.md 14.8.4). The 128 GB cards
  go FAT32 for good, by Rufus on Windows.
- SEEN HERE: nothing to build (notes and the version only); speedtest_c
  still builds for both boards.

Delivery 04 (on top of 03): THE FIRST NUMBERS. Files: notes/spike.md
(the boards corrected, results 4, the order 3, covers 6),
notes/toolchain.md (board names, 4's firmware, 8 new: what the first day
on Windows taught), README.md, .gitattributes (new), CLAUDE.md,
spike/speedtest_c/CMakeLists.txt, version.h (4).
- WHY (the owner 2026-12-15, 14:45 - 18:18): the extension imported and
  built on Windows; the C test on the "Plus 2 W" on the ResTouch said
  "Failed to start CYW43" - 16:32 "it's not a W"; the Plus 2 W found
  (no headers) and timed on USB; the Presto timed in MicroPython and in C
  at the desk, the end of the bed and by the router (spike.md 4).
- IN SHORT: a Pico in C 1.5 - 1.6 MB/s by the router (the Presto 1.60,
  the Plus 2 W 1.45) - two-thirds of the Zero 2 W; MicroPython a third of
  C; the desk's noise a sixth; the Presto's stand directional where the
  signal is weak, free by the router.
- .gitattributes: everything LF - the extension's pattern for the board
  line fails on CRLF ("Board: unknown" was seen with CRLF). Once after
  applying: `git add --renormalize .`, commit.
- CMakeLists.txt stops when wifi.cmake still has the example's words (the
  board looked for "your-ssid" with an old .uf2 - 17:17).
- covers (spike.md 6): the owner's idea, written down, not decided - a
  link change, epubunum first.
- SEEN HERE: speedtest_c built for pimoroni_presto,
  pimoroni_pico_plus2_w_rp2350 and pico2_w, no warnings; a configure with
  wifi.cmake's example words stops with the new message.
- NOT SEEN: .gitattributes on the owner's Windows checkout.

Delivery 05 (on top of 04): WHICH BOARD GOES WHERE. Files:
notes/spike.md (1, 3, 5), README.md, CLAUDE.md, version.h (5).
- WHY (the owner 2026-12-15 18:28): "wrong" - headers go onto the Pico
  Plus 2 W and it goes on the ResTouch; the Pico 2 WH (tomorrow) is
  besides. 04 had put the Pico 2 WH on the ResTouch.
- SEEN HERE: nothing to build but the version (speedtest_c not changed).

Delivery 06 (on top of 05): THE PRESTO'S SCREEN WHILE SENDING (spike.md
3.2, 7). Files: spike/speedtest_c/main.c, CMakeLists.txt,
presto_screen.c, presto_screen.h, presto_st7701.pio, font8x8.h (the last
four new); notes/spike.md (3, 4, 7 new), notes/toolchain.md (1: pioasm),
README.md, CLAUDE.md, version.h (6).
- WHY: "next" after 05 - spike.md 3.2, the next step: the Presto's
  screen fed while sending, in C.
- NOW: on the Presto, speedtest_c starts the screen at power-on (still,
  the address shown) and the address sets the mode: /64/off, /64/still,
  /64/draw, /64/half (240 x 240 from SRAM); /64 keeps the last. Core 1
  does all of the screen (setup, feed interrupts, drawing); core 0
  sends. The board's line adds the mode, pictures/s drawn and frames/s
  fed. The feed is Pimoroni's driver in C (the timing words checked
  against theirs here, two frames, the same). The picture (450 KB) is in
  PSRAM by the SDK's hardware_psram. Other boards: no screen, /N or
  /N/off (anything else refused, 400).
- SEEN HERE: speedtest_c built for pimoroni_presto,
  pimoroni_pico_plus2_w_rp2350 and pico2_w, our files with -Wall
  -Wextra, no warnings; the Presto's also by the extension's layout (a
  fake .pico-sdk, no PICO_SDK_PATH), the same .uf2; the address parser
  run on the PC (13 requests as meant); the picture placed at 0x11000000
  (PSRAM) and the interrupts in SRAM (the map).
- NOT SEEN: anything on the Presto - the panel starting from this C,
  its colours, off and back on, half; pioasm by the extension on
  Windows.

Delivery 07 (on top of 06): THE PICTURE IN SRAM. Files:
spike/speedtest_c/presto_screen.c, presto_screen.h, main.c, lwipopts.h,
CMakeLists.txt; notes/spike.md (3, 4, 7), CLAUDE.md, version.h (7).
- WHY (the owner 2026-12-16 08:49, a photo): "Messy screen" - 06's
  panel started, text white on black, but every bright pixel streaked
  to the right: the picture was in PSRAM, which gives about 20 MB/s
  when the flash's reads break in, and the panel takes 25 (spike.md 7).
  Pimoroni's MicroPython keeps the picture in SRAM.
- NOW: the 480 x 480 picture in SRAM (450 KB; half uses its first
  quarter); on the Presto lwIP's heap and pools in PSRAM (as Pimoroni's
  MicroPython) and the pattern 8 KB; about 40 KB of SRAM left. The
  Presto's "off" now has lwIP in PSRAM - not delivery 04's. The other
  boards unchanged in what they run.
- SEEN HERE: built for pimoroni_presto, pimoroni_pico_plus2_w_rp2350,
  pico2_w (and the Presto's by the extension's layout), -Wall -Wextra,
  no warnings; the map: the picture in SRAM, lwIP's memory at
  0x11000000 on the Presto, in SRAM on the others.
- NOT SEEN: the Presto - a clean picture, the colours, off and back
  on, half, and the timings.

Delivery 08 (on top of 07): NOTES ONLY. Files: CLAUDE.md (the rule
above), notes/toolchain.md (8), version.h (8).
- WHY (the owner 2026-12-16 08:57 - 09:03): "no image" after 07; the
  serial line said "on pimoroni_pico_plus2_w_rp2350" - 07's
  CMakeLists.txt had reset the board. Its timing (0.39 MB/s, -70 dBm,
  stopped at 57 %) was the Plus 2 W's build at the desk: not a result.
- SEEN HERE: nothing to build but the version.

Delivery 09 (on top of 08): THE PRESTO'S RESULTS; THE RESTOUCH'S SCREEN.
Files: spike/speedtest_c/screen.h (presto_screen.h renamed - the owner
deletes presto_screen.h), restouch_screen.c (new), presto_screen.c,
main.c, lwipopts.h, CMakeLists.txt (the board to Switch again);
notes/spike.md (3, 4, 5, 7, 8 new), README.md, CLAUDE.md, version.h (9).
- WHY (the owner 2026-12-16 09:23 - 09:43): the Presto timed in four
  modes (two rounds, his room) with photos; "if it's expected just
  continue" - spike.md 3.2's next: the ResTouch's screen.
- PRESTO, IN SHORT: no cost to the sending that can be measured (still,
  draw, half within the noise; draw redrew 157 pictures/s); colours,
  off and back on right; draw's stripes expected. Its "off" by the
  router still wanted (lwIP in PSRAM against 04's 1.60).
- NOW: the Plus 2 W and Pico 2 W builds drive the ResTouch's ILI9488 on
  SPI1 (37.5 MHz), core 1 drawing in 32-line strips sent by DMA; off,
  still (one picture, then nothing), draw; no half. SCREEN_PRESTO and
  SCREEN_RESTOUCH from CMakeLists.txt; lwIP in PSRAM on the Presto only.
- SEEN HERE: built for pimoroni_presto, pimoroni_pico_plus2_w_rp2350,
  pico2_w (and the Plus 2 W's by the extension's layout), -Wall -Wextra,
  no warnings; the strip drawing run on the PC and its ten strips put
  together into the right picture.
- NOT SEEN: the ResTouch's panel from this code at all - its setup,
  the command format, 37.5 MHz, which way up; any timing.

Delivery 10 (on top of 09): THE RESTOUCH TIMED - NOTES ONLY. Files:
notes/spike.md (3, 4, 8), CLAUDE.md, version.h (10).
- WHY (the owner 2026-12-16 09:59 - 10:43): the ResTouch on the Plus 2
  W, photos and runs - single runs at the end of the bed, then three
  rounds there and by the router.
- IN SHORT: the ResTouch's screen costs the sending nothing that can be
  measured (by the router off 1.65, still 1.73, draw 1.70 at best -
  the best Pico figure yet); it does not shade the radio; the backlight
  idea from the single runs was noise (40 % between rounds at the end
  of the bed). Question 2.2 answered for both screens.
- SEEN HERE: nothing to build but the version.

Delivery 11 (on top of 10): WHAT LWIP IN PSRAM COSTS; THE ZERO TIMED.
Files: spike/speedtest_c/CMakeLists.txt (a function per firmware; the
board to Switch again), lwipopts.h, presto_screen.c, main.c;
notes/spike.md (3, 4, 7), README.md, CLAUDE.md, version.h (11).
- WHY (the owner 2026-12-16 10:59 - 11:41): the Presto timed three
  inches from the router three ways round, 1.3 - 1.4 at best against
  04's 1.60; the Zero 2 W by the router by the same curl test, 3.13;
  the Boox broken, the SHIELD for step 5; the Zero usually at the end
  of the bed, not in the hall.
- NOW: on the Presto, Compile makes speedtest.uf2 and speedtest_sram.uf2
  (lwIP in SRAM, the picture 240 x 240 in every mode) - off against off
  in one spot says what lwIP in PSRAM costs. Other boards: as before.
- SEEN HERE: built for pimoroni_presto (both firmwares),
  pimoroni_pico_plus2_w_rp2350 and pico2_w, -Wall -Wextra, no warnings;
  the Presto's by the extension's layout, the same .uf2s; the map:
  speedtest_sram's lwIP heap and pools in SRAM, speedtest's at
  0x11000000.
- NOT SEEN: speedtest_sram on the Presto at all.

Delivery 12 (on top of 11): THE PRESTO FAST; THE CARD. Files: lib/
(new: no-OS-FatFS-SD-SDIO-SPI-RPi-Pico, vendored), spike/speedtest_c/
card.c, card.h, ffconf.h (new), main.c, CMakeLists.txt (the board to
Switch again); notes/spike.md (3, 4, 9 new), README.md, CLAUDE.md,
version.h (12).
- WHY (the owner 2026-12-16 11:45 - 12:10): speedtest_sram ran 1.9 -
  2.0 MB/s by the router - lwIP in PSRAM had cost a third; the Zero 2 W
  3.13 and the Pi 5 (wired 117, WiFi 15 - 26) by curl; "what will the
  picture be for?" - bookpanel's codes, QR code and lists, so 240 x 240
  ("OK"); "what's next? SD?"; the Harry Potter books on a FAT32 card.
- NOW: the Presto's one firmware has lwIP in SRAM and the 240 x 240
  picture (speedtest_sram is gone); it mounts the card and picks its
  biggest file: /N/read times the card alone, /N/card card and WiFi.
  SPI0 at 25 MHz, not SDIO (spike.md 9). Other boards: no card yet.
- SEEN HERE: built for pimoroni_presto (also by the extension's
  layout, the same .uf2), pimoroni_pico_plus2_w_rp2350 and pico2_w, our
  files -Wall -Wextra, no warnings (the library's too, with the SDK's
  flags); our ffconf.h first in the include path and no exFAT code in
  ff.c.o; the address's new words run on the PC.
- NOT SEEN: any card read on the board - the driver's start on the
  Presto's SPI0, 25 MHz, the speed.

Delivery 13 (on top of 12): THE CARD READ AHEAD. Files:
spike/speedtest_c/card.c, card.h, main.c, presto_screen.c;
notes/spike.md (9), CLAUDE.md, version.h (13). No CMakeLists.txt: the
board stays as switched.
- WHY (the owner 2026-12-16 12:50 - 13:03, at the desk): the card
  alone read 2.43 MB/s; card to WiFi 0.56 against the WiFi alone's
  1.03 - core 0 reading the card left the WiFi unserved.
- NOW: /N/card - core 1 reads the file ahead into four 16 KB buffers,
  core 0 sends from them (the main loop gives lwIP what is ready).
  /N/read unchanged.
- SEEN HERE: built for the three boards, -Wall -Wextra, no warnings.
- NOT SEEN: the stream on the board - core 1 reading the card while the
  screen's interrupts run there; the speed.

Delivery 14 (on top of 13): NOTES ONLY. Files: notes/spike.md (9),
CLAUDE.md, version.h (14).
- WHY (the owner 2026-12-16 13:11 - 13:25): builds 12 and 13 by the
  router, the same spot: card 0.85 -> 1.2 against off 1.2 - 1.5 - the
  read-ahead works; a ceiling near 1.2 to watch.
- SEEN HERE: nothing to build but the version.

Delivery 15 (on top of 14): THE LINK - A REAL BOOK TO THE SHIELD. Files:
spike/speedtest_c/link.c, link.h, sha256.c, sha256.h (new), card.c,
card.h, main.c, lwipopts.h, CMakeLists.txt (the board to Switch again);
notes/spike.md (3, 4, 10 new), README.md, CLAUDE.md, version.h (15).
- WHY (the owner 2026-12-16 16:57 - 17:03): the Pico 2 WH on the
  ResTouch timed (1.75 by the router, the screen nothing); "ok" to step
  5; "What do Zero's do when code is on? ... That's the one to use":
  link 2, pairing by the reader's code. Left open by him, assumed: the
  code typed from the PC (a touch keypad later), pairings on the card.
- NOW: the Presto announces itself as BookManager (link 2) and serves
  /info (proved), /books, /book (from the card, core 1 reading ahead),
  /bye - signed calls; pairs with a reader that shows a code, from the
  PC (/readers, /pair/N, /code/NNNNNN on port 8000); the token kept on
  the card. No /slice yet.
- SEEN HERE: built for the three boards (and the Presto's by the
  extension's layout), -Wall -Wextra, no warnings; the hashes' self-test
  (FIPS, RFC 4231, Link-protocol 12a and 12c) run on the PC - passed;
  the request parsing run on the PC (a signed target's '+' kept, a
  query's made a blank, headers of any case, an announcement's JSON).
- NOT SEEN: any of the link on the board or with the SHIELD - the
  announcements heard, the pairing, the proof the SHIELD checks, /books
  as it reads them, a book's download and its speed.

Delivery 16 (on top of 15): A BIGGER READ-AHEAD, /N/stream, PROGRESS ON
THE SCREEN. Files: spike/speedtest_c/card.h, link.c, link.h, main.c,
presto_screen.c, restouch_screen.c, screen.h; notes/spike.md (10, 11
new), CLAUDE.md, version.h (16). No CMakeLists.txt: the board stays.
- WHY (the owner 2026-12-16 17:20 - 17:59): 797 MB to the SHIELD in
  628.6 s = 1.33 MB/s, steady, paired first time; "some info on the
  screen might have helped - e.g. sending <bookname> with a progress
  readout on the next line every second (same line)"; "leave OTP for
  the very end as an optional enhancement".
- NOW: the read-ahead 4 x 32 KB (was 4 x 16 KB; SRAM's end 0x2006f5fc,
  64 KB more, 68 KB still free below the stacks); /N/stream times core
  1's read-ahead alone; a link download shows "sending <book>" and
  "N / M MB R MB/s" each second (posted to core 1 without waiting,
  dropped if it has not drawn the one before; the signal not read
  again), then the rate and time at its end. /N/card and /N/read
  refused while a book is being sent.
- SEEN HERE: built for the three boards (and the Presto's by the
  extension's layout - the same .uf2), -Wall -Wextra, no warnings.
- NOT SEEN: anything on the board - /stream's speed, whether the bigger
  slots lift the link from 1.33, the progress lines.

Delivery 17 (on top of 16): THE READ-AHEAD'S WAITS COUNTED, THE
SPLASH. Files: spike/speedtest_c/card.c, card.h, main.c, presto_screen.c,
restouch_screen.c, screen.h, splash_presto.h, splash_restouch.h (new);
tools/make_splash.py (new); notes/spike.md (4, 10, 12 and 13 new),
CLAUDE.md, version.h (17). No CMakeLists.txt: the board stays.
- WHY (the owner 2026-12-16 18:25 - 18:58): build 16's book 495.3 s =
  1.61 MB/s; /64/stream 2.42 and /64/read 2.43, three times each -
  neither side alone the limit; "ok, do it" to the counters and the
  splash ("see the one we used for WebOS - that's OK if re-done for
  this device"). 19:00, for later: the WiFi set by QR code like the
  Zero's (13).
- NOW: the stream counts how often and how long core 0 found the ring
  empty and core 1 found it full, and core 1's time reading; printed
  after a link book, /N/card and /N/stream, and on the screen (10 lines
  now: the result 4). The splash from power-on until the WiFi is joined
  (the screen's first picture, screen_start() takes no lines now). The
  serial line "joining ..." no longer names the network.
- SEEN HERE: built for the three boards (and the Presto's by the
  extension's layout - the same .uf2), -Wall -Wextra, no warnings; the
  splash's codes decoded on the PC by the drivers' own loops (the
  Presto's at 240 and 480, the ResTouch's strip by strip) - the same
  pixels as the picture made.
- NOT SEEN: anything on the boards - the splash's colours on the
  panels, the counters' numbers.

Delivery 18 (on top of 17): A STATUS LINE ON THE SPLASH; THE WIFI
JOINED UNTIL IT WORKS. Files: spike/speedtest_c/main.c, presto_screen.c,
restouch_screen.c, screen.h; notes/spike.md (12, 13), CLAUDE.md,
version.h (18). No CMakeLists.txt: the board stays.
- WHY (the owner 2026-12-16 19:22, build 17 seen): "That looked very
  nice on startup - possibly add some status - important if WiFi not
  found when known. e.g. user has router problems".
- NOW: screen_splash(status) draws a line under the splash's shelf;
  main says "starting", "joining the WiFi", then each failed try's
  reason and number ("network not found, try 3", "router gave no
  address", "password refused", "joining failed", "no answer from
  WiFi") - from the link's own states, not the SDK's single timeout.
  It never gives up (was: five tries, then stopped); a link down 5 s
  while running brings the splash back, "WiFi lost - joining again",
  then the status lines.
- SEEN HERE: built for the three boards, -Wall -Wextra, no warnings; the
  status line drawn on the PC in the board's font at its place on both
  splashes (fits: 30 characters at 480 wide).
- NOT SEEN: any of it on a board - a router switched off at the start,
  a wrong password, the link lost while running and joined again.

Delivery 19 (on top of 18): A BOOK SENT WITHOUT THE COPY; "lwIP SRAM"
ON THE SCREEN; "CONNECTING TO WIFI". Files: spike/speedtest_c/card.c,
card.h, link.c, main.c, lwipopts.h, presto_screen.c, restouch_screen.c,
screen.h; notes/spike.md (10, 12, 13), CLAUDE.md, version.h (19). No
CMakeLists.txt: the board stays.
- WHY (the owner 2026-12-16 20:03 - 20:28): build 17's counters - 1.13
  MB/s, empty 0.0 s once, full 375.9 s 18902 times: the card waits for
  the sending; "It doesn't say SRAM you'll notice" (offered at 18:11,
  not done in 17 or 18); "'Connecting to WiFi' sounds better"; "They'll
  do" to the other lines.
- NOW: the link's /book and /N/card give lwIP the card's buffers without
  TCP_WRITE_FLAG_COPY; card_stream_get may hand out several, given back
  by card_stream_acked as the reader acknowledges them; a book not all
  acknowledged is aborted when its connection ends; MEMP_NUM_PBUF 32;
  a buffer taken only when lwIP has room. The screen's fourth line
  "screen still, lwIP SRAM" (PSRAM when PRESTO_LWIP_SRAM is off). The
  splash's lines in sentence case, "Connecting to WiFi", "WiFi lost -
  reconnecting", "Connection failed".
- SEEN HERE: built for the three boards (and the Presto's by the
  extension's layout - the same .uf2), -Wall -Wextra, no warnings;
  card.c's get, release and acked taken out and run on the PC through
  114 MB of random acknowledgements: every byte right when acknowledged,
  every buffer back.
- NOT SEEN: on the board - the book's speed without the copy, the
  counters after it, a reader stopping mid-book.

Delivery 20 (on top of 19): THE SPEED GRAPH. Files:
spike/speedtest_c/main.c, presto_screen.c, restouch_screen.c, screen.h;
notes/spike.md (10, 13), CLAUDE.md, version.h (20). No CMakeLists.txt.
- WHY (the owner 2026-12-16 20:42 - 20:44): build 19 "looked faster at
  the start but apears to have slowed down now"; "draw a graph of
  network speed at the end ... max Y = fastest transfer rate and X =
  time"; "Max speed may increase so the Y then needs recalculating".
- NOW: screen_set_graph(bars, n, labels) - a graph under the ten lines
  on both screens; main samples a link book's acknowledged bytes each
  second into up to 240 columns (pairs merged when full), redrawn each
  second scaled to the fastest column so far, kept at the end; the
  rates on the serial port at the end. Its arrays static (core 0's
  stack is 2 KB - StackSize 0x800 in the map).
- SEEN HERE: built for the three boards (and the Presto's by the
  extension's layout), -Wall -Wextra, no warnings; the graph's own code
  (graph_reset, graph_add, graph_show) taken out of main.c and run on
  the PC through a made-up 797 MB book that slows down: 137 columns of
  4 s, scaled to its 2.00; drawn as the Presto would show it.
- NOT SEEN: on the boards.

Delivery 21 (on top of 20): THE GRAPH'S MINIMUM. Files:
spike/speedtest_c/main.c; notes/spike.md (10, 13), CLAUDE.md, version.h
(21). No CMakeLists.txt.
- WHY (the owner 2026-12-16 20:46): "Maybe max + min values?"
- NOW: the graph's label "max N.NN  min N.NN" (the slowest column with
  time in it); both on the serial port's graph line.
- SEEN HERE: built for the three boards, no warnings; the graph's code
  run on the PC again - the made-up book's dip found (min 0.40).
- NOT SEEN: on the boards.

Delivery 22 (on top of 21): /grab AND /log. Files:
spike/speedtest_c/main.c, presto_screen.c, restouch_screen.c, screen.h;
notes/spike.md (10, 13, 14 new), CLAUDE.md, version.h (22). No
CMakeLists.txt.
- WHY (the owner 2026-12-16 20:50 - 20:56): build 19's book 1.15 MB/s
  - the copy was not the cause; "Create a /grab endpoint ... a proper
  image of the screen rather than me messing about with camera ... do a
  /log as well (nothing there yet - for later)".
- NOW: GET /grab on port 8000 - the screen as a 24-bit BMP made row by
  row (screen_grab_size, screen_grab_row: the Presto's read from its
  picture, the ResTouch's drawn again strip by strip - its panel cannot
  be read back); GET /log - "no log kept yet".
- SEEN HERE: built for the three boards, no warnings; start_grab and
  pump_grab run on the PC with the Presto's splash as the screen - the
  BMP opens with the same pixels; it found the HTTP header 2 bytes over
  its buffer (the blank line lost) - made 200, and a header that does
  not fit refused.
- NOT SEEN: on the boards; the ResTouch's grab at all (its drawing again
  is not run on the PC).

Delivery 23 (on top of 22): THE GRAPH'S FIRST BOOK MENDED. Files:
spike/speedtest_c/main.c; notes/spike.md (10, 13), CLAUDE.md, version.h
(23). No CMakeLists.txt.
- WHY (the owner 2026-12-16 21:04): "the graph has the same values for
  Max + Min - always = curent".
- NOW: graph_width_ms starts at 1000 and the first sample resets the
  graph (it was 0 until a second book: time / 0 = 0 on the RP2350, so
  one column held everything).
- SEEN HERE: built for the three boards, no warnings; the graph's code
  run on the PC WITHOUT graph_reset() first, as on the board: 137
  columns, max 2.00, min 0.40.
- NOT SEEN: on the board.
- LESSON: a PC check must start from the board's state at power-on,
  not from a tidy one.

Delivery 24 (on top of 23): A STOPPED BOOK SHOWN. Files:
spike/speedtest_c/link.c, link.h, main.c; notes/spike.md (10, 13),
CLAUDE.md, version.h (24). No CMakeLists.txt.
- WHY (the owner 2026-12-16 21:07 - 21:08): /grab of build 22 works;
  "No, I stopped it" - the screen kept "sending ..." after he stopped
  the download.
- NOW: link.c's book_ended_early - when the reader closes before the
  end, or the connection breaks (on_err) - prints it and calls the book
  callback as ended with have < total; main shows "stopped at N / M MB"
  and "R MB/s for S s", with the waits and the graph.
- SEEN HERE: built for the three boards, no warnings.
- NOT SEEN: on the board.

Delivery 25 (on top of 24): THE GRAPH'S COLOURS; A GENTLE /grab; THE
NO-COPY TRIAL. Files: spike/speedtest_c/CMakeLists.txt (the board line
pimoroni_presto, as the owner's commit has it - no Switch Board),
lwipopts.h, link.c, link.h, main.c, presto_screen.c, restouch_screen.c,
screen.h; notes/spike.md (10, 13), notes/toolchain.md, CLAUDE.md,
version.h (25).
- WHY (the owner 2026-12-16 21:13 - 21:24): the graph by /grab - 0.9 -
  1.6 MB/s from the start and holes (whole seconds of nothing), the
  first at his first grab; "yep" to colours and a gentle grab; "How
  much data are we sending each time?"; "circular buffer?". Found
  meanwhile: TX_SINGLE_PBUF makes every tcp_write copy - 19 did nothing.
- NOW: graph columns coloured (magenta lwIP short of memory, red a
  resend, blue the reader's window shut); "resent N shut N nomem N"
  live and at the end; lwIP's statistics on for TCP and the heap only;
  /grab keeps at most 3 packets unacknowledged; option SPEEDTEST_NO_COPY
  (TX_SINGLE_PBUF 0), the fourth line "copy" / "no copy"; lwipopts.h's
  wrong comment about the cyw43 driver put right.
- SEEN HERE: built for the three boards, the Presto's also with
  SPEEDTEST_NO_COPY=ON, -Wall -Wextra, no warnings; the graph's code run
  on the PC from power-on with made-up resends, a shut window and a
  memory shortage - each in its column after merging, the totals right.
  -DCMAKE_C_FLAGS tried and dropped (it replaces the SDK's flags).
- NOT SEEN: on the board - the colours of real holes, the no-copy build
  at all (TX_SINGLE_PBUF 0 is untried with this driver on a board).

Delivery 26 (on top of 25): NO GRAPH COLUMN LOST. Files:
spike/speedtest_c/screen.h, presto_screen.c, restouch_screen.c;
notes/spike.md (10, 13), CLAUDE.md, version.h (26). No CMakeLists.txt
(25's stays).
- WHY (the owner 2026-12-16 21:28): "some columns may get overwritten
  due to width of graph".
- NOW: SCREEN_GRAPH_MAX 224 (the Presto's graph width; the ResTouch's
  448 = 2 x); column_bar() - columns sharing a pixel shown as their
  lowest in the weightiest colour.
- SEEN HERE: built for the three boards and the no-copy Presto, no
  warnings; column_bar run on the PC: 224 on 224 (each itself), 224 on
  448, 240 on 224 (the old mapping skipped index 14 - its hole now
  shown), 10 on 224.
- NOT SEEN: on the boards.

Delivery 27 (on top of 26): /grab NOT SO GENTLE. Files:
spike/speedtest_c/main.c; notes/spike.md (10, 13), CLAUDE.md, version.h
(27). No CMakeLists.txt.
- WHY (the owner 2026-12-16 21:32): "slow grab?" (after 25's 3 packets).
- NOW: GRAB_IN_FLIGHT 8 packets (even - Windows' delayed acknowledgement
  of every second packet held each round's third).
- SEEN HERE: built for the three boards and the no-copy Presto, no
  warnings.
- NOT SEEN: on the board - how long a grab takes now.

Delivery 28 (on top of 27): /log KEPT. Files: spike/speedtest_c/main.c;
notes/spike.md (13, 14), CLAUDE.md, version.h (28). No CMakeLists.txt.
- WHY (the owner 2026-12-16 21:40): walking to another room for each
  timing by the router - "same for log when needed"; "Yep" to doing it
  now.
- NOW: a stdio driver (log_driver) beside USB's puts every printed line
  into an 8 KB ring; GET /log on port 8000 sends its last 8 KB from a
  whole line's start, at most GRAB_IN_FLIGHT unacknowledged.
- SEEN HERE: built for the three boards and the no-copy Presto, no
  warnings; the ring and /log's answer run on the PC - 160 bytes whole,
  and after 32 KB the last 8160 bytes, whole lines, the newest last.
- NOT SEEN: on the board.

Delivery 29 (on top of 28): /reset; THE LOG KEPT OVER IT. Files:
spike/speedtest_c/main.c; notes/spike.md (13, 14), CLAUDE.md, version.h
(29). No CMakeLists.txt (hardware_watchdog comes with pico_stdlib).
- WHY (the owner 2026-12-16 22:05): "a /reset endpoint would be useful
  as well to reboot the thing when needed rather than having to go pull
  plug + put back in".
- NOW: GET /reset - answered, the watchdog restarts the board 0.3 s
  later from the main loop; the log ring, its count and a mark in
  .uninitialized_data (__uninitialized_ram) - kept over a watchdog
  restart, emptied after a power cut; the first line says which.
- SEEN HERE: built for the three boards and the no-copy Presto, no
  warnings; the map: log_ring, log_written, log_magic in
  .uninitialized_data (0x20000110 on), apart from .bss.
- NOT SEEN: on the board - the restart, the log after it.

Delivery 30 (on top of 29): THE TIME BY NTP. Files:
spike/speedtest_c/clock.c, clock.h (new), main.c, lwipopts.h,
CMakeLists.txt (pico_lwip_sntp, clock.c; the board line pimoroni_presto
as before); notes/spike.md (13, 15 new), notes/handoff-fpcBookManager.md
(new - for fpcBookManager's session to take over), CLAUDE.md, version.h
(30).
- WHY (the owner 2026-12-16 22:12 - 22:19): "A N[T]P lookup would be
  useful ... it also applies to server"; "NTP can go in ASAP"; the time
  zone set on first boot - "Phone setting it is a good plan"; "Notes
  needed for fpc version I guess". Parental controls: "needs some
  thought" - not built.
- NOW: SNTP (pool.ntp.org, hourly) -> clock.c (UTC against
  time_us_64; local by a POSIX rule, the UK's by default); /log lines
  stamped; the screen's top line "... 22:16", kept to the minute.
- SEEN HERE: built for the three boards and the no-copy Presto, no
  warnings (one -Wrestrict caught: the minute's redraw copied
  last_doing onto itself); clock.c on the PC against Python's zone
  database, 2025 - 2028, five zones, none wrong; the log's stamps on the
  PC before and after the clock is set.
- NOT SEEN: on the board - NTP answering, the clock on the screen.

Delivery 31 (on top of 30): THE SESSION'S HANDOVER - notes only. Files:
notes/spike.md (10: tonight's comparison; 13), CLAUDE.md (the HANDOVER
block at the top of "Where things stand"), version.h (31).
- WHY (the owner 2026-12-16 22:25 - 23:33): build 28's book and its
  /log; the memory and card tests; build 16 and build 11 (rebuilt) at
  the same spot - the same firmware a quarter slower at night; the
  router's 2.4 GHz set to channel 1 by hand; "Session handover time".
- SEEN HERE: nothing to build but the version (built for the three
  boards, no warnings).

Delivery 32 (on top of 31): THE CLOCK FITTED. Files:
spike/speedtest_c/main.c, screen.h; notes/spike.md (13, 15), CLAUDE.md,
version.h (32). No CMakeLists.txt.
- WHY (the owner 2026-12-16 23:37, build 30's /grab): "time slightly
  misaligned in 30" - "23:3", its last digit cut.
- NOW: SCREEN_FIT 29 (screen.h said 30 fit); the top line "speedtest
  PicoPanel N" with the time at the right end of 29 (room for a 3-digit
  build); the other lines cut at 29.
- SEEN HERE: built for the three boards and the no-copy Presto, no
  warnings; the top line's layout run on the PC for builds 32, 100 and
  999, with and without the time - 29 characters each.
- SEEN ON THE BOARD (build 30): NTP answering. (Build 32 seen at 23:41
  - "speedtest PicoPanel 32  23:41", whole.)

Delivery 33 (on top of 32): THE HANDOVER PUT RIGHT - notes only. Files:
notes/spike.md (13), CLAUDE.md, version.h (33).
- WHY (the owner 2026-12-16 23:42): "And now the handover is wrong (just
  pushed)" - it said 17 - 31 were not committed and 32 not seen; he had
  pushed build 32 (a5d0c4b, "0.0.30") and it ran on the Presto.
- NOW: the HANDOVER's state as at 23:42, GitHub's head named and to be
  checked, not trusted; the WiFi setup renumbered 34.
- SEEN HERE: GitHub's head fetched - its files the same as delivery 32's.

Delivery 34 (on top of 33): THE MORNING'S COMPARISON - notes only.
Files: notes/spike.md (10: this morning's table; 13: the WiFi setup
renumbered 35; 14: a grab after a loop), CLAUDE.md, version.h (34).
- WHY (the owner 2026-12-17 09:28 - 10:11): the four-mode loop by the
  router - build 32, build 11's saved .uf2, build 32 again - with /log
  for both 32 runs; "grab is pointless owing to where test ends (result
  = garbled grab)"; an old screen.bmp taken for a new grab.
- IN SHORT: medians 1.5, 1.75, 1.7 - 17 - 32 cost nothing; 32's first
  run was a slow spell. A /grab during a timing is turned away (one
  connection at a time); the loop leaves the screen redrawing half -
  /1/still first, then /grab with -f and a new name (checked in
  main.c's on_accept and presto_screen.c; seen on the Presto 09:44).
- SEEN HERE: nothing to build but the version (the code is 32's).

Delivery 35 (on top of 34): THE WATCHDOG; A CRASH RESTARTS; A SILENT
READER GIVEN UP; REFUSALS LOGGED. Files: spike/speedtest_c/main.c,
link.c, screen.h, presto_screen.c, restouch_screen.c; notes/spike.md
(10: the morning's books; 13: the WiFi setup renumbered 36; 16 new),
notes/handoff-epubunum.md (new), notes/toolchain.md (a script sets its
own $cm), README.md, CLAUDE.md, version.h (35). No CMakeLists.txt.
- WHY (the owner 2026-12-17 10:49 - 11:13): "PicoPanel doesn't respond
  to a Cancel properly" - the /log showed the panel letting go and the
  reader fetching out of sight (spike.md 16); then the reader reloaded
  mid-book and the Presto went black and off the network until a power
  cut, the log lost. 11:25: his build script's "$cm" empty.
- NOW: main.c - crash_isr in the SRAM vector table (over the vendored
  crash.c's lock-up), the core, pc, lr and CFSR in watchdog scratch 0 -
  3, then a restart; watchdog_enable(8 s), fed by the main loop and the
  joining loops only while core 1's count moves (3 s); where each core
  was kept in uninitialized SRAM (core0_at, screen_core1_at); the start
  line says why ("restarted by /reset", "after A CRASH on core N: pc
  ...", "CORE 1 STOPPED at ...", "THE MAIN LOOP STOPPED at ..."); port
  8000's connection given up after 30 s still with bytes unacknowledged
  or its request not come (finish_conn(true)); a failed start after the
  watchdog begins left to it (start_failed). link.c - a connection
  still for 30 s aborted (end_conn(c, true)), a book's end said "given
  up"; answer_error logs every refusal (method and path, never the
  query - a link-1 token can be in it); a book asked while the stream
  is busy logs what holds it and how long since its last
  acknowledgement. screen.h and both screens - core 1's beat count and
  its place (CORE1_AT_*).
- SEEN HERE: built for pimoroni_presto, pimoroni_pico_plus2_w_rp2350,
  pico2_w and the no-copy Presto, -Wall -Wextra, no warnings; the map:
  core0_at, core1_at and the log ring in .uninitialized_data; crash_isr
  disassembled as meant (MSP/PSP by EXC_RETURN bit 2, the frame checked
  inside SRAM); the vector table is SRAM's (the SDK's ram_vector_table,
  core 1 launched with the same VTOR); req_path run on the PC - a
  ?token=... never in its output.
- NOT SEEN: anything on a board - a crash caught, a watchdog restart,
  the give-up, a refused book's lines. What killed build 32 is not
  known.

Delivery 36 (on top of 35): A BOOK HELD FOR THE STREAM. Files:
spike/speedtest_c/link.c; notes/spike.md (13: the WiFi setup
renumbered 37; 16: build 35 at the desk, delivery 36),
notes/handoff-epubunum.md, README.md, CLAUDE.md, version.h (36). No
CMakeLists.txt.
- WHY (the owner 2026-12-17 11:39, the SHIELD's debug log and the
  panel's /log, "Panel is doing nothing"; 11:41 "y"): the reader's
  background preparation of one book (512 KB blocks) took the card's
  stream 0.1 s before his Download of another - 503, and the reader did
  not retry.
- NOW: link.c's do_book keeps the query of a /book asked while the
  stream is busy (held_query, malloc'd; the connection marked answered
  so more of its bytes are not looked at); link_poll sends it once the
  stream is free, or answer_error 503 after BOOK_HOLD_MS (5 s); each
  said in the log. free_conn frees a held query (a reader closing while
  held).
- SEEN HERE: built for pimoroni_presto, pimoroni_pico_plus2_w_rp2350,
  pico2_w and the no-copy Presto, -Wall -Wextra, no warnings.
- NOT SEEN: on a board - a held book sent, a hold running out.

Delivery 37 (on top of 36): BUILD 36'S FIRST RUN - notes only. Files:
notes/spike.md (13: the WiFi setup renumbered 38; 16), notes/
handoff-epubunum.md (4 new), CLAUDE.md, version.h (37).
- WHY (the owner 2026-12-17 11:49, both logs and two pictures): a
  Download, the reader's block read held 4.6 s and sent, a Cancel seen
  by the panel in a second - and the reader's Cancel ending 60.1 s
  later, its Download hidden for that minute.
- SEEN HERE: nothing to build but the version (the code is 36's).

Delivery 38 (on top of 37): THE GRAPH'S TRUE MAX; NOON'S NO-COPY RUN.
Files: spike/speedtest_c/main.c; notes/spike.md (10: the no-copy run
and the max; 13: the WiFi setup renumbered 39), CLAUDE.md, version.h
(38). No CMakeLists.txt.
- WHY (the owner 2026-12-17 12:10 - 12:19): "it still hit 1.72" - the
  graph's max fell to 1.6 as the columns merged; the no-copy build's
  loop and book; "What's next cos we've got our weekly shopping
  delivery very soon".
- NOW: graph_peak - the best stretch between two samples of 0.5 s or
  more, reset with the graph - is the graph's "max" on the screen and in
  /log ("max 1.72 - the best second; columns low - high"), and the
  scale its bars are drawn to.
- SEEN HERE: built for pimoroni_presto, pimoroni_pico_plus2_w_rp2350,
  pico2_w and the no-copy Presto, -Wall -Wextra, no warnings; the
  graph's code run on the PC with a made-up book (spike.md 10).
- NOT SEEN: on a board.

Delivery 39 (on top of 38): STREAMING FIRST; THE CARD WATCHED AND
FORMATTED; NO-COPY SETTLED. Files: spike/speedtest_c/card.c, card.h,
main.c, link.c, link.h; notes/spike.md (10: no-copy finished; 13: the
WiFi setup renumbered 40; 17 new), notes/handoff-epubunum.md (0 new),
README.md, CLAUDE.md (the STREAMING FIRST rule), version.h (39). No
CMakeLists.txt.
- WHY (the owner 2026-12-17 13:36 - 13:44): "streaming is" the main
  focus, the card the way books get on; "detect non-Fat32 media being
  inserted and have the ability to format the card as Fat32"; two
  spare 128 GB exFAT cards to test with. 13:44: no-copy's second loop
  and book.
- NOW: card.c - the slot's state (empty, mounted, unusable) and its
  words (card_state); card_watch (the driver's sd_test_com; the volume's
  serial read again while mounted); name_card (the first sector and the
  first partition's boot sector named); card_format (f_mkfs FAT32, two
  FATs, 32 KB clusters from 8 GB; then mounted); card_start now mounts
  through mount_card. main.c - the slot looked at every 3 s when the
  card is idle (CORE0_AT_CARD); start_link when a card comes if none was
  there at power-on; card_changed (the screen's line; the link started
  or link_card_changed); /format and /format/NNNN (the code on the
  screen only, 60 s, one try); do_format with the watchdog off. link.c
  - link_card_changed (the id and pairings written to the new card).
- SEEN HERE: built for pimoroni_presto, pimoroni_pico_plus2_w_rp2350,
  pico2_w and the no-copy Presto, -Wall -Wextra, no warnings; name_card
  run on the PC with made-up sectors (exFAT with and without an MBR,
  NTFS, GPT, Linux, blank, a damaged FAT32, a bare partition type) -
  each named as meant.
- NOT SEEN: on a board - the slot's test on the Presto, a card taken out
  or put in, the format and its time, Windows reading the card after.

Delivery 40 (on top of 39): THE FORMAT'S FAILURE MADE TO SPEAK. Files:
spike/speedtest_c/card.c; notes/spike.md (13: the WiFi setup
renumbered 41; 17), CLAUDE.md, version.h (40). No CMakeLists.txt.
- WHY (the owner 2026-12-17 14:44, /log): a Steam Deck card (GPT) named
  right; /format/NNNN - "card: format failed (FatFs 1)" 15 s in, nothing
  more: the vendored driver's messages go to a weak do-nothing
  put_out_error_message without USE_PRINTF.
- NOW: card.c - put_out_error_message and put_out_info_message print
  ("card driver: ..."); card_format sets sd_timeouts.sd_command to 10 s
  for the format (put back after), tries f_mkfs twice, and reads the
  first sector after a failure.
- SEEN HERE: built for pimoroni_presto, pimoroni_pico_plus2_w_rp2350,
  pico2_w and the no-copy Presto, -Wall -Wextra, no warnings; the map:
  our put_out_error_message (T), sd_timeouts (V, SRAM).
- NOT SEEN: on a board.

Delivery 41 (on top of 40): THE FORMAT'S WRITES WATCHED. Files:
spike/speedtest_c/card.c; notes/spike.md (13: the WiFi setup
renumbered 42; 17), CLAUDE.md, version.h (41). No CMakeLists.txt.
- WHY (the owner 2026-12-17 14:48 - 14:53): build 39 on the exFAT card -
  named right, the format failed at 17 s; build 40 - 22.8 s a try, no
  "card driver:" line at all.
- NOW: card.c - format_write stands in card.write_blocks during
  card_format: the driver's write, its sync every FORMAT_SYNC_SECTORS
  (1 MB) on try 1 and after every write on try 2, each write timed,
  progress each 8 MB, a refusal said with the driver's error code.
- SEEN HERE: built for pimoroni_presto, pimoroni_pico_plus2_w_rp2350,
  pico2_w and the no-copy Presto, -Wall -Wextra, no warnings.
- NOT SEEN: on a board.

Delivery 42 (on top of 41): THE FORMAT MENDED; A CARD'S OWN ID. Files:
spike/speedtest_c/card.c, link.c, link.h; notes/spike.md (13: the
WiFi setup renumbered 43; 17), CLAUDE.md, version.h (42). No
CMakeLists.txt.
- WHY (the owner 2026-12-17 15:03, build 41's log): try 1 failed with
  no write refused, try 2 formatted - the driver's sd_spi_sectors sends
  CMD9 with an open multi-block write (read in its code); the log also
  showed a new id made on the formatted card - and 39's link_card_
  changed would have written it over a card put back.
- NOW: card.c - format_sync_sectors 1 on both tries. link.c -
  link_card_changed loads a card's own settings when it has a file
  (sessions cleared when the id changes), else writes ours.
- SEEN HERE: built for pimoroni_presto, pimoroni_pico_plus2_w_rp2350,
  pico2_w and the no-copy Presto, -Wall -Wextra, no warnings.
- NOT SEEN: on a board.

Delivery 43 (on top of 42): THE CARD FILLED AND CHECKED. Files:
spike/speedtest_c/fill_pattern.h (new), card.c, card.h, main.c, link.c;
tools/verify_fill.c (new); notes/spike.md (13: the WiFi setup
renumbered 44; 18 new), README.md, .gitignore (*.exe), CLAUDE.md,
version.h (43). No
CMakeLists.txt. verify_fill.exe sent beside the zip, not in the
repository (built from tools/verify_fill.c).
- WHY (the owner 2026-12-17 15:16): the card written to capacity with
  content no fake card could return by mistake, and "a simple little
  command-line Windows app to verify" it - "Pick your language".
- NOW: fill_pattern.h - a block from the seed and its number. card.c -
  card_fill_start (new or resumed from FILL.TXT and the last file),
  card_fill_step (32 KB a time; 2 GB files; f_sync each 256 MB; the
  card full: FILL.TXT "complete"), card_fill_stop, card_filling,
  card_fill_progress; card_stream_busy() true while filling. main.c -
  /fill, /fill/stop; a step each time round the main loop, the screen
  each 2 s. link.c - a book asked while filling: 503. tools/
  verify_fill.c - every block compared, each fault named, exit 0 / 1 /
  2.
- SEEN HERE: the firmware built for pimoroni_presto, pimoroni_pico_
  plus2_w_rp2350, pico2_w and the no-copy Presto, -Wall -Wextra, no
  warnings; verify_fill built for Windows (MinGW-w64, -Wall -Wextra, no
  warnings) and on Linux, and run against a test fill written the way
  card.c writes (spike.md 18) - every fault named.
- NOT SEEN: /fill on the Presto; verify_fill.exe on Windows.

Delivery 44 (on top of 43): THE DIRTY MARKERS; A CARD THAT WILL NOT
START. Files: spike/speedtest_c/card.c; notes/spike.md (13: the WiFi
setup renumbered 45; 17), CLAUDE.md, version.h (44). No CMakeLists.txt.
- WHY (the owner 2026-12-17 15:31 - 15:42): a card that answered but
  timed out starting, not tried again; a card formatted here, Windows:
  "scan and fix?", fsutil "Dirty", chkdsk "no problems"; "we need a
  mount/unmount".
- NOW: card.c's mount_card reads FAT[1] (bits 27 and 26) and the boot
  sector's byte 0x41 and says clean or DIRTY - reads only; card_watch
  tries a card that answers but will not start 3 times (START_TRIES_
  MAX), then leaves it until it is taken out.
- SEEN HERE: built for pimoroni_presto, pimoroni_pico_plus2_w_rp2350,
  pico2_w and the no-copy Presto, -Wall -Wextra, no warnings.
- NOT SEEN: on a board.

Delivery 45 (on top of 44): 1024 BOOKS. Files: spike/speedtest_c/card.c,
card.h, link.c; notes/spike.md (13: the WiFi setup renumbered 46; 17),
CLAUDE.md, version.h (45). No CMakeLists.txt.
- WHY (the owner 2026-12-17 15:56 - 15:59): 72 GB of books copied onto
  the card - "There will be > 64".
- NOW: card.h CARD_BOOKS_MAX 1024; card.c's books in PSRAM (.psram_
  uninitialised.books; psram_is_available checked; books_cut said);
  link.c - /books counted, then sent a book at a time (list_next,
  list_count, pump_list; on_sent does not close while a list is going).
- SEEN HERE: built for pimoroni_presto, pimoroni_pico_plus2_w_rp2350,
  pico2_w and the no-copy Presto, -Wall -Wextra, no warnings; the map:
  books 240 KB at 0x11000000 (PSRAM), .bss 15 KB smaller; the list's
  pieces checked on the PC (spike.md 17).
- NOT SEEN: on a board - the PSRAM list, /books to the SHIELD.

Delivery 46 (on top of 45): THE CARD'S BOOKS IN SQLITE. SWITCH BOARD
AGAIN (CMakeLists.txt changed: the sqlite3 library, catalog.c,
sqlport.c; the board line pimoroni_presto as before). Files:
lib/sqlite/ (new: sqlite3.c, sqlite3.h, VENDORED.txt); spike/
speedtest_c/sqlport.c, sqlport.h, catalog.c, catalog.h (new),
CMakeLists.txt, card.c, card.h, link.c, link.h, main.c, clock.c,
clock.h; notes/spike.md (13: the WiFi setup renumbered 47; 19 new),
README.md, CLAUDE.md, version.h (46).
- WHY (the owner 2026-12-17 16:04 - 16:20): 1024 books too few for a
  1 TB card; "use BSON or SQLite"; SQLite chosen ("production quality
  and highly maintained ... permits encryption"); C or C++ both fine.
- NOW: sqlport.c - the VFS over FatFs (card_lock, SRAM bounce buffer and
  FILs, truncate synced), memsys5 in 4 MB of PSRAM, sqlport_call's own
  16 KB stack with MSPLIM, the watchdog fed at each read and write;
  catalog.c - the catalogue, its scan (CAT_DEPTH 8, CAT_STEP 32 a
  step), rebuilt when damaged; card.c - card_lock/unlock (an SDK mutex;
  core 1's f_read under it), the PSRAM list and scan() gone, mount opens
  the catalogue, the timed file its biggest; link.c - /books from the
  catalogue in two walks, /book by catalog_find, link_listing; main.c -
  the scan stepped (not while listing or formatting), its progress on
  the screen; clock.c - clock_utc_us.
- SEEN HERE: built for pimoroni_presto, pimoroni_pico_plus2_w_rp2350,
  pico2_w and the no-copy Presto, no warnings; the extension's layout -
  the same .uf2; the map (spike.md 19); the PC check, 7 parts, all
  passed (spike.md 19).
- NOT SEEN: on a board.

Delivery 47 (on top of 46): THE RESTOUCH'S CARD; THE CATALOGUE'S
MEMORY. SWITCH BOARD AGAIN (CMakeLists.txt changed: the card, link and
SQLite for the W boards; the board line pimoroni_presto as before).
Files: spike/speedtest_c/CMakeLists.txt, card.c, card.h, catalog.c,
main.c, restouch_screen.c, sqlport.c, sqlport.h; notes/handover.md
(new), notes/spike.md (13: the WiFi setup renumbered 48; 19: the
boards' results, the C heap's figure put right; 20 new),
notes/toolchain.md, README.md, CLAUDE.md, version.h (47). Beside the
zip: pico-build-restouch.ps1 (the owner's build script for the
ResTouch boards - not in the repository: it names his own folders).
Not run here (no PowerShell).
- WHY (the owner 2026-12-17 16:58 - 17:12): "ResTouch needs some more
  work to bring it in line with 45 - SD Card?"; then "next", the Presto
  on its fill.
- NOW: card.c - the ResTouch's card on SPI1 (10, 11, 12, CS 22);
  card_bus_init/take/give share the driver's spi_t mutex and keep the
  card's clock; restouch_screen.c - each strip sent on its own under
  the bus (its window, its clock), core 1 reads the card ahead; main.c
  - card_bus_init before the screen, CHUNK 8 KB everywhere, the failed
  scan's screen line; card.h - CARD_SLOTS per board (3 on the Pico 2
  W); sqlport.c - SQL_PSRAM 0 on the Pico 2 W: 40 KB pool in SRAM,
  lookaside off, a page-slot pool, 1 KB pages (sqlport_page_max),
  memory statistics on, the cache a quarter of the pool
  (sqlport_cache_kb); catalog.c - the found bitmap and SQL found(),
  the page size checked at the open, the scan's clock from its first
  step, a failed scan rolled back with the catalogue kept, an open
  failure not damage leaves the file, the count 0 when closed.
- SEEN HERE: built for pimoroni_presto, pimoroni_pico_plus2_w_rp2350,
  pico2_w and the no-copy Presto, -Wall -Wextra, no warnings; the
  extension's layout - the same .uf2; SRAM left: Presto 30 KB (as 46),
  Plus 2 W 54 KB, Pico 2 W 14 KB; the PC checks of spike.md 20, all
  passed.
- NOT SEEN: anything on the ResTouch.

Delivery 48 (on top of 47): THE CARD READ BETWEEN STRIPS; THE PICTURE
TURNED. SWITCH BOARD AGAIN (CMakeLists.txt changed: the option
PICOPANEL_ROTATE_180; the board line pimoroni_presto as before). Files:
spike/speedtest_c/CMakeLists.txt, restouch_screen.c; notes/spike.md
(13: the WiFi setup renumbered 49; 20: the ResTouch's results),
notes/toolchain.md (47's script failed - why; the two scripts),
notes/handover.md, README.md, CLAUDE.md, version.h (48).
- WHY (the owner 2026-12-17 18:02 - 18:29): "can I rotate the screen
  180?"; "The draw caused the speed to plummet" - 0.3 MB/s in DRAW.
- NOW: restouch_screen.c - card_core1_step between every two strips
  (the bus free), LCD_MADCTL 0x28 or 0xE8 (RESTOUCH_ROTATE_180);
  CMakeLists.txt - option PICOPANEL_ROTATE_180 (OFF).
- SEEN HERE: built for pimoroni_presto, pimoroni_pico_plus2_w_rp2350,
  pico2_w and the no-copy Presto, and the Plus 2 W turned, -Wall
  -Wextra, no warnings; the turned build's define seen in its flags.
- NOT SEEN: on a board.

Delivery 49 (on top of 48): THE MEMORY TEST GENTLE BESIDE A BOOK; WHY
A CALL WAS REFUSED. No CMakeLists.txt (no Switch Board). Files:
spike/speedtest_c/main.c, link.c; notes/spike.md (13: the WiFi setup
renumbered 50; 20: 47's /log to 18:52, delivery 49),
notes/handoff-epubunum.md (5 new), notes/handover.md, README.md,
CLAUDE.md, version.h (49).
- WHY (the owner 2026-12-17 18:54 - 21:53): build 47's /log to 18:52
  and a /grab; "y" to the two changes offered from it. The log: nomem
  only in the two columns of /1/draw's and /1/still's 1 MB beside the
  book, none at the /grabs (held to 12 KB since 25); three /slice
  refused "not paired" with nothing to say why. 22:07: "Ignore no-copy
  for builds" - the delivery rule now three firmwares (above; the zip
  sent again with it).
- NOW: main.c pump - while card_stream_busy and not filling, the memory
  test at most GRAB_IN_FLIGHT unacknowledged, conn.gentle set, the
  result line ends "- held gentle beside a book, not the WiFi's own
  speed"; alone, as before. link.c - check_call puts the failure itself
  in refused_detail (an id's first 8 characters at most, no secret),
  answer_error prints it after the reader's reason and clears it; the
  reader's answer unchanged.
- SEEN HERE: built for pimoroni_presto, pimoroni_pico_plus2_w_rp2350,
  pico2_w and the no-copy Presto, -Wall -Wextra, no warnings; both new
  texts in each .elf; 136 bytes more SRAM (the Pico 2 W's heap).
- NOT SEEN: on a board - nomem with /1/draw beside a book, the refusal
  lines (not exercised on the PC either).

Delivery 50 (on top of 49): THE HANDOVER FOR A CODE REVIEW; 49'S RUNS.
Notes only (no CMakeLists.txt). Files: notes/handover.md (written
anew - a code review first), notes/spike.md (13: the WiFi setup
renumbered 51; 20: build 49's DRAW and STILL books), notes/handoff-
epubunum.md (6 new: books moved between servers hidden), CLAUDE.md,
version.h (50).
- WHY (the owner 2026-12-17 23:26 - 23:39): 49's DRAW and STILL books
  (/log and /grab); 23:31 "removing books from one server and adding
  them to another can hide them from reader - needs investigation";
  23:39 "also write a handover - I want Fable to do Code Review".
- NOW: the handover's first section is the review's brief - what is in
  it (our code, not lib/), where to look hardest (two cores, untrusted
  input, pairing, memory, the card, staying up, numbers - areas, not
  findings), how to report (findings first in notes/code-review.md,
  the owner chooses the fixes).
- SEEN HERE: the three firmwares built, -Wall -Wextra, no warnings (the
  code as 49's; version.h only).
- NOT SEEN: nothing new to see on a board.

Delivery 51 (on top of 50): THE CODE REVIEW AND ITS FIXES. SWITCH BOARD
(CMakeLists.txt changed). Files: notes/code-review.md (new),
spike/speedtest_c/main.c, link.c, link.h, card.c, card.h, catalog.c,
sqlport.c and sqlport.h (comments only), CMakeLists.txt; notes/spike.md
(13: the WiFi setup renumbered 52; 21 new), notes/handover.md,
README.md, CLAUDE.md, version.h (51).
- WHY (the owner 2026-12-17 23:39 "I want Fable to do Code Review";
  2026-12-18 00:07, to the short list: "fix all"). The findings, how
  each is known and what was left for the product: notes/code-review.md.
  One zip for the review and its fixes - he had chosen before the
  review's own zip was made.
- NOW: main.c - conn.stream_mine (a stream stopped only by the
  connection that started it); the card asked before card_open;
  conn.serial and pair_asker (a pairing's answer only to its asker);
  the main loop pumps an answer with nothing in flight, the stall check
  covers a body not all given; stack_guard (MSPLIM at core 0's stack
  bottom), crash_isr takes the limit off first, the restart's line says
  "A STACK OVERFLOWED" for CFSR bit 20; show_status, post_status,
  read_step, report and the answer functions never inlined,
  stream_waits prints directly; NTP's time starts and sets the SDK's
  always-on timer (the vendored get_fattime reads it), TZ set to
  clock.h's rule. card.c - card_stream_busy counts core 0's open file,
  card_stream_start_at refuses over it; card_write_text by "<path>.new"
  and a rename, card_read_text takes a .new left alone. link.c - only a
  settings file with a valid id is taken at a card's change
  (settings_has_id, take_settings); is_token; link_poll pumps an answer
  or list with nothing in flight; the book's line printed directly;
  check_call, do_info, do_books, do_book never inlined. catalog.c -
  leave_out: paths and names too long and folders too deep counted and
  named in /log. CMakeLists.txt - PICO_STACK_SIZE=0x1000.
- NOT CHANGED, on purpose (code-review.md 2): port 8000's calls with no
  code (/fill, /reset) - the spike's decision; /info's sessions - the
  link's text is epubunum's; CARD_BOOK_PATH and FF_LFN_BUF - SRAM.
- SEEN HERE: the three firmwares built (gcc 13.2), -Wall -Wextra, no
  warnings; in each .elf core 0's stack 0x20081000 - 0x20082000, core
  1's 0x20080000 - 0x20081000, crash_isr's first instructions the
  limit's; 16 bytes more SRAM (the Pico 2 W's heap). On the PC, with
  the real FatFs and our ffconf.h on a FAT32 image in memory: the text
  file's write cut at each point and on a full card, the settings, token
  and 8.3-name checks - all right. The stack reckoned from
  -fstack-usage: 1.7 KB at a book's end (3.1 before), 2.4 KB at its
  worst.
- NOT SEEN: anything on a board - above all that it starts with the
  stack limit set, and the always-on timer started from NTP (new on
  these boards); the two stream faults were read in the code, never
  made to happen. NOT DONE: the build by the extension's layout (the
  workspace refused the made-up home folder it needs) - CMakeLists.txt
  changed below the extension's block only.

Delivery 52 (on top of 51): BUILD 51'S FIRST START; A WEAK SIGNAL IS A
REAL PLACEMENT. Notes only (no CMakeLists.txt - no Switch Board).
Files: CLAUDE.md (MEASURING's rule; this), notes/spike.md (13: the WiFi
setup renumbered 53; 21: build 51 on the Plus 2 W), notes/handover.md,
version.h (52).
- WHY (the owner 2026-12-18 00:26 - 00:43): his three PowerShell
  scripts asked about - unchanged (they pass -DPICO_BOARD themselves;
  the stack's size is in CMakeLists.txt); 00:30 his map's line
  "0x20081000 __StackBottom"; 00:32 the Plus 2 W's /log on build 51;
  00:42 the correction of "not for timings" (the rule's words above);
  00:43 "Add this as a notes-only zip for the next session".
- NOW: MEASURING says a weak signal is a real placement and the harder
  test; spike.md 21 has the first start's log and what it does and
  does not show; the handover says what is still to be run.
- SEEN HERE: the three firmwares built, -Wall -Wextra, no warnings
  (the code as 51's; version.h only).
- NOT SEEN: nothing new - the log is the owner's.

Delivery 53 (on top of 52): A DOWNLOAD THAT KEEPS NOTHING - ASKED OF
THE READERS; /slice FOR THE READERS THAT ONLY STREAM. Notes only (no
CMakeLists.txt - no Switch Board). Files: notes/handoff-epubunum.md (7
new), notes/handover.md (Open: /slice first), notes/spike.md (13: the
WiFi setup renumbered 54), CLAUDE.md, version.h (53).
- WHY (the owner 2026-12-18 00:49): the Ember32 TV "will not be able
  to download an antire 800M book ... simulate a download - i.e. do
  everything but store it"; 00:52, to the offer of a note for
  epubunum: "Yes, in fact this apploes to other builds as well such as
  WebOS, Vega and possibly TVOS which are their own repos".
- NOW: handoff-epubunum.md 7 - what the reader does today about room
  (read in epubunum at 3d47395: 1 GiB left free; about 1.8 GiB free
  for Download book of the 798 MB book, about 2.6 for the cache's
  copy; the "other" readers keep none), what is asked (a whole-book
  fetch that keeps nothing, the same calls, logged as a download; the
  same in ReaderTVOS, ReaderVega and a web reader, each its own
  repository's to take), the measure with no code (the panel's /log
  times each block), and what it shows up here: no /slice, so no sound
  for a reader that keeps no copy.
- SEEN HERE: epubunum's notes and uStreamBook.pas read, not run; the
  three firmwares built, -Wall -Wextra, no warnings (the code as 51's;
  version.h only).
- NOT SEEN: the Ember32's free space; what a reader does when /slice
  answers 404.

Delivery 54 (on top of 53): BUILD 51'S FIRST BOOK. Notes only (no
CMakeLists.txt - no Switch Board). Files: notes/spike.md (4: the
result; 13: the WiFi setup renumbered 55; 21: the run), notes/
handover.md, CLAUDE.md, version.h (54).
- WHY (the owner 2026-12-18 00:54): his /log and /grab - "a run at Desk
  with -67dBm"; 00:57 "y" to its going into spike.md, and
  "picopanel-link.txt was deleted prior to this run to re-link".
- NOW: spike.md 4 has the result as its place's own (797 MB in 972.8 s
  = 0.86 MB/s, rssi -67, resent 201, nomem 0); 21's end the run - no
  restart through the book's end (the deepest stack path, with the
  limit), one clean transfer, the card as 49's, the graph's columns
  counted (91 of 122 with a resend: 0.82 against 1.00 without), what it
  does not show; and that this start's log has picopanel-link.txt
  there (the same id, 3 pairings), so 51's empty-file case is still to
  try - a deleted file is not that case.
- SEEN HERE: the log's graph line counted by a script; the three
  firmwares built, -Wall -Wextra, no warnings (the code as 51's;
  version.h only).
- NOT SEEN: nothing new - the log and the picture are the owner's. Not
  known: which reader; when the file was deleted.

Delivery 55 (on top of 54): THE EMPTY-FILE TEST'S FIRST TRY - THE
PAIRINGS LOST; THE TEST WRITTEN WHOLE. Notes only (no CMakeLists.txt -
no Switch Board). Files: notes/spike.md (13: the WiFi setup renumbered
56; 21: the try, the test), notes/handover.md, CLAUDE.md (the rule;
this), version.h (55).
- WHY (the owner 2026-12-18 01:01 - 01:25): "a prior run" (when
  picopanel-link.txt had been deleted - 54's "to ask" answered); 01:22
  the file emptied for 51's test; 01:23 "switched it off to do card
  stuffm back on with no card then put card in"; 01:24 "If instructions
  were clear I would have done it right"; 01:25 "I'll run that test in
  the morning". Not asked for as a zip: made so that the morning's
  session, or his own reading, starts from the right notes.
- NOW: spike.md 21 - what the session had written and left out (power
  on throughout; a copy first), what the code does in what he did (a
  new id, no pairings - not seen in a /log), the test in seven steps
  with the copy and the way back; the handover says so first of all;
  CLAUDE.md has the rule for any test that can destroy something.
- SEEN HERE: the three firmwares built, -Wall -Wextra, no warnings (the
  code as 51's; version.h only).
- NOT SEEN: the panel's /log after the card went in - what it has now
  is by the code, not seen.

Delivery 56 (on top of 55): A NAME OF ITS OWN FOR EACH PANEL, A NICK;
503 WITH NO CARD. No CMakeLists.txt - no Switch Board. Files:
spike/speedtest_c/link.c, link.h, main.c; notes/spike.md (13: the WiFi
setup renumbered 57; 21: the morning's results; 22 new),
notes/handoff-epubunum.md (8 new), notes/handover.md,
notes/code-review.md (7 new), README.md, CLAUDE.md, version.h (56).
- WHY (the owner 2026-12-18): 08:44 "Test completed and passed" (51's
  empty-file test, as written in 55); 08:46 "No .new file date set
  correctly. Note - the sqlite db files have no dates at all when seen
  in windows explorer"; 08:57 "The db is timestamped after adding a
  book" and "every ejection/insertion cycle causes the reader to
  re-fetch the books even if none have changed - makes me wonder if its
  recorded each book multiple times"; 09:04 "if you have multiple
  PicoPanels they are all listed as PicoPanel, there is no way to
  rename them ATM"; 09:06, to the offer of both changes with "changing
  the name breaks existing pairings": "breaking pairings isn't an issue
  at this stage so go ahead".
- NOW: link.c - my_name ("PicoPanel-" and the last four digits of the
  id; made at the link's start and when a card's settings are taken) in
  the announcement, /info, X-Link-Client and the pairing calls, where
  the constant "PicoPanel" was; my_nick (32 bytes; no control
  character, quote or backslash - nick_clean), "nick" in the
  announcement and /info only when given, a "nick ..." line in
  picopanel-link.txt, link_nick_set and link_names; answer_no_card -
  /books and /book 503 "no card in the panel now - its books are not
  gone" when no catalogue is open, in the log once for each time the
  card is away. main.c - /nick, /nick/TEXT, /nick/ on port 8000.
- NOT CHANGED: what /books lists (no book id, no hash - the owner's
  work on the reader's library store comes first; handoff 8).
- SEEN HERE: the three firmwares built, -Wall -Wextra, no warnings; 60
  bytes more SRAM (the Presto's .elf). On the PC, the code's own nick_clean and
  name_from_id and the announcement's line: nicks with quotes,
  backslashes, control characters, blanks at the ends, 40 ASCII, 18 e-
  acute and 12 CJK characters (cut at 32 bytes, never inside a
  character); each announcement read as JSON by Python, 147 bytes the
  longest of the 240. The stack reckoned for /nick/TEXT: 2.7 KB of the
  4 (the settings written under it) - the deepest path now.
- NOT SEEN: anything on a board or with a reader - that a reader pairs
  with the new name, shows the nick, and keeps its books through a card
  taken out and put back. What the reader does with a 503 to /books is
  read in Link-protocol.md 7, not tried.

Delivery 57 (on top of 56): THE PANEL'S UNDATED FILES DATED ONCE THE
TIME IS KNOWN. No CMakeLists.txt - no Switch Board. Files:
spike/speedtest_c/card.c, card.h, main.c, ffconf.h (FF_USE_CHMOD 1);
notes/spike.md (13: the WiFi setup renumbered 58; 23 new),
notes/handover.md, notes/code-review.md (7), README.md, CLAUDE.md,
version.h (57).
- WHY (the owner 2026-12-18 09:14, to "files written at power-on
  before NTP answers get no date"): "Yes, do that - it's why DB is
  undated obviously".
- NOW: card.c's card_date_files - each FILE in the card's top folder
  whose name begins "picopanel-" and whose date is 0 gets now's, by
  FatFs's f_utime (ffconf.h: FF_USE_CHMOD 1 - ours to set); -1 while
  there is no card, a stream is going or the time is not known. main.c
  - dates_due, true from the start and at each card put in; asked in
  the slot's 3 s look, once the catalogue's scan is over, until the
  look has been made with the time known. /log: "card:
  /picopanel-books.db had no date - dated now".
- ONLY "modified": FatFs has no call that writes "created" - Windows'
  "Date created" stays empty for a file made before the time was known.
- SEEN HERE: the three firmwares built, -Wall -Wextra, no warnings. On
  the PC, the code's own card_date_files with the real FatFs and our
  ffconf.h on a FAT32 image in memory: nothing done while the time is 0;
  then three undated files dated - one of them open for writing, as
  SQLite has the catalogue - a dated file, a book and a folder left
  alone; the open file written afterwards whole and dated by that
  write; nothing done while a stream goes.
- NOT SEEN: anything on a board. To see: a power-on with the card in,
  NTP's "time:" line, then within some seconds "card: ... had no date
  - dated now" for the catalogue (and never again for it); the date in
  Windows Explorer.

Delivery 58 (on top of 57): THE HANDOVER WRITTEN ANEW. Notes only (no
CMakeLists.txt - no Switch Board). Files: notes/handover.md (whole),
notes/spike.md (13: the WiFi setup renumbered 59), CLAUDE.md,
version.h (58).
- WHY (the owner 2026-12-18 09:18): "Update session handover is
  needed". Deliveries 52 - 57 had each put a piece on top of 50's
  handover: its first sections contradicted one another (a test "to
  run" above, "done" below).
- NOW: one account - where things stand in a screen; the session's
  eight zips; what to see on a board, in order, for 51's two untried
  fixes, 56 and 57; what the owner saw of 51; what the review left for
  the product and what use added; how he works (his scripts' options,
  UTF-16 logs, the two rules of this session); the boards (the Ember32
  added); waiting, settled and open brought up to date; the workspace
  (the toolchain's three packages, -fstack-usage by CFLAGS, how the PC
  checks were made so they can be made again).
- SEEN HERE: the three firmwares built, -Wall -Wextra, no warnings
  (the code as 57's; version.h only).
- NOT KNOWN, and said so in it: which build each board runs now; the
  Plus 2 W's id and pairings since 01:23; whether the fill has ended.

Delivery 59 (on top of 58): A FAILED READ IS NOT "NO BOOKS"; A NICK ONLY
UTF-8; NO NICK OR PAIRING WITHOUT THE CARD. No CMakeLists.txt - no Switch
Board. Files: spike/speedtest_c/catalog.c, catalog.h, link.c, link.h,
main.c; notes/spike.md (13: the WiFi setup renumbered 60; 18: the fill's
end; 24, 25 new), notes/code-review.md (7), notes/handoff-epubunum.md
(8), notes/handover.md, README.md, CLAUDE.md, version.h (59).
- WHY: the session that took over read 56 and 57 and ran 56's /books on
  the PC; the owner 2026-12-18 10:11, to the three findings and "Shall I
  make delivery 59": "Yes"; the same message: "ResTouch = 51, Presto =
  46", and exFAT's patents and the OIN to be looked at; 10:19 the fill's
  end and verify_fill's PASSED.
- NOW: catalog.c - catalog_find and catalog_list_next answer 1, 0 or -1
  (not read); note_failed keeps the failure, catalog_ready is false with
  it, catalog_again (main.c, the slot's 3 s look) opens the catalogue
  again, 3 tries; a damaged one made again is not listed until its scan
  has ended; a scan stopped by a failed read is begun again. link.c -
  answer_not_now (503, two texts); nick_clean by whole UTF-8 characters
  (utf8_len); save_settings, keep_pairing and link_nick_set say whether
  the card was written. main.c - /nick/TEXT, /pair/N, /code/NNNNNN 409
  with no card in.
- SEEN HERE: the three firmwares built (gcc 13.2), -Wall -Wextra, no
  warnings; 12 bytes more SRAM on the Pico 2 W; link_nick_set's frame 32
  bytes more (the deepest path, some 2.7 KB of the 4). On the PC, the
  code itself with the real FatFs and SQLite: spike.md 24's table before,
  and after it no empty list in any case tried; 300000 random nicks.
- NOT RUN: main.c's 409s and the pairing's "NOT KEPT" (read only).
- NOT SEEN: anything on a board; what a reader does with a list cut
  halfway.

Delivery 60 (on top of 59): /down AND /up; THE PANEL'S LINE ON THE SCREEN; A
READER THAT PAIRS ITSELF; A LONG READ'S ANSWER. No CMakeLists.txt - no
Switch Board. Files: spike/speedtest_c/link.c, link.h, main.c;
notes/spike.md (13: the WiFi setup renumbered 62; 26, 27 new),
notes/handover.md, notes/handoff-epubunum.md (8), README.md, CLAUDE.md,
version.h (60).
- WHY (the owner 2026-12-18): 12:00 "Card swap should update UI"; 12:23 the
  webOS reader to be paired with both panels - it could not be, its
  pairing is asked from its side; 13:37 "/up and /down"; 13:39 "might as
  well", to the four together. 11:53 audiobooks are to be served too,
  later (handover.md's Open).
- NOW: link.c - down, go_down (from link_poll: goodbyes, connections and the
  pairing step ended), on_accept and on_udp deaf while down; offer, do_pair
  and do_pair_confirm (6a, bookmanagerd's rules); link_panel_line. main.c -
  GET /down, /up; build_status's fifth row; the line looked at 4 times a
  second; clear_results at a card's change; code_on_screen refuses /grab;
  answer_text starts the 30 s anew.
- SEEN HERE: the three firmwares built (gcc 13.2), -Wall -Wextra, no
  warnings; 180 bytes more SRAM on the Pico 2 W; no deeper stack than
  59's. On the PC link.c WHOLE, over sockets (lwIP, the card and the
  catalogue stood in for), called by ReaderWebOS's own Link.ts (c658932):
  43 checks - found, paired, proved, listed, blocks of two books byte for
  byte, wrong codes and the waits, the card out and not writable, /down
  with a book going, /up; no code or token in the log.
- NOT RUN: main.c's part (the screen's line, /down's and /grab's answers).
- NOT SEEN: anything on a board or a TV.

Delivery 61 (on top of 60): THE SIGNAL LIVE, WITH BARS AND ITS RANGE. No
CMakeLists.txt - no Switch Board. Files: spike/speedtest_c/main.c;
notes/spike.md (13: the WiFi setup renumbered 63; 26: sets B and C, the
router, the better place; 28 new), notes/handover.md, CLAUDE.md,
version.h (61).
- WHY (the owner 2026-12-18): 14:58 "How often does it refresh it's rssi?"
  - only at a test's start and end; 14:59 switched off and on in one place
  "got a wide range"; 15:02 "need an updating rssi".
- NOW: main.c - signal_take (each second while nothing is sent or read and
  the screen is on), signal_line (the mean of 3, bars, the range of 10);
  the "joined:" line says the channel and the access point's last two
  bytes (ap_words).
- SEEN HERE: the three firmwares built (gcc 13.2), -Wall -Wextra, no
  warnings; signal_take and signal_line cut out and run on the PC with
  made-up readings; every line within the 29 characters (30 below -99
  dBm: its last digit cut). 52 bytes more SRAM on the Pico 2 W.
- NOT SEEN: anything on a board - the reading each second beside the rest,
  and whether the chip answers the channel (0 is said when it does not).

Delivery 62 (on top of 61): /slice - THE SOUND OF A READER THAT ONLY
STREAMS. No CMakeLists.txt - no Switch Board. Files: spike/speedtest_c/
link.c, link.h, card.c, card.h; notes/spike.md (26: the last sets, the
mirror; 29 new), notes/handover.md, notes/handoff-epubunum.md (8),
README.md, CLAUDE.md, version.h (62).
- WHY (the owner 2026-12-18 15:35): "go ahead - we've got time to waste....";
  asked since 00:49 for the Ember32, webOS, Vega, tvOS (handoff 7).
- NOW: card.c - card_part_open / _read / _close: a file object of its own
  for each sound, read by core 0 up to 12 KB at a time under the card's
  lock, so a sound never holds the one stream. link.c - check_slice (the
  proof in the address), do_slice, byte_range, pump_slice (12 segments in
  flight for all sounds together), SLICES_MAX 3, CONNS_MAX 6 where there
  is PSRAM (4 on the Pico 2 W, as before); a paused player kept 30
  minutes; do_book's, do_slice's and the proofs' buffers shared.
- NOT RAISED: three listeners. 15:38 "if we stream 16 at once will the stack
  overflow?" - no, it goes as deep for one as for 16; connections (3 KB
  each) and lwIP's 48 KB are what run out. 15:41 "if they want to stream
  to many readers they should get a better panel than the Pico anyway".
- SEEN HERE: the three firmwares built (gcc 13.2), -Wall -Wextra, no
  warnings; 288 bytes more SRAM on the Pico 2 W, some 5.4 KB on the other
  two. On the PC link.c whole, over sockets: ReaderWebOS's own sliceUrl
  (c658932) on two half-hour AAC files lying in a made-up book, 38 checks -
  ranges byte for byte, refusals, paused 12 minutes and taken up again,
  its blocks and lists beside it, a fourth listener, the card out, /down;
  ffprobe and ffmpeg; CHROME'S OWN <audio> played, sought to 20:00, paused
  and went on, the index first and last. delivery 60's 43 checks again.
  card_part_read with the real FatFs: 60000 reads of three parts with a
  book read between them, none wrong. A fault of this delivery's own found
  there and mended (a Range that cannot be given).
- NOT SEEN: a board or a TV; how long a seek takes deep in a book of 1 GB
  (FatFs walks its clusters from the start); whether lwIP's 48 KB is
  enough for three sounds and a book at once (nomem in /log's "seen").

Delivery 63 (on top of 62): WHAT IS LOST SENT AGAIN SOONER. No
CMakeLists.txt - no Switch Board. Files: spike/speedtest_c/lwipopts.h, link.c
(a comment); notes/spike.md (13: the WiFi setup renumbered 64; 26: 4a and 4b;
30 new), notes/handover.md, CLAUDE.md, version.h (63).
- WHY (the owner's logs of 2026-12-18 16:09 and 16:28): one book to the
  SHIELD from the ResTouch 0.37 MB/s with 2326 resends, to MONSTER from the
  Presto 0.79 with 593, both readers on cable.
- NOW: TCP_TMR_INTERVAL 50 (lwIP's is 250).
- SEEN HERE: the three firmwares built (gcc 13.2), -Wall -Wextra, no
  warnings. On the PC the SDK's lwIP itself with our lwipopts.h, in a
  simulated room fitted to those two books: spike.md 30.
- NOT SEEN: a board - whether the bedroom loses as the made-up room does.

Delivery 64 (on top of 63): /resend/N - THE RESEND STEP CHANGED WHILE IT
RUNS; WHERE A TIMING'S TIME WENT. No CMakeLists.txt - no Switch Board. Files:
spike/speedtest_c/main.c, lwipopts.h, link.c (a comment); notes/spike.md (13:
the WiFi setup renumbered 65; 26: 4c; 30: tried on a desk; 31 new),
notes/handover.md, README.md, CLAUDE.md, version.h (64).
- WHY (the owner 2026-12-18 23:15): a test of two firmwares "is fatally
  flawed" - the panel is moved to load each; "an endpoint that altered the
  value for TCP_TMR_INTERVAL" would do it.
- NOW: lwipopts.h - TCP_SLOW_INTERVAL is main.c's tcp_step_ms (100 at each
  start, as 63); lwIP's own TCP timer out of the way, tcp_clock calls
  tcp_tmr; one more lwIP timeout. /resend, /resend/N. A "waits:" line after
  each /N timing: silences of 100 ms or more, resends at once and waited for.
- SEEN HERE: the three firmwares built (gcc 13.2), -Wall -Wextra, no
  warnings; 56 bytes more SRAM on the Pico 2 W. The new code cut out of
  main.c and run on the PC with the SDK's lwIP: spike.md 31.
- NOT SEEN: a board.

Delivery 65 (on top of 64): THE HANDOVER WRITTEN AGAIN. Notes only (no
CMakeLists.txt - no Switch Board). Files: notes/handover.md (whole),
notes/spike.md (13: the WiFi setup renumbered 66; 31: the script, the
owner's run), CLAUDE.md (MEASURING's rule; 64 seen), version.h (65).
- WHY (the owner 2026-12-18 23:48): "Lets do a session handover".
- NOW: what is going on (the ResTouch's fill) first; the day in one screen;
  the boards and which card is in which; how he works, with this session's
  faults; what was offered and not answered.
- SEEN HERE: the three firmwares built, -Wall -Wextra, no warnings (the
  code as 64's; version.h only). GitHub's head looked at: 62.
- NOT KNOWN, and said so in it: whether the fill goes well; the id on the
  card being filled.

Delivery 66 (on top of 65): THE NEXT THING PLANNED - THE WIFI SET FROM A
PHONE, AND /factory-reset. Notes only (no CMakeLists.txt - no Switch Board).
Files: notes/spike.md (13: the plan; renumbered 67), notes/handover.md,
CLAUDE.md, version.h (66).
- WHY (the owner 2026-12-18 23:53 - 23:57): "Actually Caprtive portal phone
  setup seems like a good next step"; "There should also be a factory-reset
  endpoint that resets everything".
- SEEN HERE: the three firmwares built, -Wall -Wextra, no warnings (the code
  as 64's; version.h only).
- NOT CHECKED, and listed in the plan: how the chip, the phones and the
  flash behave. Two of its lines are assumed, not his answer.

Delivery 67 (on top of 66): THE LICENSES FOLDER. No code (no CMakeLists.txt -
no Switch Board). Files: licenses/ (new: index.txt, README.md and 13 texts),
lib/no-OS-FatFS-SD-SDIO-SPI-RPi-Pico/VENDORED.txt, notes/spike.md (13: his
answers, what was looked up, two panels at once; renumbered 68),
notes/handover.md, README.md, CLAUDE.md, version.h (67).
- WHY (the owner 2026-12-19 00:23 - 00:30): "Check the licenses first"; "We
  should start a licenses folder for when the UI will need the ability to
  display them for legal reasons later".
- FOUND: GPL 3 code linked into every firmware so far - the SD driver's SDIO
  half, never used (licenses/README.md, Open 1). Taking it out: offered.
- SEEN HERE: the three firmwares built, -Wall -Wextra, no warnings (the code
  as 64's; version.h only). The list made from their link maps. In a scratch
  copy, the three built without the SDIO files too.
- NOT CHECKED: the license texts in the owner's own toolchain.

Delivery 68 (on top of 67): THE WIFI SET FROM A PHONE; NO GPL CODE. Files:
spike/speedtest_c/ setup.c, setup.h, portal.c, portal.h, portal_page.html,
portal_page.h, store.c, store.h, no_sdio/ (all new), main.c, screen.h,
presto_screen.c, restouch_screen.c, lwipopts.h, CMakeLists.txt;
tools/make_page.py (new); lib/qrcodegen/ (new); lib/no-OS-FatFS-SD-SDIO-SPI-
RPi-Pico/ VENDORED.txt, src/CMakeLists.txt; licenses/ (qrcodegen.txt new,
index.txt, README.md); notes/spike.md (13, 32 new), notes/handover.md,
README.md, CLAUDE.md, version.h (68). FOR THE OWNER TO DELETE:
lib/no-OS-FatFS-SD-SDIO-SPI-RPi-Pico/src/sd_driver/SDIO and
src/sd_driver/rp2040_sdio.pio.h (a zip deletes nothing).
- WHY (the owner 2026-12-19 00:23 - 00:37): "1 + 2 are correct"; "y" to the
  WiFi's setup with the GPL code out and Nayuki's QR code in.
- NOW: spike.md 32. The DHCP and DNS servers are written here, not taken
  from pico-examples as the plan had it: those print each phone's address
  and name into /log, and answer an IPv6 question with an IPv4 address.
- SEEN HERE: the three firmwares built, -Wall -Wextra, no warnings, no SDIO
  in them; C heap left on the Pico 2 W 11.1 KB (was 14.1), 4.5 of it taken
  while the hotspot is up. setup.c, portal.c and store.c as they are run on
  the PC - spike.md 32's list.
- NOT SEEN: any of it on a board, a phone or a tablet.

Delivery 69 (on top of 68): A PLAYER'S SOUND BEFORE A COPY OF THE BOOK; WHAT
EACH SOUND GOT, IN /log. Files: spike/speedtest_c/link.c, link.h;
notes/spike.md (29, 32: seen on the Presto; 33 new), notes/handover.md,
notes/handoff-epubunum.md (9 new; all of it in Epubunum's zip 809),
README.md, CLAUDE.md, version.h (69). No CMakeLists.txt.
- WHY (the owner 2026-12-19 01:32 - 01:43): "Crashed reader" - the SHIELD's,
  closed by Android while it waited for a streamed sound; then "do 69 - I'll
  get a session to fix epubunum in the AM".
- NOW: spike.md 33.
- ASKED AND TAKEN BACK (01:44, 01:50): the panel's name in place of
  "speedtest" in the screen's title - "it's already shown (bad
  positioning)". The title is as it was.
- SEEN HERE: the three firmwares built, -Wall -Wextra, no warnings; some 4.5
  KB of flash and 0.5 KB of SRAM more; core 0's deepest stack as 68's. link.c
  as it is run on the PC, 68's and this: 33's table.
- NOT SEEN: a board, a real player.
- SEEN ON THE PRESTO (11:41): the sound's lines. AND it restarted twice as
  the SHIELD's app was closed - not 69's doing, 70's to mend.

Delivery 70 (on top of 69): THE RESTARTS AS A READER GOES AWAY; A BLOCK SENT
BESIDE A COPY. Files: spike/speedtest_c/link.c, link.h, main.c,
CMakeLists.txt (--wrap); notes/spike.md (33: seen; 34 new),
notes/handover.md, notes/handoff-epubunum.md (10 new), README.md, CLAUDE.md,
version.h (70).
- WHY (the owner 2026-12-19 11:52 - 11:57): "starting a stream and letting it
  get into audio then stopping it and immediately starting the same book
  causes this report on the Shield" (503); "A reboot happened before"; then
  "another crash - happened when I exit Android app".
- THE RULE IT LEAVES: NOTHING ASKS THE RADIO (cyw43_wifi_..., cyw43_ioctl)
  FROM INSIDE LWIP'S CALLBACKS, nor from the screen's code: the driver hands
  lwIP new packets while it waits. What a callback finds out is kept, and told
  by link_poll or the main loop.
- NOW: spike.md 34.
- SEEN HERE: both failures made on the PC with 69's link.c and gone with this;
  the three firmwares built, -Wall -Wextra, no warnings; the stack reckoned.
- NOT SEEN: a board.
- SEEN ON THE PRESTO (12:18 - 12:20): both mended, as far as tried (34's end).

Delivery 71 (on top of 70): A LOOK AROUND THAT SEES; THE PORTAL'S END; A SOUND
AT A BOOK'S SPEED. Files: spike/speedtest_c/setup.c, portal.c, portal.h,
portal_page.html, portal_page.h (made by tools/make_page.py), link.c;
notes/spike.md (18: the ResTouch's fill; 34: seen; 35 new), notes/handover.md,
CLAUDE.md, version.h (71). No CMakeLists.txt.
- WHY (the owner 2026-12-19 12:23 - 12:40): the Presto's /log of 70; "joined
  network via captive portal - works but needs some attention"; "After joining
  it took a while for portal to go away"; "Presto did that too but eventually
  went to normal" (the hotspot at an ordinary start).
- NOW: spike.md 35.
- SEEN HERE: both setup faults made on the PC with 70 and gone with this; 32's
  and 33's tests again; the three firmwares built, -Wall -Wextra, no warnings.
- NOT SEEN: a board.
- SEEN (13:15 - 13:20): the look around on the Presto; its setup with the iPad
  (36). NOT YET: the sound.

Delivery 72 (on top of 71): THE SETUP IN TWO STEPS. Files:
spike/speedtest_c/setup.c, portal.c, portal_page.html, portal_page.h;
notes/spike.md (31: the ResTouch's runs; 35: seen; 36 new),
notes/handover.md, CLAUDE.md, version.h (72). No CMakeLists.txt.
- WHY (the owner 2026-12-19 13:22 - 13:26): "Presto via iPad - very clunky
  setup but it worked"; "It joined but I had to open settings to actually get
  the setup page".
- NOW: spike.md 36.
- SEEN HERE: the setup on the PC, Chrome as the phone; the three firmwares
  built, -Wall -Wextra, no warnings.
- NOT SEEN: a board.

Delivery 73 (on top of 72): .m4b AND .mp3 LISTED AND SERVED; FILES NOT LISTED
SAID. Files: spike/speedtest_c/catalog.c, catalog.h, card.h, link.c;
notes/spike.md (36: seen; 37 new), notes/handover.md, README.md, CLAUDE.md (a
rule too), version.h (73). No CMakeLists.txt.
- WHY (the owner 2026-12-19 14:24 - 14:27): an .m4b on the ResTouch "isn't
  listed"; "They should be listed and reader will deal with them".
- NOW: spike.md 37.
- SEEN HERE: the names and link.c's answers on the PC; the three firmwares
  built, -Wall -Wextra, no warnings.
- NOT SEEN: a board; a reader with one.

Delivery 74 (on top of 73): .m4a TOO; WHAT THE READER NEEDS FOR AUDIOBOOKS FROM A
PANEL. Files: spike/speedtest_c/catalog.c, catalog.h, card.h;
notes/handoff-epubunum.md (11 new), notes/spike.md (37), notes/handover.md,
README.md, CLAUDE.md, version.h (74). No CMakeLists.txt.
- WHY (the owner 2026-12-19 14:29): "epubunum up to date - there's a new notes
  regarding audio-only-books" - its 0.0.815 read: .m4a is one of its kinds, and
  an audiobook from BookManager is its slice 3, not built.
- NOW: spike.md 37's end.
- SEEN HERE: the names on the PC; the three firmwares built, no warnings.
- NOT SEEN: a board.
- SEEN (14:50): 74 on the Presto, an audiobook or book more on its card; nomem
  3516 - 75's.

Delivery 75 (on top of 74): A SOUND LEAVES LWIP MEMORY FOR THE REST. Files:
spike/speedtest_c/link.c; notes/spike.md (35, 38 new), notes/handover.md,
notes/handoff-epubunum.md (10), CLAUDE.md, version.h (75). No CMakeLists.txt.
- WHY (the owner's /grab 2026-12-19 14:50): nomem 3516 beside a copy - 71's 14
  segments.
- NOW: spike.md 38.
- SEEN HERE: the fault made on the PC with 74 and gone with this; all the
  link's tests again; the three firmwares built, -Wall -Wextra, no warnings.
- NOT SEEN: a board.
- SEEN (15:10 - 15:21): both panels, nomem 0, an audio-only book each.

Delivery 76 (on top of 75): AN AUDIOBOOK'S INDEX AT FULL SPEED. Files:
spike/speedtest_c/link.c; notes/spike.md (38, 39 new), notes/handover.md,
notes/handoff-epubunum.md (10, 11), CLAUDE.md, version.h (76). No
CMakeLists.txt.
- WHY (the owner's logs of 15:10 and 15:16): 13 and 21 s to the first sound,
  the index at half the speed of a copy.
- NOW: spike.md 39.
- SEEN HERE: the fault made on the PC with 75 and gone with this; all the
  link's tests again; the three firmwares built, -Wall -Wextra, no warnings.
- NOT SEEN: a board.

Delivery 77 (on top of 76): /FACTORY-RESET. Files: spike/speedtest_c/
factory.c, factory.h (new), main.c, setup.c, setup.h, portal.c, portal.h,
portal_page.html, portal_page.h, store.c, store.h, card.c, card.h, catalog.c,
catalog.h, link.c, link.h, CMakeLists.txt; notes/spike.md (40 new),
notes/handover.md, README.md, CLAUDE.md, version.h (77).
- WHY: the owner 2026-12-18 23:55, his answers 00:23 (spike.md 13); "go ahead"
  2026-12-19 15:25.
- NOW: spike.md 40.
- SEEN HERE: the page, the codes, the erasing on the PC (40); the three
  firmwares built, -Wall -Wextra, no warnings.
- SEEN (16:25): the Presto reset, right (40); the setup after it, not: 78.

Delivery 78 (on top of 77): THE SETUP ON AN ANDROID PHONE. Files:
spike/speedtest_c/setup.c, portal.c, portal.h; notes/spike.md (40, 41 new),
notes/handover.md, CLAUDE.md, version.h (78). No CMakeLists.txt.
- WHY (the owner 16:30, 16:35): the Pixel four minutes on the hotspot, the page
  never asked for - the second code opens a browser on mobile data.
- NOW: spike.md 41.
- SEEN HERE: both kinds of phone on the PC; the three firmwares built, -Wall
  -Wextra, no warnings.
- NOT SEEN: a board, a phone.

Delivery 79 (on top of 78): THE WIFI'S LIMITS WRITTEN DOWN. Notes only (no
CMakeLists.txt). Files: notes/wifi-network.md (new), notes/handover.md,
README.md, CLAUDE.md, version.h (79).
- WHY (the owner 16:41 - 16:47): a fallback typed on the panel, his worry about
  passwords in other letters; "its a fallback anyway so we can live with it -
  write a notes/wifi-network.md with all the limitations".
- NEXT: 80 touch, 81 the keyboard. `wifi.txt` on the card: offered, not decided.

Delivery 80 (on top of 79): TOUCH, AND A TEST OF IT. Files: spike/speedtest_c/
touch.c, touch.h, touchtest.c, touchtest.h, canvas.c (new), screen.h,
presto_screen.c, restouch_screen.c, store.c, store.h, main.c, CMakeLists.txt;
notes/spike.md (42 new), notes/wifi-network.md, notes/handover.md, README.md,
CLAUDE.md, version.h (80).
- WHY: the fallback typed on the panel (the owner 16:41; "do 80" 16:52).
- NOW: spike.md 42.
- SEEN HERE: all but the chips themselves, on the PC; the three firmwares built,
  -Wall -Wextra, no warnings.
- NOT SEEN: a board.
- THE KEYBOARD (81) MUST NOT LOG KEYS: a password is typed there.

Delivery 81 (on top of 80): THE KEYBOARD, A PHONE'S. Files: spike/speedtest_c/
keys.c, keys.h, font_roboto.h, tools/make_font.py, licenses/roboto.txt (new),
canvas.c, screen.h, touchtest.c, touchtest.h, CMakeLists.txt; licenses/index.txt,
licenses/README.md; notes/spike.md (43 new), notes/wifi-network.md,
notes/handoff-epubunum.md (12 new), notes/handover.md, README.md, CLAUDE.md,
version.h (81).
- WHY: the owner 17:10 "like an android / ios one - familiar"; 17:12 "Or add
  licenses to the license folder"; 17:02 "So which one is Presto?" (handoff 12).
- NOW: spike.md 43.
- SEEN HERE: the keyboard typed on and looked at on the PC, both sizes; the three
  firmwares built, -Wall -Wextra, no warnings.
- NOT SEEN: a board. NEXT: 82, the networks' list and the join.

Delivery 82 (on top of 81): THE WIFI SET ON THE PANEL ITSELF. Files:
spike/speedtest_c/ wifiui.c, wifiui.h, aim.c, aim.h (new), setup.c, setup.h,
portal.c, portal.h, touchtest.c, store.c, store.h, CMakeLists.txt; notes/spike.md
(44 new), notes/wifi-network.md, notes/handoff-epubunum.md (13, 14 new),
notes/handover.md, README.md, CLAUDE.md, version.h (82).
- WHY: the owner 16:41 (a manual fallback); "continue" 18:23.
- NOW: spike.md 44. The link site "probably a premium option" (18:21): handover.md.
- SEEN HERE: all of it by a made-up finger on the PC, both screens; the three
  firmwares built, -Wall -Wextra, no warnings.
- NOT SEEN: a board. NEXT: 83, a home screen; 84, pairing on the panel.

Delivery 83 (on top of 82): SESSION HANDOVER. Notes only (no CMakeLists.txt).
Files: CLAUDE.md (its beginning), notes/handover.md, version.h (83).
- WHY: the owner 21:57 "write session handover in claude.md".
- FOUND ON THE WAY: the Pico 2 W's C heap is down to 6.2 KB (9.9 in 79) - in the
  handover. The home screen is 84 now, pairing on the panel 85.

Delivery 84 (on top of 83): THE PICO 2 W GIVEN UP. Notes only (no
CMakeLists.txt). Files: CLAUDE.md (the handover, Rules, Deliveries), README.md,
notes/handover.md, version.h (84).
- WHY: the owner 22:02 "OK, scrap pico2w", after "why is the pico low when the
  plus 2w isn't?" (22:01): no PSRAM.
- NOT DONE: its code is left where it is, unbuilt. The home screen is 85 now,
  pairing on the panel 86.

Delivery 85 (on top of 84): NEW FIRMWARE OVER THE WIFI. Files:
spike/speedtest_c/ update.c, update.h (new), main.c, store.c, CMakeLists.txt;
tools/partitions.json (new); wifi.cmake.example; notes/spike.md (45 new),
notes/handover.md, README.md, CLAUDE.md, version.h (85).
- WHY: the owner 22:23 "Would OTA updates be possible?", 22:26 "yes".
- NOW: PUT /update/KEY (UPDATE_KEY in wifi.cmake, else a code on the screen); two
  copies, the new one on trial; /update says what runs. spike.md 45.
- SEEN HERE: the chip's boot ROM (A2 and A4) over what update.c writes, the power
  cut at each stage; real curl; both firmwares built, -Wall -Wextra, no warnings.
- NOT SEEN: a board. NEXT: 45's five steps; 86, a home screen; 87, pairing.
- SEEN SINCE: both panels updated over the WiFi (the owner 23:21: "OK, both
  update"). No log seen; which of 45's steps were done was not said.

Delivery 86 (on top of 85): SESSION HANDOVER, brought up to 85. Notes only (no
CMakeLists.txt). Files: CLAUDE.md (its beginning), notes/handover.md,
notes/spike.md (45), version.h (86).
- WHY: the owner 23:21 "Add recent stuff to session handover and I'll change
  session".
- NOT TO BE SENT TO THE PANELS for its own sake: the firmware is 85's, the number
  alone is new. NEXT: 87, a home screen; 88, pairing on the panel.
- SEEN SINCE: sent over the WiFi to check the update itself (23:25: "it did").

Delivery 87 (on top of 86): BRIGHTNESS; THE USB LEFT PROPERLY. Files:
spike/speedtest_c/ main.c, store.c, store.h, screen.h, presto_screen.c,
restouch_screen.c, CMakeLists.txt; notes/spike.md (46 new), notes/handover.md,
README.md, CLAUDE.md (the handover too), version.h (87).
- WHY: the owner 23:30 (brightness), 23:25 and 23:28 (Windows losing the panels),
  23:32 "Update the session handover as well".
- NOW: /brightness/N, 1 to 100, kept in the board's flash; tud_disconnect and 0.6 s
  before an update's writing and before a restart asked for. spike.md 46.
- SEEN HERE: store.c in 18 sequences, also against 86's; the update's and the touch's
  tests again; both firmwares built, -Wall -Wextra, no warnings.
- NOT SEEN: a board. NEXT: 88, a home screen; 89, pairing on the panel.
- SEEN SINCE: the ResTouch dims (the owner 2026-12-20 00:00: "ResTouch works"). THE
  PRESTO DID NOT (23:44; "brightness 30 of 100" answered, the screen as before): 88.

Delivery 88 (on top of 87): THE PRESTO'S BRIGHTNESS, A SLOW PWM. Files:
spike/speedtest_c/presto_screen.c; notes/spike.md (47 new), notes/handover.md,
README.md, CLAUDE.md (the handover too), version.h (88). No CMakeLists.txt.
- WHY: the owner 2026-12-19 23:44 "/brightness/NNN doesn't work" - on the Presto the
  answer was right and the screen as bright as before, at 30, 10 and 1.
- FOUND: the request and the level were right (249, 188, 181 of 6201 at 24 kHz, as
  Pimoroni's driver). The backlight's AP3031 hardly dims by a PWM that fast; under
  1 kHz it does (its data sheet; Pimoroni's forum; pull request 83 to
  pimoroni/presto, not taken in there). spike.md 47.
- NOW: 114 Hz, the percent squared from a hundredth of the time up, as the
  ResTouch's; a level is taken at once (the counter put at its top). main.c and
  what is kept are as they were.
- SEEN HERE: both firmwares built, -Wall -Wextra, no warnings; the registers
  written, in the .elf. NOT SEEN: a board - the lowest N that shows a picture, a
  flicker, a hum are the panel's to say. NEXT: 89, a home screen; 90, pairing.
- SEEN SINCE: it dims (the owner 2026-12-20 00:20: "brightness 30 on Presto is
  brighter than on ResTouch ?"); 1 dark (00:27: "Looks off to me"); the first N to
  show a picture (00:32): "Presto = 3, ResTouch = 24". Of a flicker or a hum: nothing
  said.

Delivery 89 (on top of 88): WHERE EACH BACKLIGHT BEGINS. Files:
spike/speedtest_c/ presto_screen.c, restouch_screen.c; notes/spike.md (48 new),
notes/handover.md, CLAUDE.md (the handover too), version.h (89). No CMakeLists.txt.
- WHY: the owner 00:27 and 00:32, above - the low numbers were dark on both panels,
  the ResTouch's up to 23, and the Presto at 30 the brighter of the two.
- FOUND: each backlight wants a pulse of some length before it lights at all (the
  Presto's 90 - 95 us, the ResTouch's 62 - 67); 87's and 88's curves began under it.
- NOW: BACKLIGHT_LOW in each screen's file, a little over where its backlight first
  showed (120 and 720 of 10000); the percent squared from there. The numbers kept
  stand; under 100 the same number is brighter than it was, most of all on the
  ResTouch. spike.md 48.
- SEEN HERE: both firmwares built, -Wall -Wextra, no warnings; the new numbers in
  both .elf. NOT SEEN: a board. NEXT: 90, a home screen; 91, pairing.
- SEEN SINCE: 89 on both (their logs); /brightness/70 set and kept on the Presto.

Delivery 90 (on top of 89): THE RESTOUCH'S CALIBRATION, AND WHAT FOILS SAY AS THEY
PART. Files: spike/speedtest_c/ touch.c, touch.h, aim.c, touchtest.c;
notes/spike.md (49 new), notes/handover.md, CLAUDE.md (the handover too),
version.h (90). No CMakeLists.txt.
- WHY: the owner 2026-12-20 13:15, the ResTouch's /log: the four crosses fit within
  3 pixels, "the proof is 159, 106 pixels off" twice (the corner), 13, 11 once; at
  the first try one touch was taken for crosses 1 and 2. "Middle cross is off to
  right": it is meant to be, two thirds along - told so.
- FOUND: the proof was read from the last reading, after the pen had gone
  (touch_at); the crosses from the middle of theirs.
- NOW: the proof by the middle of its readings (touch_map, new); a touch counts
  400 ms after the last ended; on the ResTouch what is given out is three good
  readings old (HOLD_BACK), so the last of a touch never reach a key; "its last
  readings" in /log after each cross, the proof and each wrong key (touch_trail).
  The Presto's reading is as it was, but for that line.
- SEEN HERE: aim.c and touch.c as they are, over a made-up panel that gives the
  corner as it is let go and touches once more on the way up - 89 fails as his
  did, both ways; 90 is calibrated and its taps are right when let go. Both
  firmwares built, -Wall -Wextra, no warnings. NOT SEEN: a board - above all how
  many readings the real foils spoil. NEXT: 91, a home screen; 92, pairing.
- SEEN SINCE, the ResTouch 13:28 - 13:30: calibrated at the first try (the proof
  -3, 1 off), 52 of 52 keys right; one reading of nonsense at the end of one touch
  of five, its pressure next to none (spike.md 49's end).

Delivery 91 (on top of 90): NOTES ONLY. Files: notes/handoff-epubunum.md (15 new),
notes/spike.md (49's end), notes/handover.md, CLAUDE.md (the handover), version.h
(91). No code: nothing to build or send to a panel for it.
- WHY: the owner 2026-12-20 13:48 "Is handoff already there?" - what the SHIELD
  showed and did at 13:41 - 13:44 is the reader's session's to act on, and was in
  no delivery.
- IN IT: handoff-epubunum.md 15 (the reader's ask to pair did not reach the panel;
  whose name the reader's box shows; the direction, his word); the ResTouch's
  result with 90.
- NEXT: 92, a home screen - still not answered: covers on it, or plain facts
  only?; 93, pairing on the panel.
- WRONG IN IT, put right in 92: handoff-epubunum.md 15's "the reader's ask did not
  reach the panel".

Delivery 92 (on top of 91; all of 91's files are in its zip): THE SOUND BEFORE
BLOCKS; A SECOND ASK TO PAIR SAID. Files: spike/speedtest_c/link.c;
notes/handoff-epubunum.md (15 put right, 16 new), notes/spike.md (50 new),
notes/handover.md, CLAUDE.md (the handover too), version.h (92). No CMakeLists.txt.
- WHY: the owner 2026-12-20 14:21 "book streaming was REALLY slow to start", 14:22
  "PicoPanel is StreamingFirst - it should at least stream fairly well"; the
  ResTouch's /log of 14:18.
- FOUND: 78 s to the sound - 39 before the reader asked for it, 38 for a 16.1 MB
  index at 0.63 MB/s with one block beside and 0.28 with two. And 15's mistake: the
  SHIELD's first ask to pair is in the log, 13:37:03.
- NOW: BLOCK_BESIDE_SOUND two segments (four); "asks to pair again" in /log; + a
  blank in X-Link-Client. The reader's part to its session (16).
- NOT MENDED: the sound alone, 0.65 MB/s (spike.md 50, 2) - NEXT, 1.
- SEEN HERE: both firmwares built, -Wall -Wextra, no warnings. NOT RUN: no bench
  of the link here; one number changed. NOT SEEN: a board.

Delivery 93 (on top of 92): A SOUND'S BYTES READ IN WHOLE PIECES. Files:
spike/speedtest_c/ card.c, card.h; notes/spike.md (51 new),
notes/handoff-epubunum.md (16), notes/handover.md, CLAUDE.md (the handover too),
version.h (93). No CMakeLists.txt.
- WHY: the owner 2026-12-20 14:40 "yes" to the sound's speed being looked into,
  "but if reader goes to library stop - this was an issue before"; the ResTouch's
  log of 14:38: a sound at 0.43 - 0.64 MB/s with next to nothing beside it, the
  whole book at 1.0 - 1.64 through the stream right after.
- FOUND: card_part_read read just what was asked, two or three segments ending in
  a sector's middle: 739 card commands a MB, half of them for one sector.
- NOW: 8 KB at a time, whole sectors, into four pieces of chunk[] (no new memory),
  given out until used up: 160 commands a MB. Nothing read before it is asked
  for. link.c as it was.
- SEEN HERE: card.c's part functions over the real FatFs on a FAT32 card in
  memory - every byte right through 400000 readings of all kinds, 92's and 93's
  commands counted; the stack (+32 bytes where there is room); both firmwares
  built, no warnings. NOT RUN: link.c over it. NOT SEEN: a board - what it gives
  there is reckoned (0.8 MB/s where 0.55 was), not measured.
- NEXT: the /log of a book of sound opened with 93; then 94, a home screen; 95,
  pairing.
- SEEN SINCE, the Presto 15:03: NOTHING GAINED - 0.63 - 0.67 MB/s alone, as before.

Delivery 94 (on top of 93): A SOUND'S CARD READ AHEAD; WHAT HOLDS IT, MEASURED.
Files: spike/speedtest_c/ card.c, card.h, link.c; notes/spike.md (51's end, 52
new), notes/handoff-epubunum.md (16's ends), notes/handover.md, CLAUDE.md (the
handover too), version.h (94). No CMakeLists.txt.
- WHY: the two logs of 15:03 - 93 gave the sound nothing; 24.5 s from the key to
  the sound, 16.8 of them a 10.3 MB index at 0.66 MB/s.
- FOUND, a guess again: core 0 reads a sound's card between its sendings, half a
  second a MB at the card's 2 MB/s; a book's is read by core 1.
- NOW: card_part_ahead (card.c) and sound_ahead (link.c) - the next two pieces of
  the one sound whose player takes, read while the last are on the way; a line
  after a sound's "over" with the card's seconds, ahead and at the asking, the
  segments on the way, and what else held it.
- SEEN HERE: card.c's part functions over the real FatFs under the address
  checker, every byte right, no card command left to the taking, not one read
  after the player stops; both firmwares built, no warnings. NOT RUN: link.c with
  it. NOT SEEN: a board; what it gives is not known and may be little - the line
  says what to build next.

Delivery 95 (on top of 94): NOTES ONLY. Files: notes/handoff-epubunum.md (17 new;
the reader's four answers and zip 823 seen, under 16), notes/handover.md,
CLAUDE.md (the handover), version.h (95). No code: nothing to build or send to a
panel for it.
- WHY: the owner 2026-12-20 15:12 "See ... Epubunum notes/picopanel.md", and of
  the panel's answer to it, 15:15: "now".
- IN IT: 17 - (b) for the index kept on the device, and why; the sound asked
  early; `&nick=`.
- NEXT: 94's "its card:" line from a panel.

Delivery 96 (on top of 95): A SOUND'S CARD READ BY CORE 1. Files:
spike/speedtest_c/ card.c, card.h, link.c; notes/spike.md (53 new),
notes/handover.md, CLAUDE.md (the handover too), version.h (96). No CMakeLists.txt.
- WHY: the owner 2026-12-20 15:32 "continue", no log of 94 come; 52's next step.
- NOW: card_part_ahead asks core 1 for a sound's next piece (one request, four
  states, a lock of its own); card_core1_step reads it before the stream's slot;
  core 0 waits for a piece being read, takes back one not begun, and never
  closes a part or takes chunk[] under core 1. "its card:" says who read what.
- SEEN HERE: the part functions and core 1's step as two threads over the real
  FatFs, under the race checker and the address checker - every byte right, no
  race, nothing read after a player stops or its part is closed; a fault put in
  is found. Both firmwares built, no warnings.
- NOT RUN: link.c with it; two real cores. NOT SEEN: a board - what it gives a
  sound is not measured.
- NEXT: its /log; then 97, a home screen; 98, pairing.
- SEEN SINCE, the Presto 16:02 - 16:05: a sound at 0.80 - 0.88 MB/s (0.63 - 0.67);
  "its card: 1561 pieces read ahead by core 1 in 6.8 s, 2370 by core 0 at the
  asking in 9.1 s; on the way at a time 13.5 segments (of 14) ..."; nomem 0; the
  screen and the graph as before.

Delivery 97 (on top of 96): CORE 1 ASKED AS THE BYTES GO; SIXTEEN SEGMENTS. Files:
spike/speedtest_c/ card.c, card.h, link.c; notes/spike.md (53's end, 54 new),
notes/handoff-epubunum.md (16's end), notes/handover.md, CLAUDE.md (the handover
too), version.h (97). No CMakeLists.txt.
- WHY: 96's line - core 0 still read three pieces of five, and nothing but the
  segments on the way was at its limit.
- NOW: card_part_read asks core 1 for the next piece each time it gives some of
  the wanted sound out (three pieces ahead); SLICE_IN_FLIGHT 16 segments.
- SEEN HERE: the two threads over the real FatFs under the race and address
  checkers, every byte right, no card command left to core 0; both firmwares
  built, no warnings. NOT RUN: link.c and lwIP with it. NOT SEEN: a board.
- THE OWNER'S WORD FOR THE SCREENS (16:09): dark while it is listened to, a touch
  lights it - with the home screen.
- NEXT: its /log; then 98, a home screen; 99, pairing.
- SEEN SINCE, both panels 16:17 - 16:27: the Presto 1.12 - 1.13 MB/s, the ResTouch
  1.16 - 1.30; "its card: 4576 pieces read ahead by core 1 in 20.4 s, 339 by core
  0 at the asking in 0.5 s; on the way at a time 13.6 segments (of 16) ...";
  nomem 0; "Stable screen".

Delivery 98 (on top of 97): THE HOME SCREEN; THE SCREEN OFF AND ON. Files:
spike/speedtest_c/ home.c, home.h (new), main.c, link.c, link.h, touch.c, touch.h,
CMakeLists.txt (home.c added - CONFIGURE AGAIN); README.md, notes/spike.md (54's
end, 55 new), notes/handoff-epubunum.md (17's end), notes/handover.md, CLAUDE.md
(the handover too), version.h (98). The zip has 96's and 97's card.c and card.h
too, unchanged: GitHub's head was 95 (cb7429a) when it was made - it goes onto
95, 96 or 97.
- WHY: the owner 16:30 - plain facts, "we'll see how it looks"; the screen dark
  when the CPU is needed, back when the reader stops asking, a time-out to dark,
  a touch lights it.
- NOW: home.c - the facts, the brightness's two buttons, "Details" (the spike's
  screen); dark while link_serving, back 3 s after, dark after two minutes, a
  touch lights it; a code or a timing keeps it lit. link_home and link_serving;
  a /book's caller kept; touch_slow. The brightness written when it is dark;
  /grab of a dark screen refused, and lit; a code nobody typed off after its
  minute; the format said on the spike's screen.
- SEEN HERE: the pictures of both sizes, looked at; the rules in made-up time
  under the address checker, five faults put in caught; link.c's names; both
  firmwares built, no warnings. NOT RUN: main.c's part, link_home with real
  connections. NOT SEEN: a board.
- COSTS 1.3 KB of the Presto's C heap (15.7 left).
- NEXT: each panel's /log and /grab with 98; then 99, pairing on the panel.
- SEEN SINCE, both 18:05: the home screen, its buttons, dark for a reader, lit by a
  touch; NOT: "Details" on the ResTouch, the ResTouch back after the reader, the
  Presto dark at once; the ResTouch slower (spike.md 56).

Delivery 99 (on top of 98): TOUCH THAT IS NONE; THE LOG SAYS WHY THE SCREEN IS LIT OR
DARK. Files: spike/speedtest_c/ touch.c, home.c, home.h, main.c, link.c, link.h;
README.md, notes/spike.md (56 new), notes/handover.md, CLAUDE.md (the handover too),
version.h (99). No CMakeLists.txt. The zip has 96's - 98's other files too,
unchanged (card.c, card.h, touch.h, CMakeLists.txt, handoff-epubunum.md): GitHub's
head was 95 when it was made - it goes onto 95 to 98.
- WHY: the owner's four lines on 98 (18:05); three faults that neither the logs
  nor the code explain; one thing found - the ResTouch's touch took any reading
  for a touch while its line said "touched".
- NOW: a reading with no pressure is no touch, the line asked three times first;
  "screen:" lines in the log at every lighting and darkening; dark at once when
  a reader comes; "Details" kept its first 0.6 s; the brightness written when
  the screen rests; readers' names whole, a form's "+" as blanks.
- SEEN HERE: the touch bench with the panel answering as the owner's - a line
  falsely low is never a touch (98: always), the taps right though the foils'
  nonsense lasts 60 ms; the home screen's bench; both firmwares built, no
  warnings. NOT RUN: main.c's part. NOT SEEN: a board.
- NEXT: both /logs with 99 - the "screen:" lines; then 100, pairing on the panel.
- SEEN SINCE, both 18:59: dark at once, back 3 s after the reader, the names whole;
  the ResTouch's sound 1.0 MB/s, "consistently ... slower than Presto" (the owner).

Delivery 100 (on top of 99): PAIRING ON THE PANEL. Files: spike/speedtest_c/
pairui.c, pairui.h (new), home.c, home.h, main.c, link.c, link.h, CMakeLists.txt
(pairui.c added); README.md, notes/spike.md (56's end, 57 new),
notes/handoff-epubunum.md (18 new), notes/handover.md, CLAUDE.md (the handover
too), version.h (100). The zip has 96's - 99's other files too, unchanged:
GitHub's head was 95 when it was made - it goes onto 95 to 99.
- WHY: the plan since 2026-12-19 18:22 ("picopanel has a UI to do yet and that
  will have pairing"); the owner 19:12 - the Presto is the main panel.
- NOW: "Pair" on the home screen - the readers heard, one asked, its code typed
  on digits; the pairings, one ended (link_pair_end: new - nothing could end
  one); "Refuse" under a reader's own code; what is typed wiped. link.c:
  link_readers_rows, link_pairs_rows, link_pair_ask_at, link_pair_end,
  link_pair_refuse. The touch's tally in the "lit" line.
- SEEN HERE: every view's picture, both sizes; the flows through home.c under the
  address checker, the link's part made up; what is typed gone from both copies;
  five faults put in caught; both firmwares built, no warnings. NOT RUN: link.c's
  new calls. NOT SEEN: a board.
- COSTS 1.1 KB of the Presto's C heap (14.5 left).
- NEXT: the Presto's /log and what he saw of pairing; then settings on the panel.
- SEEN SINCE, both 19:39: "Paired readers" with its rows - the SHIELD twice on the
  Presto, MONSTER twice on the ResTouch ("Multiple pairings?").

Delivery 101 (on top of 100): TWO PAIRINGS OF ONE NAME TOLD APART. Files:
spike/speedtest_c/ link.c, link.h, pairui.c; README.md, notes/spike.md (58 new),
notes/handoff-epubunum.md (19 new), notes/handover.md, CLAUDE.md (the handover
too), version.h (101). No CMakeLists.txt. The zip has 96's - 100's other files
too, unchanged: it goes onto 95 to 100.
- WHY: the owner's two pictures - one reader twice in a panel's pairings.
- NOW: a pairing's last good call kept (in memory) and shown in its row; the
  question before ending one says it, and the id's first eight digits.
- SEEN HERE: the screens drawn; the benches; both firmwares built, no warnings.
  NOT RUN: link.c's marking. NOT SEEN: a board.
- NEXT: the dead pairings ended on both; the reader's answer to handoff 19.

Delivery 102 (on top of 101): THE DIGITS' BACKSPACE AS THE KEYBOARD'S. Files:
spike/speedtest_c/pairui.c; notes/spike.md (58's end), notes/handover.md,
CLAUDE.md (the handover too), version.h (102). The zip has 96's - 101's other
files too, unchanged: it goes onto 95 to 101.
- WHY: the owner 20:09, the Presto's digits beside /touch's keyboard.
- NOW: SIGN_BACK on the key (it was "<"); "Code on <reader>:" over the digits
  (the line was cut on the Presto).
- SEEN HERE: drawn, both sizes; the benches; both firmwares built, no warnings.
  NOT SEEN: a board.
- NEXT: as 101's.

Delivery 103 (on top of 102): "SETTINGS" - A MENU, THE LIBRARY, "SYSTEM". Files:
spike/speedtest_c/menu.c, menu.h, library.c, library.h (new); home.c, home.h,
main.c, catalog.c, catalog.h, canvas.c, screen.h, CMakeLists.txt; README.md,
notes/spike.md (59), notes/handover.md, CLAUDE.md (the handover too), version.h
(103). The zip has 96's - 102's other files too, unchanged: it goes onto 95 to
102.
- WHY: the owner 20:35 - 20:56 (spike.md 59 has each line): the home screen too
  cramped; a "Settings" button and menu; a library; a "System" menu; developer
  mode.
- NOW: the home screen's foot is "Settings". Settings: "Library..." (the books
  by name, five rows, scrolled by the finger or two arrows; a book's page),
  "Pairings...", the brightness, "Details", "System...". System: "About" (facts;
  seven touches on its first line turn developer mode on, seven more off -
  nothing behind it yet), "Factory Reset" (asked, "Cancel" / "Reset", no code),
  and "Licenses", "Account", "Update", "Send Log" drawn as to come ("More" for
  the sixth). catalog_sorted: the
  books after or before a path, by the name shown. "Back" from pairing and the
  library leads to "Settings".
- SEEN HERE: every screen drawn, both sizes; the bench (fourteen faults put in);
  the SQL against the PC's SQLite; both firmwares built, no warnings. The C heap:
  Presto 12.2 KB, Plus 2 W 35.3. NOT RUN: main.c's part, catalog_sorted on a
  board. NOT SEEN: a board.
- NEXT: the handover's 00; the licenses shown (the owner 20:58), then themes.

Delivery 104 (on top of 103): spike/speedtest_c IS PicoPanel/, speedtest IS
PicoPanel. TO BE DONE FIRST, at the repository's top: `git mv spike/speedtest_c
PicoPanel` - a zip cannot move a folder. Then the zip: ALL of PicoPanel/ (62
files, so the folder is right whatever was in it), tools/ (make_splash.py,
make_page.py, make_font.py, verify_fill.c), lib/*/VENDORED.txt (3), README.md,
notes/spike.md (60), notes/toolchain.md, notes/handover.md, CLAUDE.md (the
handover too), version.h (104). It goes onto 95 to 103 once the folder is moved.
- WHY: the owner 21:06, "Can we refactor this? The app is in a folder called
  spike and the code is speedtest_c - it should be PicoPanel".
- NOW: the folder; CMakeLists.txt (project and target PicoPanel - PicoPanel.uf2,
  .bin, .elf; the paths to lib/, wifi.cmake and version.h one level up, not
  two; the host name PicoPanel); main.c (the first line "PicoPanel 0.1.N on
  ...", the details' first line "PicoPanel N", /update's words say
  PicoPanel.bin, picopanel_time_set); the paths in tools/ and VENDORED.txt.
  NOTHING ELSE: no file split, no name inside changed, "NOT product code" still
  at each file's head, notes/spike.md still so named, spike/speedtest.py where
  it was. An image is known by its own mark, not its file's name: a panel with
  103 takes 104's PicoPanel.bin. AND ONE WORD (the owner 21:08: "Folder - "the
  card's top" - shouldn't that be root?"): a book in no folder has "root" on its
  page (library.c).
- SEEN HERE: both firmwares configured and built from nothing in PicoPanel/, no
  warnings; the bench; GitHub's head and 103, each with the folder moved and
  the zip, are this tree. NOT SEEN: his PC's build after the move; a board.
- NEXT: the handover's 000.

Delivery 105 (on top of 104): TEN SECONDS WITH "CANCEL" BEFORE THE FACTORY RESET
AND THE UPDATE. Files: PicoPanel/count.c, count.h (new); factory.c, factory.h,
main.c, menu.c, CMakeLists.txt; README.md, notes/spike.md (61),
notes/handover.md, CLAUDE.md (the handover too), version.h (105). The zip has
all of 104's too (the whole of PicoPanel/): `git mv spike/speedtest_c PicoPanel`
first if that is not done; it goes onto 95 to 104.
- WHY: the owner 21:10, "For factory reset and update there should be a 10 second
  countdown with a Cancel button".
- NOW: count_run - the title, the seconds large, what happens, "Cancel" all of
  the foot (a panel with no touch says so). factory_reset waits in it (its own
  five seconds and "To stop it: pull the plug" are gone): cancelled, nothing is
  erased, "Cancelled at the panel". do_update waits in it before its "UPDATING"
  and the dark: cancelled, nothing is written. From "Settings" the reset no
  longer puts the details on; "System" stands after a cancel. /update's answer
  says the ten seconds.
- SEEN HERE: the count on the PC (24 cases: untouched, "Cancel" let go, held
  from before, slid off and on, elsewhere, under the finger at the end, no
  chip, not calibrated, the screen busy, the clock's wrap, the wide screen),
  its pictures, six faults put in; the home bench; both firmwares built, no
  warnings. NOT RUN: factory.c's and main.c's part. NOT SEEN: a board.
- NEXT: the handover's 0000; the licenses, then themes.

Delivery 106 (on top of 105, which GitHub has): DEVELOPER MODE'S SEVEN TOUCHES
COUNT ANYWHERE ON "ABOUT", AND ARE SHOWN. Files: PicoPanel/menu.c, menu.h;
README.md, notes/spike.md (61's end), notes/toolchain.md, notes/handover.md,
CLAUDE.md (the handover too), version.h (106). ONLY THESE: GitHub has the moved
folder, the zip is small again and goes onto 105.
- WHY: the owner 21:29, "About doesn't set dev mode". On the PC it did - on the
  first line, a strip 22 of the picture's 240 pixels high, 6 mm on the Presto;
  a touch that came down beside it began the count anew, and nothing showed
  either. NOT KNOWN which it was on his panel: no log of it seen.
- NOW: all of the page between the title's rule and "Back" counts; 3 s between
  touches (2 before); from the third, "4 more: developer mode on" where "Developer
  mode is on" then stands; "settings: About touched, N of 7" in the log for each.
- ALSO: README and toolchain.md say spike/speedtest.py is not in the repository
  since the move (GitHub's 619a2f7 deleted it; asked whether that was meant).
- SEEN HERE: menu.c alone, 19 cases (anywhere on the page, its first and last
  rows, the title between, too slowly, Back, the line that counts and its going);
  the home bench; the picture; both firmwares built, no warnings. NOT SEEN: a
  board.
- NEXT: the handover's 00000; the licenses, then themes.

Delivery 107 (on top of 106, which GitHub has): ONE LIST OF PAIRINGS, "PAIRED
READERS". Files: PicoPanel/pairui.c, pairui.h, menu.c, menu.h; README.md,
notes/spike.md (62), notes/handover.md, CLAUDE.md (the handover too), version.h
(107).
- WHY: the owner 21:46, two pictures of the Presto - "Pair a reader / No reader is
  heard." and "Paired readers / Google Pixel 10a 20:24": "the first screen says
  no reader is heard (untrue) / the second screen lists readers by tapping the
  Paired button / These screens can be combined as the pair screen just waits
  for a pairing request anyway so everything is cleaner"; 21:49, "I guess the
  Settings menu should read "Paired Readers"".
- NOW: one list. The readers heard that are not paired (four at most), "Pair"
  at each row's end, a button's colour: touched, asked as before. Then every
  pairing with when it was last used: touched, "End the pairing with ...?" as
  before. "Paired" / "Nearby" at the foot are gone; "More" past five rows. With
  three rows or fewer, a line under them says how a reader comes to be listed.
  The title and "Settings"' row are "Paired Readers" ("Pairings..." before).
  link.c is as it was: "heard" still means a reader whose link panel is open -
  a paired reader that only reads is not "heard", which is what "No reader is
  heard" said and looked untrue.
- SEEN HERE: the bench's pairing checks made anew for one list (the order, a
  pairing's row never asks, the foot's right does nothing, More, four to pair at
  most, mixed, empty, a reader that comes while it is on); what is typed is
  wiped as before; the pictures; both firmwares built, no warnings. The C heap:
  Presto 11.8 KB (12.2), Plus 2 W 34.9 - the list's four more rows. NOT SEEN: a
  board.
- NEXT: the handover's 000000; the licenses, then themes.

Delivery 108 (on top of 107): "UPDATING" ON THE COUNT'S OWN PAGE. Files:
PicoPanel/count.c, count.h, main.c, factory.c; README.md, notes/spike.md (61's
end), notes/handover.md, CLAUDE.md (the handover too), version.h (108).
- WHY: the owner 21:59, "The OTA update still shows the old text message after
  the countdown" - "UPDATING / The screen goes dark for half a minute. / Do not
  pull the plug." in the timings' 8 x 8 letters, for the 2 s before the dark.
- NOW: count_say - the count's page with a word where the seconds were and
  nothing to touch: "Update / Updating / The screen goes dark for half a minute.
  Do not pull the plug." for those 2 s. The factory reset's one message after its
  count (the flash could not be written) is on the same page. factory.c's
  wait_for is gone with its last use.
- SEEN HERE: count_say on the PC (2 s, one picture, the screen busy, a count
  after it), its pictures; both firmwares built, no warnings. NOT SEEN: a board.
- NEXT: the handover's 0000000; the licenses, then themes.

Delivery 109 (on top of 108): "DO NOT PULL THE PLUG." IN CAPITALS. Files:
PicoPanel/main.c; notes/spike.md (61's end), notes/toolchain.md (unpacking a
delivery: `tar -xmf`), notes/handover.md, CLAUDE.md (the handover too), version.h
(109).
- WHY: the owner 22:17, "The update do not disconnect should be in CAPS" - the
  count's words before an update and the "Updating" page after it.
- ALSO IN IT, notes only: what the ResTouch's log of 22:09 shows (the count, its
  cancel, two updates: SEEN); why 107 was not compiled there and how a delivery
  is unpacked so that it is (toolchain.md); the Eject request and his choice.
- SEEN HERE: both firmwares built, no warnings. NOT SEEN: a board.
- NEXT: the card's check and "Eject Card" (the handover's page).

Delivery 110 (on top of 109): THE SESSION'S HANDOVER, no code. Files: CLAUDE.md
(the handover written anew at its head, its list of what is to be heard, the
panels, the heap, the benches), notes/customer-support.md (NEW: a plug pulled
during an update; a tool that puts firmware back), notes/spike.md (63: the
ResTouch in portrait, asked), notes/handover.md, README.md (the new note in its
table), version.h (110). The zip has 107's - 109's files too: it goes onto 106
to 109.
- WHY: the owner 23:17, "Write session handover"; 22:31, "Make a note in
  notes/customer-support.md"; 22:55, the portrait question.
- SEEN HERE: both firmwares built with 110 in them, no warnings (no source but
  version.h is other than 109's).
- NEXT: 111, the card's check and "Eject Card"; then the licenses, then themes.

Delivery 111 (on top of 110, which GitHub has): HOW A READER IS PAIRED, IN HIS
WORDS; "HELP". Files: PicoPanel/pairui.c, pairui.h; README.md, notes/spike.md
(64), notes/handover.md, CLAUDE.md (the handover too), version.h (111). No
CMakeLists.txt.
- WHY: the owner 2026-12-21 09:21, "On the paired readers menu change the
  instructions to..." - six lines - "The full text will only fit when there are
  less than 1 paired readers so add a Help button on the bottom right that
  repeats these instructions when they won't fit on the screen / The Help screen
  should obviously have a Back button that returns to the calling menu"; 09:26,
  ""on this list" change to "above" / On the Help screen make the text "on the
  list"".
- NOW: 107's line ("To pair one: open "Get books from BookManager" ...") is gone.
  His six lines under the list's rows where all have room ("The reader will
  appear above / marked pair."); where not, "Help" at the foot's right and a page
  "Help" with them ("... appear on / the list marked pair.") and "Back" to the
  list at the rows it showed. Room is reckoned from the layout (help_fits): NONE
  OR ONE ROW on both panels, "Help" from two - one more than his "less than 1".
  A reader heard, to be paired, is a row as a pairing is. link.c, home.c, menu.c
  as they were; the heap as 110's.
- SEEN HERE: pairui.c and canvas.c on the PC, both sizes, 248 checks under the
  address checker (0 to 8 rows, the page, "Back", the second page of seven, a
  reader coming and going, the screen busy; pairing, "Keep", "End it" as
  before), eight faults put in caught; the pictures looked at; both firmwares
  built, no warnings. NOT RUN: home.c with it (its calls of pairui are not
  changed). NOT SEEN: a board.
- NEXT: 112, the card's check and "Eject Card"; then the licenses, then themes.

Delivery 112 (on top of 110 or 111 - GitHub had 110, so the zip has 111's files
too): A SLOW READER'S PAIRING; "SCREEN BLANK"; WHAT PLAYS WHERE; "DEVICE"; THE
LICENSES; WHAT IS NEW AFTER AN UPDATE. Files: PicoPanel/textui.c, textui.h,
licenses.c, licenses.h, licenses_data.h (all new; the last made by
tools/make_licenses.py, new), whatsnew.h (new, at the top); PicoPanel/home.c,
home.h, menu.c, menu.h, pairui.c, link.c, link.h, store.c, store.h, main.c,
CMakeLists.txt (textui.c and licenses.c added: cmake configures again by
itself); README.md, licenses/README.md, notes/spike.md (65), notes/handover.md,
CLAUDE.md (the handover and two rules too), version.h (112).
- WHY: the owner 2026-12-21 10:20, the Presto's /log of 111 and a /grab - seven
  things in one message; spike.md 65 has each in his words, and what his log
  shows as SEEN (111 kept; a reader paired from the panel's list, ended, 401,
  paired again; dark at once for a reader; dark 2 min after the last touch).
- NOW, IN HIS ORDER: (1) a reader asked from the panel has 30 s to show its
  code (10), the page 35 (15) and a line that says it may take half a minute.
  (2) After an update the page "Updated": "Updated system to PicoPanel v0.0.N"
  and whatsnew.h's words, scrolling; the home screen's box "Updated to
  PicoPanel v0.0.N" ("updated"); "System" > "What's New" again. (3) The home
  screen's box: "<book> / playing on <reader>", "copying to <reader>: N of M
  MB"; blocks not named; "Nothing is playing", "Last played" - a sound only.
  (4) "Screen Blank" in "Settings": 1, 2, 5, 10, 30 min, "Never" (never dark,
  for a reader neither); kept in flash behind the brightness; both written when
  the screen rests dark or a minute after the last change. A TOUCH FROM BEFORE
  A READER CAME COUNTS WHEN A PAGE IS OPEN (20 s from it) - what he saw at
  10:01:33 was 99's dark-at-once on the pairing page; on the home screen 99's
  rule stands. (5) "Device" under "System": Details, Account, Update, Factory
  Reset; "Settings" and "System" five rows each. (6) "Licenses...": the
  fourteen of index.txt, each one's text on a page that scrolls (textui.c).
- DECIDED FOR HIM, AND SAID: "Device" under "System", not beside it; "Never" is
  never; the home screen keeps dark-at-once; "Last played" kept for sounds.
- SEEN HERE: the bench of home.c, menu.c, pairui.c, textui.c, licenses.c and
  canvas.c, both sizes, 306 checks under the address checker; textui.c's lines
  over every license at both widths, 531,329 checks (nothing lost, nothing too
  wide, back as forth, each file byte for byte in the firmware's data);
  store.c's kept time on the PC; main.c's steps cut out; twenty-one faults put
  in, each caught; the pictures looked at; both firmwares built, no warnings;
  the heap 11.6 and 34.7 KB.
- NOT RUN: link.c (the 30 s; the box's words), main.c's part (the late write,
  home_updated after the trial). NOT SEEN: a board.
- NEXT: what he sees of it; 113, the card's check and "Eject Card"; then themes.
- SEEN SINCE, the Presto 13:22 - 13:26 (his log and picture; spike.md 66): 112
  runs from copy B; "Settings" and "Paired Readers" opened; two pairings, "Help"
  at the foot. Of the rest nothing said yet.

Delivery 113 (on top of 110, 111 or 112 - GitHub had 110 still, so the zip has
111's and 112's files too): "NOT SEEN", NOT "UNUSED". Files: PicoPanel/pairui.c,
pairui.h, link.c, link.h; whatsnew.h; README.md, notes/spike.md (66),
notes/handover.md, CLAUDE.md (the handover too), version.h (113). No
CMakeLists.txt of its own (112's is in the zip).
- WHY: the owner 2026-12-21 13:28, a picture of the Presto's "Paired Readers" -
  "Amazon AFTCUD6595 unused" - and: "The "unused" reader is actually just
  offline or specifically not open".
- FOUND: a pairing's last use is kept in memory (101); after a restart every
  pairing had none, and the row's word for that read as "never used".
- NOW: the row says "not seen"; the page before ending a pairing "Not seen
  since the panel started.", "Last seen 13:26.", "Seen since the panel started."
  (the time not known: link.c's word "seen"). The times are in memory still.
- SEEN HERE: 111's bench of pairui.c again (248 checks), 112's of the pages
  again; the list as his picture and the three sentences drawn, both sizes,
  looked at; both firmwares built, no warnings. NOT RUN: link.c's one word. NOT
  SEEN: a board.
- NEXT: 114, the card's check and "Eject Card"; then themes. His to say: the
  last call's day kept on the card.
- SEEN SINCE (13:33 - 14:08, the Presto's log and his words; spike.md 66's end):
  three sounds and a copy at once, nomem 0; Screen Blank stays lit with
  nothing playing.

Delivery 114 (on top of 110 - 113; GitHub had 110 still, so the zip has 111's -
113's files too): NOTES ONLY - SCREEN BLANK FOR THE FAQ; HOW MANY AT ONCE.
Files: notes/customer-support.md (3 new), notes/handoff-fpcBookManager.md (5, 6
new), notes/spike.md (66's end: three at once, its log; Screen Blank; how many
sounds), notes/handover.md, CLAUDE.md (the handover too), version.h (114).
whatsnew.h as 113's (notes alone).
- WHY: the owner 2026-12-21 13:53 "Changing the Screen Blank as no effect" and
  "What is the theoretical limit on simultaneous streams?"; 14:08 "Screen Blank
  makes sense and there is a good reason for it ... Add a note to
  customer-support.md regarding this as it should be mentioned in FAQ", "3 at
  once is fine and we're leaving some head-room for the Pico. What are the
  limits for the Pi Zero 2W (needs it's UI bringing in line with PicoPanel)".
- FOUND: his steps on the PC bench (1 min, raised to 30 by Settings' plus) stay
  lit 30 min - no fault; while a reader is sent anything, Screen Blank is not
  used (99, 112). fpcBookManager's bookmanagerd (read at 1ec56fc, not run) caps
  neither sounds nor downloads.
- SEEN HERE: both firmwares built with 114 in them, no warnings (no source but
  version.h other than 113's). NOT SEEN: a board.
- NEXT: 115, the card's check and "Eject Card"; then themes.

Delivery 115 (on top of 110 - 114; GitHub had 110 still, so the zip has 111's -
114's files too): THE SESSION'S HANDOVER, NOTES ONLY. Files: CLAUDE.md (the
handover of 2026-12-21 at its head), notes/spike.md (the end: a board of our
own, WiFi 5, the antenna), notes/handoff-fpcBookManager.md (5: the Pi 3B+,
compute modules), notes/handover.md, version.h (115). whatsnew.h as 113's.
- WHY: the owner 15:34 "write session handover"; 14:24 - 15:24 his questions -
  "How would a Pi 3+ do", "how about compute modules? What OS do they use?",
  "For the Pico 2W ... if PSRAM were added", "spec the same as a Pico Plus 2w
  with WiFi 5?", "wifi antenna. I can't see an obvious way to attach one to the
  Presto or Plus 2W".
- LOOKED UP, NOT TRIED: Raspberry Pi's RM2 product brief (its antenna on the
  module, modular certification); CM5 and CM0; Elecrow's Pico W5.
- SEEN HERE: both firmwares built with 115 in them, no warnings (no source but
  version.h other than 113's). NOT SEEN: a board.
- NEXT: 116, the card's check and "Eject Card"; then themes.

Delivery 116 (on top of 115, which GitHub has: 1c36c9b "Pairing good"): THE CARD
CHECKED BY OUR OWN CODE, ON THE PC FIRST. Files: PicoPanel/fatcheck.c, fatcheck.h
(new), tools/card_check.c (new), notes/spike.md (67), notes/handover.md,
CLAUDE.md, version.h (116). card_check.exe sent beside the zip, not in the
repository. CMakeLists.txt untouched: no firmware has fatcheck.c yet, and
whatsnew.h stays 113's.
- WHY: the ResTouch's card in the PC, 21:38 - "Windows claims there are errors and
  offered to fix them. I declined"; chkdsk without /f: 160 KB of lost chains;
  21:45 "I'd like our own code to check the card before I change it in any way".
- SEEN HERE: card_check on images made by mkfs.fat with faults put in; 600 with
  random damage under ASan and UBSan; card_check.exe under Wine on an image of his
  card's size. fatcheck.c compiled for the RP2350 (3 KB), not linked.
- NOT SEEN: card_check.exe on Windows or on a real card; the firmware was not
  built (nothing of it but version.h changed).
- NEXT: what it says of his card; then 117, "Eject Card"; then themes.

Delivery 117 (on top of 116, which GitHub has: a3b34e1 "Synch"): THE PANEL AND THE
CARD'S LIBRARY ARE TWO THINGS - link 3. Files: PicoPanel/ident.c, ident.h,
cardlib.c, cardlib.h (new), link.c, link.h, card.c, card.h, factory.c, factory.h,
main.c, pairui.c, CMakeLists.txt, whatsnew.h, version.h (117), README.md,
notes/spike.md (68), notes/handoff-epubunum.md, CLAUDE.md. NEEDS THE READER OF
EpubUnum's zip 854: an older one is told link 3 and its calls are refused.
- WHY: the owner 2026-12-24 14:45 "If you switch the SD Cards in the PicoPanels
  the Panels need re-pairing, this is obviously wrong"; the design his (15:20 -
  16:02), the spec epubunum's notes/Link-libraries.md.
- ident.c: id, nick and pairings in two flash sectors of their own, the 5th and
  4th from the end (store.c's are the 3rd and 2nd), written in turn with a
  SHA-256. Written from the main loop (main.c's ident_write), the screen dark for
  it, never while core 1 reads the card. A NEW ID is made: every reader pairs
  once more.
- cardlib.c: /.epubunum-library. "NOT THERE" AND "NOT READ" ARE TWO ANSWERS NOW
  (card_text_get): one failed read of picopanel-link.txt in a running panel had
  the other panel's id and pairings written over it - both panels then had one id.
- link.c: /libraries; `library=` on every call (400, 409), paths from the root,
  "changes", a revision that is a hash of the list, the slice's proof with the
  library in it. The link starts without a card, and pairs without one.
- The card changed or gone: what is being sent of it is cut (end_conn).
- Factory reset: the flash alone. No card needed, none touched - its catalogue
  stays too.
- card_read_text and card_write_text are gone; card_write_new never empties a file
  to write it in place.
- /library, /library/TEXT, /library-new on port 8000.
- A pairing just made is in flash some moments later (the main loop): the plug
  pulled in that moment loses it.
- SEEN HERE: both firmwares built (gcc 13.2.1, SDK 2.3.1), no warnings; the Presto
  .bin 7 KB bigger. link.c, cardlib.c, ident.c and sha256.c AS THEY ARE run on a PC
  as two panels with two cards, under UBSan, a reader in Python against them: 173
  checks - the swap running and powered off, during a book, the same path on both
  cards, reads that fail, writes cut short, a damaged file, flash that fails, a
  sector gone bad, the factory reset, a copied card. Faults put in were found, but
  for two that a second check behind them holds.
- NOT SEEN: a board. The flash written with a sound playing; the 0.1 s of dark;
  FatFs's own answers when a card is pulled in the middle of a read.
- NEXT: as before - the card's check and "Eject Card" (118 now); then themes. A
  library named on the panel's own screen: not asked for.

Delivery 118 (on top of 117, which GitHub has: 8f9cda4 "New PicoPanel"): A FOLDER OF
.mp3 FILES IS ONE BOOK ON THE PANEL. Files: catalog.c, catalog.h, card.h, library.c,
link.c (a word in a log line), whatsnew.h, version.h (118), README.md,
notes/spike.md (37, 69), CLAUDE.md.
- WHY: the owner 2026-12-28 16:30 - five audiobooks of .mp3 files were "145 new
  books".
- The count and "Library" alone; /books still has every file, the reader puts them
  together (spike.md 69).
- SEEN HERE: catalog.c run on a PC on such a card; both firmwares built, no
  warnings. NOT SEEN: a board; a reader.
- NEXT: as before - the card's check and "Eject Card" (119 now); then themes.

Delivery 119 (on top of 118, which GitHub has: c035cfe "mp3"): A SOUND TAKEN BY BLOCKS
IS PLAYING. Files: PicoPanel/link.c, link.h, main.c, home.h, whatsnew.h, version.h
(119), README.md, notes/spike.md (70), CLAUDE.md.
- WHY: the owner 2026-12-29 09:51 "PicoPanel plays all media types but the main menu
  display shows "Nothing is playing""; the Presto's log 09:48:37 - 09:49:20.
- FOUND IN IT: no /slice at all. ReaderTizen (its Feed.ts) feeds its player itself:
  pieces of 20 s by /book, 5 min ahead, then one about every 20 s. 112's box
  names a /slice alone. (Two causes were guessed before the log came - both wrong.)
- NOW: link.c's fed_block - pieces over 32 KB, each begun where one before ended,
  that one no whole multiple of 4 KB (a big picture read at once is cut into full
  512 KB): two such, it plays; a minute without one, it does not. "Last played"
  too. The screen dark for it as for a /slice (link_playing) - it is sent something
  for 0.3 s in 20.
- KNOWN: paused or left, the box says "playing" for up to a minute more; at a book's
  end, all given, it stops saying so up to 5 min before the sound does. To do better
  the reader must say it (put to the owner: a call "playing / paused / stopped").
- SEEN HERE: his log played back into link.c on a PC, right at each book; covers,
  indexes, a comic's pages, copies by blocks: none taken for a sound; 117's 173
  checks again; both firmwares built, no warnings of ours. NOT SEEN: a board.
- NEXT: as before - the card's check and "Eject Card" (120 now); then themes.

Delivery 120 (on top of 119, which GitHub has: 58f1763 "Sync"): A READER SAYS WHAT IT PLAYS - POST /playing. Files:
PicoPanel/link.c, link.h, whatsnew.h, version.h (120), README.md, notes/spike.md
(71), CLAUDE.md.
- WHY: what 119 cannot know. Agreed with ReaderTizen's session, 2026-12-29 10:19; its
  half is in ReaderTizen 1.0.13. Not on a TV or a panel yet, either half.
- THE CALL: /playing?library=L&path=P&state=playing|paused|stopped, signed as the
  others; when it changes and every 30 s; path is the file HEARD. Answer {"ok":true};
  400 another state, 404 "no such book", 405, 409, 503. Unknown fields: not looked at.
- ITS WORD IS TAKEN BEFORE WHAT IS SEEN of it, a /slice held open too (fed_says).
  Silent for 90 s: gone - but one whose pieces still come is told by them (119).
- PAUSED IS NOT PLAYING: link_playing is false, so the screen has its Screen Blank as
  if nobody were there. "paused on <reader>" comes after who plays and copies.
- A PIECE OF WHAT PLAYS GOES AS A /slice DOES (lconn_t.piece): not cut to two segments
  while another's sound waits; pages and covers give way to it.
- SEEN HERE: link.c on a PC: 396 checks of the call, four faults put in, each caught;
  119's replay and 117's 173 again; both firmwares built, no warnings of ours. NOT
  SEEN: a board; ReaderTizen itself against it.
- NEXT: as before - the card's check and "Eject Card" (121 now); then themes.

Delivery 121 (on top of 120, 963af8f "Sync"): THE FIRST CALL AFTER SOME MINUTES. Files: PicoPanel/knock.c,
knock.h (new), link.c, lwipopts.h, CMakeLists.txt, whatsnew.h, version.h (121), notes/spike.md (72),
CLAUDE.md.
- WHY: ReaderTizen's and ReaderRoku's logs, a silence of 5 to 15 s at a start; the owner, 2026-12-30
  18:57, with the Presto's log beside ReaderRoku's. spike.md 72 has the whole of it.
- lwIP forgets a device's hardware address after 5 minutes and asks for it by broadcast before it can
  answer: a SYN tells it now (knock.c, lwIP's LWIP_HOOK_IP4_INPUT). The log says who calls after a
  minute or more, and who was answered late.
- SEEN HERE: on a PC, lwIP itself with this lwipopts.h: without knock.c, the questions lost, no answer in
  5 s; with it at once, also after 400 s, and with another card at the address; cut packets and 20,000
  of rubbish, under the sanitizers. Both firmwares built, no warnings of ours. NOT SEEN: a board; that
  this was the silence.
- NEXT: as before - the card's check and "Eject Card" (123 now); then themes.

Delivery 122 (on top of 121): "FORMAT CARD" AT THE PANEL. Files: PicoPanel/menu.c, menu.h, home.c, home.h, main.c,
whatsnew.h, version.h (122), README.md, notes/spike.md (73), CLAUDE.md.
- WHY: the owner 2026-12-31 16:51 "I thought PicoPanel had a Format option..."; 17:04 "Yes, it needs to go in
  PicoPanel - I needed to format a SD for just kids books"; "Windows won't do it....". spike.md 73.
- "Settings", "System...", "Device...", "Format Card": card_format as it was, behind a page that says what is on
  the card, "Cancel" / "Format", and ten seconds with "Cancel". /format is still there.
- SEEN HERE: the pages and touches on a PC, both sizes; both firmwares built, no warnings of ours. NOT SEEN: a board.
- NEXT: the card's check and "Eject Card" (123 now); then themes.

Delivery 123 (on top of 122, which GitHub has: 68b632f "Sync"): A CARD NOT READ ASKS BY ITSELF. Files:
PicoPanel/card.c, card.h, home.c, home.h, menu.c, menu.h, main.c, whatsnew.h, version.h (123), README.md,
notes/spike.md (74), CLAUDE.md.
- WHY: the owner 2027-01-01 18:17 "just want to allow exfat as windows won't format fat32". NO EXFAT stands;
  122's "Format Card" comes up by itself instead when a card is exFAT, NTFS, GPT, Linux or blank.
- DECIDED FOR HIM AND SAID: a damaged or unreadable FAT32 card is NOT offered it (books may be on it).
- SEEN HERE, NOT SEEN: spike.md 74's end.
- NEXT: the card's check and "Eject Card" (124 now); then themes.

Delivery 124 (on top of 123, which GitHub has: 40a5553): A CARD PUT IN COMES BEFORE ANYTHING ELSE. Files:
PicoPanel/card.c, card.h, home.c, home.h, menu.c, menu.h, main.c, whatsnew.h, version.h (124), README.md,
notes/spike.md (75), CLAUDE.md.
- 123 BUILT AND SEEN by the owner on the ResTouch, 2027-01-02, a card formatted at the panel (122 too).
- WHY, AND WHAT IT DOES: spike.md 75, his words there.
- NEXT: the card's check and "Eject Card" (125 now); then themes.

Last number used: 124
