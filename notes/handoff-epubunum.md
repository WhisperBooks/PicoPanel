# For epubunum's session - from PicoPanel's, 2026-12-17

Written in PicoPanel's session, which cannot change epubunum: to be
taken over there (its own notes, its own words), then this file may go.
SECTIONS 0 - 9 (NOT 10, 11) ARE IN EPUBUNUM'S ZIP 809 (2026-12-19) as its
notes/picopanel.md: a new section here must be carried there too - until
809 nothing of this file had reached that repository.
Nothing here is decided for epubunum. What was seen with the SHIELD's
reader against PicoPanel (build 32, link 2), from PicoPanel's /log and
what the owner saw on the SHIELD (PicoPanel's notes/spike.md 16).

## 1. A download the reader does not show

After a Cancel and the book asked again, the reader was fetching the
whole book (PicoPanel's log: "sending ... from 0, 836614532 bytes",
11:03:08) while its screen showed no Download for that book and no
progress - the book was in its downloading list (uStreamBook.pas,
StreamDownloadBook: "it is being downloaded already"). Earlier
(10:42:18), a few seconds after a Cancel and some block reads, a send
FROM 68549920 to the book's end began that nobody had asked for on the
screen - likely a fetch of the reader's own (a resumed download, or its
stream cache) - and the owner's next Download was refused by PicoPanel
(below). The owner: "the reader appears to think I've already got it or
something as there's no download option. This also happened before".

To look at there: what the reader fetches after a Cancel and after its
block reads, and whether a download in progress is always shown with
its progress and its Cancel.

## 2. Asked again at once after a Cancel

PicoPanel sends one book at a time (its card has one stream). After a
Cancel it lets go when the reader's connection closes (its log:
"stopped by the reader"); a Download pressed again before that close
comes, or while a fetch of the reader's own runs, gets 503 "another
book is being sent - try again". The owner saw that message. Asked again
11 s after a Cancel, it was taken.

To look at there: Download held back until the cancelled fetch has
really ended; a 503 from a BookManager answered with a wait and a retry
(or "busy, try again"), not a failure.

Seen again 11:37:21 (the SHIELD's log): the reader's background
preparation ("prep: preparing Harry_Potter_and_the_Half-Blood_Prince.
epub" - 512 KB block reads from PicoPanel) began 0.1 s before the
owner's Download of another book; PicoPanel was mid-block and answered
503; the reader said "Not downloaded" and did not try again. PicoPanel
now (its delivery 36) holds such a request up to 5 s for its stream,
so this one would go; a retry on the reader's side still helps every
BookManager that is briefly busy.

## 0. The owner's direction (2026-12-17 13:36)

"Download/Upload is not the main focus of the PicoPanel - streaming
is. To get media on the thing the recommended method will be to copy
them to the SD. File transfer is a fallback method." What matters most
between the reader and PicoPanel is streaming: block reads, and the
reader's background preparation alongside its reading.

## 4. A Cancel takes a minute to end

2026-12-17 (the SHIELD's debug log, reader 0.0.808): "Cancel pressed"
at 11:47:12.807, "cancel asked for at 172 of 797 MB" - and "not
downloaded - cancelled (the fetching stopped 60.1 s after Cancel)" at
11:48:12.882. PicoPanel's log has the reader's close about a second
after the Cancel and PicoPanel then abort the connection (a reset), so
the fetching thread was not waiting on PicoPanel for that minute - 60 s
looks like a read timeout that the Cancel does not cut short. Until it
ends the book stays in the downloading list: no Download in its menu
(the owner's photo, 11:48:11: "Cover of this book" alone) - what the
owner took for "it thinks I've already got it". To look at there: a
Cancel that ends the fetch at once, or the menu offering Download (or
"cancelling...") meanwhile.

## 3. Block reads during a download

While a book is being sent, PicoPanel answers 503 to every book
request - a block read of another book (streamed reading) included. The
Zero's bookmanagerd may not have this limit. Either side may change:
noted, not decided.

## 5. /slice refused, then the book asked four times (2026-12-17 18:39)

PicoPanel's /log (build 47 on the Plus 2 W / ResTouch, link 2; its
notes/spike.md 20). The reader read Order of the Phoenix (798 MB) by
block reads, all taken; then, at 18:39:30, three GET /slice refused 401
"not paired" - from the same reader, seconds after its block reads
were accepted. PicoPanel has no /slice yet (it would have answered 404
"no such call" to a call that passed its check), so those calls failed
the pairing check itself: signed with an id PicoPanel has no pairing
for, a nonce or proof it did not accept, or not signed at all.
PicoPanel's build 47 did not log which; its delivery 49 does ("link:
refused 401 (not paired - <why>)").

Ten seconds later (18:39:40) the whole book was asked for, and then
again from byte 0 at 18:40:12, 18:40:47 and 18:41:28 while that first
send was still going at about 1.5 MB/s (bytes acknowledged
milliseconds before each) - each held 5 s, then 503. Whether that was
the reader retrying by itself or the owner's Download pressed with the
first send not shown (1, above) - the reader's log would say.

To look at there: how /slice calls are signed (against /book's, which
pass); what the reader does after a 401 "not paired" on /slice (falls
back to downloading the book?); and asking for a book from 0 while its
own download of it is still arriving.

## 6. A book moved between servers can be hidden (the owner 2026-12-17 23:31)

The owner's Windows reader (MONSTER, Win64) would not pair with
PicoPanel until its old reader config was moved aside. His reading:
"removing books from one server and adding them to another can hide
them from reader - needs investigation". What PicoPanel sends, for
comparing with what the reader keeps: /books gives each book as path,
name, folder ("Books"), size, modified - no book id (the catalogue's row
id stays in the panel); the same file on two servers is the same entry
but for the server's id. And server ids moved too: until 17:55
2026-12-17 the ResTouch's card carried the Presto's id (two panels, one
id, two addresses), then its own (b304f604-...). To look at there: what
the reader stores per book and per server, and what hides a book that
another server now lists - the old config the owner moved aside is the
evidence.

## 7. A download that keeps nothing - for timing where a book cannot be kept (the owner 2026-12-18 00:49 - 00:52)

The owner: the Ember32 (the Amazon Ember 32" TV, Fire OS 8 - the Delphi
reader's Android 32-bit build) "is basically a FireTV Stick with a TV
built around it. Quite likely this will not be able to download an
antire 800M book ... It may be a good idea to simulate a download -
i.e. do everything but store it." And (00:52): "this apploes to other
builds as well such as WebOS, Vega and possibly TVOS which are their own
repos".

WHY PICOPANEL WANTS IT: a panel will sit beside such a TV in a room far
from the router - both ends on a weak signal (the owner 00:42: "exactly
the kind of placement" of home use; PicoPanel's CLAUDE.md, MEASURING).
PicoPanel can time its own sending to a PC there, but the reader's
radio, its fetching and its link code are only in the test when the
reader itself asks for the book - and it cannot, where there is no room
to keep it.

WHAT THE READER DOES TODAY (read in epubunum at 3d47395, 2026-12-18 -
Link-protocol.md 7, demos/EpubReader/src/uStreamBook.pas; not run):
- 1 GiB is always left free (STREAM_KEEP_FREE). Download book is
  refused when the book would leave less: Order of the Phoenix
  (836614532 bytes, 798 MB) wants about 1.8 GiB free.
- The copy in the cache is made only when the book fits in half of what
  is free beyond that 1 GiB (the copies kept counted in): about 2.6 GiB
  free for the same book with no other copy there.
- Every whole-book fetch (Download book, the cache's copy, an offer
  taken) goes through FetchWhole, which logs each tenth of the book and
  takes a rate cap.
- The Ember32's own free space is not known here - its log's "no room:
  N MB free, ..." line says it.
- notes/OtherPlatforms.md: "All the "other" readers STREAM ... None
  keeps copies until it can read the free space" - the Apple TV's
  (ReaderTVOS), the Vega sticks' (ReaderVega), a web reader for webOS
  and Tizen (proposed).

ASKED, for epubunum to decide how:
1. THE DELPHI READER: a fetch of a whole book that keeps nothing - the
   same calls, the same pacing as a real download (GET /book?path=P&
   offset=N to the book's end), every byte counted and thrown away, no
   room asked for; its log the same lines as a download's ("download:"
   each tenth) and at the end the bytes, the seconds, the MB/s and what
   failed on the way. Reached from somewhere a tester can find on a TV
   with a remote. Nothing changes on the wire: to PicoPanel (and
   bookmanagerd) it is a download.
2. THE OTHER READERS, EACH IN ITS OWN REPOSITORY (ReaderTVOS,
   ReaderVega, the web reader when there is one): the same test, by the
   same calls - they stream only, so it is the one way to time a whole
   book to them at all. Their sessions take it from epubunum's notes;
   PicoPanel's session cannot reach them.
3. A SECOND MEASURE THAT NEEDS NO CODE, for whoever tests first: open
   the book on the device and read it - PicoPanel's /log times every
   512 KiB block ("link: ... bytes in ... s"). That is the streaming a
   TV really does; the fetch above is the sustained load beside it.

WHAT THIS SHOWS UP IN PICOPANEL (its own to do, said here because it
decides what such a reader can do at all): PICOPANEL HAS NO /slice YET
(5, above). A reader that keeps no copy plays a book's audio only
through the server's /slice (Link-protocol.md 7, PLAYING ITS AUDIO) -
so a streaming-only reader (the Ember32 without room, and every "other"
reader) can read a PicoPanel's book but, as read there, not play its
sound. Read in the protocol and the reader's code, not tried on a
device: what the reader does when /slice answers 404 is epubunum's to
say (5 asks the same of a 401).

## 8. PicoPanel's name, nick and "no card" since its build 56 (2026-12-18)

What a reader now sees of a PicoPanel - done in PicoPanel at the
owner's word (09:06 "go ahead"), for epubunum's notes to take or put
right:

- ITS NAME IS ITS OWN: "PicoPanel-" and the last four digits of its id
  ("PicoPanel-f204"), where every panel was "PicoPanel". Why: Link-
  protocol.md 6 has the reader find its token by the NAME - two panels
  of one name were one to it. A pairing made with a panel before its
  build 56 is under the old name. To look at there: whether the Delphi
  reader's linkIds (zip 649) carries such a pairing over by the id, and
  what two BookManagers of ONE name do to it at all (bookmanagerd on
  two machines of one name would be the same case).
- ITS NICK: "nick" in its announcements and /info when its owner gave
  one (port 8000's /nick/TEXT) - as Link-protocol.md 2 has it. Up to 32
  bytes of UTF-8, no control character, quote or backslash.
- NO CARD IS NOT "NO BOOKS": /books and /book answer 503 {"ok":false,
  "error":"no card in the panel now - its books are not gone"} while
  the panel has no card (or cannot read it). Until build 56 /books
  answered 200 with an empty list. The owner 08:57: "every ejection/
  insertion cycle causes the reader to re-fetch the books even if none
  have changed". To look at there: that a 503 to /books leaves the
  reader's books as they are (7: "a failed list does not undo that"),
  how they are shown meanwhile, and WHAT IS READ AGAIN when books come
  back that the reader has seen before - their details are known by
  server id, path and size, and nothing of those changed.
- SINCE BUILD 59 a second 503, with the card in: "the card's books cannot
  be read just now - they are not gone" - a read failed, or a damaged
  catalogue is being made again; ask again, it mends itself within
  seconds when the card is sound. A /books list may also be CUT short
  (the connection closed before its Content-Length) when a read fails
  halfway: a list that failed, not a short list.
- SINCE BUILD 60 a reader that cannot listen pairs itself (Link-protocol.md
  6a): POST /pair and /pair/confirm, the code on the panel's screen, the
  token kept under id= (or client= when that is the id). Run on a PC
  with ReaderWebOS's own Link.ts (c658932) against the panel's link.c:
  paired, proved, the books listed, blocks read. Not seen on a TV. Its
  sound needs /slice: since build 62, below.
- SINCE BUILD 62 /slice: signed in its address (12b) or by the headers, by
  Range relative to it, 206 / 200 / 416 as bookmanagerd, HEAD too. Three
  sounds at a time for a panel: the same reader's fourth ends its own that
  has moved least, another reader's is answered 503 "others are listening
  already - try again". A paused player keeps its connection 30 minutes.
  SECTION 5's THREE 401s ARE LIKELY EXPLAINED: until 62 the panel did not
  know a proof in the address - "not signed at all", for any /slice so
  signed (read in the code, the SHIELD's own calls not seen).
- SINCE BUILD 60 a panel may be DOWN for its tests: "bye" twice, then no
  announcement and every connection refused, until it announces again.
- NOT CHANGED: /books' entries - path, name, folder, size, modified; no
  book id, no hash. The owner 09:04, on the reader's library store: "it
  should be possible to find out which server(s) had a book as there
  may be multiple copies". If the reader wants more from a server to
  know one book on two of them (a hash of the file, the EPUB's own
  identifier), PicoPanel can give it - a hash costs it some six minutes
  of card reading for an 800 MB book, once, kept in its catalogue.

## 9. The Android reader frozen, then closed, while a streamed book's sound is opened (2026-12-19 01:29)

SEEN: the SHIELD's reader 0.0.808 (its log says "140a591": built with zip
808 in before that was committed - the code is 3d47395's), Order of the
Phoenix (798 MB) streamed from a PicoPanel (build 68) at a weak signal
(-71 dBm, some 0.3 MB/s). Play pressed: the window dead, then the reader gone.

ANDROID'S OWN RECORD (adb shell dumpsys dropbox --print data_app_anr, 01:29:55):
"Input dispatching timed out ... is not responding. Waited 5000ms for
KeyEvent". The main thread, at 01:29:51:

    android::MediaPlayer::prepare()
    android.media.MediaPlayer.prepare
    com.embarcadero.rtl.ProxyInterface.dispatchToNative

THE CAUSE, read in the source: TfrmMain.OpenClipAudio (uMain.pas) calls
FPlayer.OpenUrl in the window's thread; TAndroidReaderPlayer.Open
(uPlayerAndroid.pas) calls setDataSource and then prepare, which returns only
when the player has read enough of the audio OVER THE NETWORK. The reader's
log: "clip 0: opening its audio" at 01:29:27.729, nothing more from that
thread after .28.405. Any slow server does this, not PicoPanel alone; with the
book on the device (OpenPart) prepare reads a file and is quick. Zip 321 met
the same close by Android for a copy made in that thread.

TO DO THERE:
1. prepareAsync with its listener (or the open in a thread), the window
   saying "opening the sound ..." with a way to cancel; getDuration, the seek
   and start only once it is prepared; an error or too long a wait said.
   The iOS player does it so already (uPlayerIOS.pas: StartAt keeps the
   place in FPendingFrom until Ready, Watch starts it) - read in the code.
2. THE COPY (StreamCacheBook) begins 10 s after the sound is asked for, not
   after it plays: here it took the network while prepare was still waiting.
   Begun when the sound has started, it is "the sound first" as meant.
3. That copy had first dropped another book's copy (1000 MB) to make room,
   and then failed after 4 MB: room made when the new one is in, or nearly?
4. Its "Read timed out" came 13.5 s after it began, with a 60 s timeout set
   (TLinkClient) and bytes still being acknowledged each second on PicoPanel's
   side - and one second after Android's dump of all threads. LIKELY, NOT
   PROVED: the dump's signals broke the select, and Indy took that for a
   timeout. If so it is a result of the freeze, not a cause.

## 10. With 9 mended: a book closed and opened again at once (2026-12-19 11:42)

SEEN, the SHIELD's 0.0.812 ("Opening the sound" shown, the window alive - 9.1
is done) and PicoPanel's build 69 in a poor place: Order of the Phoenix played
(ready after 28.5 s), stopped after 4 s, the library, the same book opened:
"Not opened ... BookManager did not give the book's bytes at 5767168: HTTP/1.1
503 Service Unavailable". (812's source was not on GitHub; what follows is from
the two logs.)

1. THE READER'S OWN COPY HELD THE SERVER: StreamCacheBook's fetch of the whole
   book went on after the book was closed, and began again at 34228476 just as
   the reader opened the book - the panel had one stream, the copy's. PICOPANEL
   MENDS ITS SIDE in its delivery 70: a block is sent beside a copy. An older
   panel refuses still: a 503 to a block asked again a few times over some
   seconds, the copy stopped meanwhile, would open the book there too (2, the
   same).
2. THE PLAYER LOOKS TO BE KEPT OPEN after the book is closed (LIKELY, NOT
   PROVED): the panel never saw the sound let go of - no "over" line in 13
   minutes -, and the copy was held back for a player that still took its sound
   for some 40 s after the stop. If so: reset or release it when a book is
   closed; on a slow network the next book opens slower for a sound nobody
   hears.
3. 28.5 s TO THE FIRST SOUND: 5.2 MB had gone to the player after 15 s and it
   was not ready. Likely the .m4b's index (one file of 29 hours, its "moov" at
   the end), which the player must have whole. Beside it the reader asked four
   blocks of 512 KB, at twice the sound's share until PicoPanel's 70.

4. THE COPY GOES ON AFTER THE BOOK IS CLOSED: seen again 14:50, 105 of 568 MB of
   a book left for the library. The owner 14:56: "Getting reader to stop after
   you return to library" - in that session. DONE, seen 15:12 and 15:18: the copy
   and the player both gone with the return.

## 11. Audiobooks from a panel: ui-audio-only.md's slice 3 (2026-12-19 14:29)

The owner put an .m4b on a panel's card and asked why it was not listed. SINCE
PICOPANEL'S 73 - 74 IT IS: every .m4b, .m4a and .mp3, beside the .epub files.
bookmanagerd lists .epub alone still. What was read in 0.0.815: such a book
comes into the library; opened, OpenAudioBook hands its bookmanager:// name to
TAudioBook.Create, which looks for a file on this device: "the file is not
there" (uAudioBook.pas) - not seen yet, read.

WHAT THE PANEL GIVES, all of it the link's calls as they are:
- /books: an entry like any other - "path" from the card's top ("/Dune/Dune
  01.mp3"), "name", "size", "modified", "folder" always "Books". NO KIND: the
  name's end says it.
- /book?offset=&length=: blocks of it, for its facts. Seen for an .epub of the
  same size: 512 KB in 0.4 - 1 s at a fair signal, 2 - 3 at a poor one - so
  only the parts needed, not the whole index (29 hours' is some 12 MB).
- /slice?offset=0&length=<its size>: the sound, by Range, 12b's signed address;
  without type= the answer is audio/mp4 or audio/mpeg.
- A FOLDER OF .mp3 FILES is one entry a file; the paths say which lie together.
- cover.jpg / folder.jpg beside it: NOT to be had - no call gives a file that is
  no book. If wanted, the link says how first.

TO DO THERE, as it looks from here: TAudioBook over a stream (its readers take a
TStream already; only its opening is a file's), in the thread it has; the player
given the /slice address whole; one name for a folder of .mp3 files (its section
9's fault too); covers not looked for as in an .epub - read in the code, not
seen: nothing keeps the cover maker from a streamed .m4b; Link-protocol.md 5:
"404 unless the path is an .epub" and what /books lists; bookmanagerd the same.
Readers that do not know them (webOS, Vega) are given them by a panel already.

SEEN SINCE (2026-12-19 15:10 - 15:21): the owner's reader opens an .m4b from
both panels and plays it. Two things in the ResTouch's log, not the Presto's
(another device):
- ITS FACTS WERE READ THREE TIMES (15:10:09, :11, :15): the same four blocks,
  1.6 MB, each time - 8 s from the first to the sound's asking.
- THE PLAYER TOOK THE INDEX TWICE as it looks: "asked from 505.3" at 15:10:17
  and again 15:10:27, 12.1 MB taken for an index of 6.0. 21 s to the sound where
  once would be some 10. Is it opened twice (asked again while it prepares)?

## 12. A panel that was reset: two of one name (2026-12-19 17:02)

THE OWNER, with the SHIELD's "Private library" (0.0.819): "So which one is
Presto?" After /factory-reset (PicoPanel 77) a panel is a new BookManager: a new
id, its nick given again. The list had "Presto - not paired" (heard: the new
one), "Presto - paired - not on the network" (the old id), and two "PicoPanel -
paired - not on the network" (ids from before its build 56).
- NOTHING THERE FORGETS A PAIRING, as read in 815's uMain.pas: choosing a paired
  row asks again whether it is heard; "Take it off" (Books folders) removes the
  books, not the token. Wanted: "Forget it" on a row not heard.
- TWO ROWS OF ONE NAME: something to tell them by - "(old)", when one is heard
  and the other is not, or the end of its id.
- "pairing through your account" is said of a panel that takes no tickets, whose
  own answer says so: it never will. Better its other way: the code.

## 13. A HOUSE WITH A PANEL ALONE CANNOT PAIR THE READER (2026-12-19 17:36)

THE OWNER, after "forget everything" (0.0.820) and with every installation taken
off the link site ON PURPOSE (17:38): "I removed everything on link so I could
only pair with panel" - "Should be able to pair". He could not. It is the first
thing the buyer of a panel will do.

WHY, read in 5e1086a's uMain.pas: with nothing paired StartPairing goes to the
link site's box alone. Not in an account: a code for a site the panel is not on.
In an account: Close, nothing else. The 6-digit way (SITE_ROW_SIX, StartLink) is
offered only when the site cannot be reached or its code has run out. Until
StartLink the reader's link does not run, so a panel cannot ask it either
(its /readers does not list it).

WANTED, in this order:
1. A BOOKMANAGER HEARD THAT TAKES NO TICKETS ("ticket" false in its /info) is
   listed at once by its nick, whatever the link site says, and pairs by 6a, as
   webOS and Vega do it: the reader asks (POST /pair), the code is on the PANEL'S
   screen, typed on the reader (POST /pair/confirm). PicoPanel has it since 60.
   No PC, no account, no internet.
2. Until then: "Pair with a code instead" (SITE_ROW_SIX as it is) in the box
   whenever a BookManager heard is refused or takes no tickets.
The link site first is right where BookManagers are in an account; for a panel
it is the wrong door.
Small: the note names the last one refused only, and ends in two full stops.

## 14. Pairing thought through again - a proposal (2026-12-19 18:18)

THE OWNER, the pi5 paired at last: "that worked but was a bit weird ... reader
needs changing and some thought". A PROPOSAL; its direction - the library shows
the code, it is typed on the reader - had his "Yeah" (18:21), and: "people may not
want to use link site anyway - probably a premium option".
SO, IF IT IS ONE: all of this has to work with no account, and the reader asks the
site nothing until "Sign in" is chosen (0.0.820 registered itself there as soon as
the box was opened: its log, 17:31:43). fpcBookManager's panel shows "Link site -
join" first while it is in no account: that goes to the end of its list too.

WHAT WAS WEIRD: the method came before the library (a box about the link site,
then which one); the boxes say what to do on another machine and offer Back; the
code's direction depends on who began; with nothing paired and in an account
there was no way on (13); old pairings cannot be taken away (12).

ONE SCREEN, "Libraries": every BookManager heard and every one paired, by nick.
| It is | Its row says | Chosen |
|---|---|---|
| paired, heard | its books | opens it |
| heard, same account | "pairing..." | nothing to do: the ticket |
| heard, anything else | "not paired" | pairs, below |
| paired, not heard | "away" | Look again / Forget it |
Under them: "Sign in to pair them all" (the link site) - an extra, never a gate.
Nothing heard: what to look at (is it on; the same network).

PAIRING IS ALWAYS THE SAME: choose the library on the reader, type there the code
THE LIBRARY SHOWS (Link-protocol 6a, the reader asks). Shown by a PicoPanel and by
fpcBookManager's panel on their screens, by BookManager in its window, by a server
with no screen in its admin program - which the reader says. A ticket refused, or
not taken, goes on to this by itself: no error first.
6, the code shown by the reader, stays for who begins at the other end.

TO BE CHECKED THERE: that each BookManager answers 6a and shows its code; one
with the code turned off ("--code-pairing off") is to say so on its row; six
digits by a TV's remote, as webOS has it.

## 15. Seen on the SHIELD, 2026-12-20 13:41 - 13:44: two boxes, and whose name

THE OWNER, pairing the SHIELD with the ResTouch panel (build 90, nick "ResTouch",
name "PicoPanel-08ea"), two pictures of the reader:
- THE READER ASKS (6a): "Pair with ResTouch - ResTouch shows a code of 6 digits now
  - on its screen, in its window, or in its admin program. Set it here, then Pair."
  with rows "Digit 1" to "Digit 4" in sight, 5, 6 and Pair below the box's edge.
  He: "I'll get the layout fixed".
- THE PANEL ASKS (6; `/pair/1` on its port 8000): "Pair with PicoPanel-08ea - Type
  this code on PicoPanel-08ea: NNN NNN. It works for 5 minutes. Not you? Refuse."
  He: "Note the non-nick name".

WHY THE NAME THERE: the panel's call is `POST /pair?client=PicoPanel-08ea&id=<its
id>` with `X-Link-Client: PicoPanel-08ea` - the name, by which pairings are kept
(Link-protocol.md 6); its nick goes out in its announcements and /info only (8).
The reader has the nick already: the id in the call is the id of a BookManager it
has heard ("ResTouch" in the other box comes from there).

PROPOSED, THE READER'S: in the box of a pairing asked FROM OUTSIDE, show the nick
of the BookManager heard under the call's id, the name where none is heard or it
has no nick - as the "Libraries" list does (14). Nothing in the protocol changes.
OR, should the reader rather be told: the panel can add `&nick=` to the call - a
word in Link-protocol.md first. Not done; the owner has not chosen (13:45).

"THE READER'S ASK DID NOT REACH THE PANEL" STOOD HERE IN DELIVERY 91 AND WAS WRONG -
PUT RIGHT IN 92. The owner 13:48: "There is nothing shown in the log when Shield
tries to pair first", and from that it was concluded that no POST /pair had come.
The panel's /log, seen whole at 14:21, has it:

    13:37:03 link: NVIDIA+SHIELD+Android+TV at 192.168.1.60 asks to pair - its code
             is on the panel's screen, 5 minutes

THE SHIELD'S ASK ARRIVED AND WAS ANSWERED. A second asking while that code is good
(the box of 13:41) is answered the same and was not written into /log until build
92 - that silence was the panel's, mended there ("asks to pair again - the code on
the panel's screen stays, N s more"). NOTHING OF THIS IS THE READER'S TO MEND; what
stopped the pairing at 13:41 was the box's layout, which zip 822 changed, and he
14:21: "pairing is good now".
- SMALL, also the panel's and mended in 92: the name came in X-Link-Client with +
  for its blanks and was shown so; + is a blank there now, as in the address.
  (Link-protocol.md 5: "URL-encoded name" - %20 or +, both are taken.)

THE DIRECTION, the owner 13:48: "I guess that reader asking to pair with ResTouch
is the correct way to do things" - 14's: the reader asks, the library shows the
code, it is typed on the reader.

## 16. A book of sound was "REALLY slow to start" - the panel's /log (2026-12-20 14:18)

THE OWNER 14:21, the SHIELD (zip 822) and the ResTouch panel (build 90): "book
streaming was REALLY slow to start"; 14:22: "PicoPanel is StreamingFirst - it
should at least stream fairly well". The book: /potter/Harry_Potter_and_the_
Deathly_Hallows.epub, 1379 MB, its sound one file of 1372 MB with a 16.1 MB index
at its end. FROM THE FIRST BLOCK ASKED TO THE SOUND ASKED FROM ITS BEGINNING: 78 s
AT LEAST (the paste begins at 14:18:06, in the middle of the first blocks).

| When | What the reader asked of the panel | The panel's part |
|---|---|---|
| 14:18:05 - :10 | the book's tail (463 KB) and its blocks at 5.0, 0 and 6.5 MB - twice, one after the other | each in 0.3 - 0.9 s, 1.0 - 1.6 MB/s |
| 14:18:13 - :23 | blocks at 5.5, 6.0, 4.5, 0.5, 1.0 MB, 3 - 5 s apart | the same |
| 14:18:23 - :44 | NOTHING, 21 s | - |
| 14:18:44 - 14:19:11 | the tail and the blocks at 6.5, 5.0, 0 a third time; then 6.5, 4.5, 1.0, 0.5 again | 1 - 9 s each: the sound goes first |
| 14:18:45, :46 | THE SOUND, from 0, then from 1355.9 of 1372.0 MB: its index | 3.1 MB after 5 s, 7.7 after 15, 11.8 after 30 |
| 14:18:59 - 14:19:34 | ANOTHER BOOK, Harry_Potter_and_The_Goblet_of_Fire.epub: its tail and nine blocks of its first 4.7 MB | 1 - 4.7 s each |
| 14:19:23 | the sound from 0 again: the index is in, it can play | 38 s after it was first asked |
| 14:19:34 - :45 | the whole book (the copy, 10 s after the sound) - stopped by the reader after 11 s | crawled, as meant |

WHAT IS THE READER'S IN THAT, for its session to judge:
1. 39 s PASSED BEFORE THE SOUND WAS ASKED AT ALL: 13 blocks of the book first (the
   same four twice), then 21 s in which the panel was asked nothing. Was that the
   owner's own time (a box, a button), or the reader's? Its log of 14:18 says.
2. THE SAME BLOCKS THREE AND FOUR TIMES in a minute (the tail, 0, 5.0, 6.5 MB) -
   Link-protocol.md 7 has "the last 32 kept": kept per opening, it seems, and the
   book is opened several times (5 here was the same, 2026-12-17).
3. NINE BLOCKS AND THE TAIL OF ANOTHER BOOK while the player waited for its index: with the
   repeats, some 9 MB of blocks beside 16 MB of index, over one panel's WiFi (1.0
   - 1.6 MB/s in all, here). Which part of the reader reads a book that is not
   the one opened, and can it wait until the sound plays?
4. THE INDEX ITSELF: 16 MB before the first sound, each time the book is opened -
   a quarter of a minute at this panel's best. Kept on the device between plays
   (it is the file's last 16.1 MB, and the player asks for exactly that), a book
   played before would begin at once.

AGAIN AT 14:38, the same two (Harry_Potter_and_The_Order_of_the_Phoenix.epub, 836
MB, an index of 10.3 MB): 58 s FROM THE FIRST BLOCK TO THE SOUND ASKED (14:38:22 -
14:39:20), then 20 s for the index. In those 58 s: the book's tail four times,
its blocks at 2.0 and 5.5 MB four and five times, its first 5.5 MB block by
block 3 s apart, and twice nothing for 11 and 16 s.

WHAT IS THE PANEL'S, and done or to do there (PicoPanel's spike.md 50, 51):
- Blocks beside a sound whose player waits had four segments on the way each,
  the sound fourteen: with two blocks going the sound fell to 0.28 MB/s. Two each
  since build 92.
- The sound alone is slower from a panel than a block alone (some 0.65 against 1.0
  - 1.6 MB/s): found in how its bytes were read from the card; read in whole
  pieces since build 93. What that gives is the panel's to see.

THE READER'S SESSION'S ANSWERS TO 1 - 4 (given to PicoPanel's by the owner 14:54;
"from the code at 0.0.822 and the panel's times" - its own log of 14:18 not seen):
1. THE SOUND IS ASKED WHEN PLAY IS PRESSED, never while a book opens. That was the
   book's first opening on the SHIELD since "Forget everything": the 39 s were the
   reader opening it - the book read twice over, the text, then some 21 s of its
   own work (words, chapters, ITS index of the book). The page's reads at 14:18:44
   and the sound at :45 are a second apart: likely none of it the owner's time. A
   second opening skips all of that. Nothing built.
2. EACH OPENING OF A BOOK KEPT ITS OWN BLOCKS, and one book is opened many times
   (the first page, the whole read, each page loader, where the sound begins, the
   cover). ZIP 823 keeps blocks for every opening of the same book (64 blocks, ten
   minutes): nine asked where the panel saw twenty-one, none of the eight beside
   the sound.
3. THE BACKGROUND PREPARATION starts on the next book 15 s after an opening ends
   (14:18:44 + 15 s = 14:18:59, Goblet of Fire's first block); it knew of the
   library showing, not of the player. ZIP 823: nothing read from a server while a
   streamed sound is asked for and not yet heard; on again 15 s after.
4. THE SOUND'S INDEX KEPT BETWEEN PLAYS: possible, not as the sound is played now -
   the player is given the server's address and asks it itself, so the reader
   never sees the sound. The reader would have to sit between them with its own
   local /slice, as web libraries' sound does already. Not built.
FOR THE PANEL: with 823 a sound's start has no blocks beside it - what build 93
gives the sound alone can then be read straight off its /log.

ZIP 823 SEEN FROM THE PANEL (the Presto, build 93, and the SHIELD's log of 0.0.824,
2026-12-20 15:03 - Order of the Phoenix, opened before): FOUR BLOCKS came to the
panel where there were twenty and more (the reader's lines: "0 block(s) asked ...
1 had", then "3 ... 0 had" and "1 ... 3 had"); NOTHING of another book between
"prep: a streamed sound is waited for" and "sound: heard"; the copy begun 10 s
after and stopped with the book closed ("stopped by the reader", 4 s). From the
key to "sound: heard" 24.5 s: 4.4 the opening from its index, 16.8 "sound: ready
after 16775 ms" - the index, 10.3 MB at the panel's 0.66 MB/s, which is the
panel's to mend (its spike.md 52). The two clocks: the panel's some 2.6 s before
the SHIELD's.

## 17. PicoPanel's word on what epubunum's notes leave "the owner's and PicoPanel's to say" (2026-12-20 15:20)

Read: epubunum's notes/picopanel.md at 3a614d0 (15:11), "16's four questions,
answered here", "15's proposal, built", "Zips 823 and 824 seen". The two logs of
15:03 read the same from here (PicoPanel's spike.md 52). The owner has not chosen;
this is the panel's side for him to weigh.

THE SOUND'S INDEX KEPT ON THE DEVICE (16's 4) - (b), NOT (a):
- (b), the reader for the index and the server's /slice for the sound, keeps what
  the panel does by /slice: a sound goes before books and blocks for its first
  bytes, a whole book (the reader's copy) crawls while a player waits, and /log
  says how a sound went. A range in the sound's last 32 MB fetched by blocks is
  nothing new to the panel: blocks of a book, at a block's speed.
- (a), everything by blocks, takes all of that away for a sound: to the panel it
  is a reader turning pages. And once the reader's copy has the card's one stream
  (10 s after the sound is heard), a block is sent "beside the book being sent" -
  read as a sound's bytes are, at a sound's speed, eight segments at the most.
- "A THIRD QUICKER THE FIRST TIME" BY BLOCKS IS THE PANEL'S FAULT, NOT A REASON:
  a sound alone at 0.63 - 0.67 MB/s where a block has 1.0 - 1.6 is being mended
  there (builds 93, 94 and what follows). What stays true when it is mended is the
  other half: 17 s off every play after the first.
- Either way behind a switch and on one player first, as written there.

THE SOUND ASKED WHEN THE BOOK'S PACKAGE IS KNOWN, not when it is played: nothing
against it from the panel. A sound is first for its first bytes whoever asks, so
a book opened and not played holds other readers' blocks and copies back for the
length of its index. With (b) built that is a book's first opening only.

`&nick=` IN THE PANEL'S CALL TO A READER (15): not needed as things are. The panel
asks only readers it has heard (/readers lists them by their announcements), and
one that hears the panel's has its nick. A line in the panel if Link-protocol.md
gets the word; not before.

A SOUND FROM A PANEL IS QUICKER SINCE ITS BUILD 96 (the Presto and the SHIELD's
0.0.826, 2026-12-20 16:01 - 16:05): 0.80 - 0.88 MB/s where it was 0.63 - 0.67 -
"sound: ready after 10675 ms" for an index of 8.4 MB, 17253 ms for one of 14.1.
More is being done there (build 97). For 16's 4: what blocks would save a first
play is shrinking; what a kept index saves every later play is not.

WITH BUILD 97 A SOUND GOES AT A BOOK'S SPEED (both panels' /log, 2026-12-20 16:17 -
16:27, the SHIELD): the Presto 1.12 - 1.13 MB/s, the ResTouch 1.16 - 1.30. An
index of 14.1 MB in 12.5 s, 16.1 MB in 13 s (38 s that morning), 6.4 MB in 6 s.
THE PANEL HAS NO MORE TO GIVE THERE: what is left of the wait for a sound is the
index's size, every play - the reader's to keep (16's 4; 17: its (b)).
THE PANEL'S SCREEN IS DARK WHILE IT SENDS, FROM ITS BUILD 98 (the owner 16:30):
nothing for a reader in that - a code a reader asks for (6a) lights it.

## 18. A pairing can be ended at the panel, from its build 100 (2026-12-20)

THE PANEL HAS PAIRING ON ITS OWN SCREEN NOW: the readers it hears, one touched, the
code the READER shows typed on the panel (6, as /pair/N and /code did from a PC);
and for a reader that asks itself (6a) the code on the panel with "Refuse".
NEW FOR A READER: "PAIRED READERS", ONE TOUCHED, "END IT". The panel forgets that
reader's token and its sessions and writes its card. THE READER IS NOT TOLD - link
2 has no call for it. Its next signed call is answered 401 {"error":"not paired"},
as after a panel was reset (12).
ASKED OF THE READER, no hurry: a 401 "not paired" from a BookManager it holds a
token for means the pairing is gone - say so and offer to pair again, do not ask
again and again with the old token. If it does that already for 12, nothing is to
do. "Refuse": POST /pair/confirm is answered 403 "no code is offered now: ask
again", as when a code is too old.
THE PRESTO IS THE OWNER'S MAIN PANEL, THE RESTOUCH THE BACKUP (2026-12-20 19:12).

## 19. One reader, two pairings on a panel: has its id changed? (2026-12-20 19:39)

THE PANELS' NEW LIST OF PAIRINGS (their build 100) SHOWS, the owner's: the Presto
"NVIDIA SHIELD Android TV" twice; the ResTouch "MONSTER" twice and the SHIELD once.
A panel keeps a pairing BY THE READER'S ID (X-Link-Id; `id=` or `client=` of
/pair): the same id pairing again replaces its old pairing. Two rows of one name
are therefore two ids from machines of one name.
ASKED OF THE READER: does a reader keep ONE id for good - through "pair again", an
update of the app, a debug and a release build on one machine, the Delphi
BookManager's reader and another on MONSTER? If any of these makes a new id, each
leaves a dead pairing on every BookManager it was paired with; a panel keeps
eight and drops the oldest for the ninth - which may be a live one.
The panel's part (its build 101): each pairing's row says when it was last used,
so the dead one can be ended there.

## 20. Panels and libraries (2026-12-24, delivery 117) - TAKEN OVER THERE ALREADY

Not an ask: epubunum's notes/Link-libraries.md is the spec, its zip 854 the reader.
Until every other reader (webOS, Vega, tvOS) speaks link 3 it cannot use a panel of
117: /books without `library=` is answered 400 "no library given".
