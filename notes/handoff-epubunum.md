# For epubunum's session - from PicoPanel's, 2026-12-17

Written in PicoPanel's session, which cannot change epubunum: to be
taken over there (its own notes, its own words), then this file may go.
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
