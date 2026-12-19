# The WiFi network: what the panel can join, and what it cannot

Written 2026-12-19 (delivery 79). How the panel is put on a network: notes/
spike.md 13 (the plan), 32, 35, 36, 41. THIS FILE: the limits, of the radio, of
the firmware as it is (build 78), and of the fallback to come - the password
typed on the panel itself (the owner 16:41: "There should also be a manual
fallback method - horribly that will need a way to enter password"; 16:47, of
the limits below: "its a fallback anyway so we can live with it").

How each line is known: CODE - read in this firmware or the SDK's driver; STD -
the WiFi standard, looked up 2026-12-19; NOT SEEN - reasoned, no board or network
tried it.

## 1. Which networks

| Network | Today | |
|---|---|---|
| WPA2 with a password | joined | the one kind tried on the boards |
| WPA2 and WPA3 together | joined, as WPA2 | NOT SEEN |
| WPA and WPA2 together | joined, as WPA2, if it takes AES | NOT SEEN |
| Open, no password | joined | CODE; NOT SEEN on a board |
| WPA3 only | NO | asked as WPA2 only; the radio's driver has WPA3: to be added, with such a network to try it on |
| WPA (the first, TKIP) only | NO | the driver has it; old and weak: not planned |
| WEP | NO | not in the driver; not planned |
| Enterprise: a user name too (work, university) | NO | not in the driver |
| With a sign-in page of its own (hotels, cafes) | joined, but shut in | the panel has no browser to sign in with |
| 5 GHz or 6 GHz only | NEVER | the radio is 2.4 GHz alone |

- THE PANEL CANNOT TELL WPA3-ONLY FROM WPA2 in its list (CODE: the driver says
  open, WEP, WPA, WPA2): such a network is shown, and joining it fails. What it
  then says is not known.
- The radio's country is set to the UK (CODE). Elsewhere the channels and the
  power allowed may be others: to be made a setting before a panel goes abroad.
- The panel's own hotspot keeps to channels 1 - 11.
- One router name with both bands is fine: the panel sees its 2.4 GHz half.

## 2. The password

| | Today, on the phone's page | On the panel, to come |
|---|---|---|
| 8 - 63 plain characters | yes | yes |
| A blank in it, at its ends too | yes, kept as typed | yes: the cursor shows where it ends |
| 64 hex digits (the key itself) | NO: 63 at most | NO: the place it is kept in has room for 63 |
| Anything else - a pound sign, e-acute, Russian, Chinese | NO, refused | NO |

- PLAIN CHARACTERS are those of codes 32 - 126: A - Z, a - z, 0 - 9, the blank
  and the 32 signs of a US keyboard. WPA2 allows no others (STD: IEEE 802.11i,
  Annex H.4.1). The pound sign, the euro sign and the section sign are NOT among them,
  though they are on European keyboards.
- A router that takes others all the same breaks the standard, and each device
  may turn them into other bytes: not supported.
- WPA3 ALONE allows any characters. When WPA3 is added, such a password goes in
  through the phone's page (the phone writes the letters), never on the panel's
  own keyboard.

## 3. The network's name

Any 32 BYTES (STD): Chinese, Russian, emoji are all allowed. Counted in bytes, so
some 10 Chinese characters, 16 Russian, 32 English.

| | The phone's page | On the panel, to come |
|---|---|---|
| A name picked from the list | any | any: touched, not typed |
| ... as it is SHOWN | any | English, "?" for other letters ("Caf?"); "Name not shown here" when little is left. Accented Latin, Greek and Russian with a larger font, later |
| A hidden network, its name typed | any | plain characters only |

- A HIDDEN NETWORK WITH ANOTHER NAME cannot be set on the panel: the phone's
  page only.
- Two networks shown as "Name not shown" can be told apart by their signal alone.
- The panel's font has the plain characters and no others (font8x8.h). Chinese
  is thousands of characters: a font for the books' titles, if ever made, would
  serve here too.
- A name with a zero byte in it is cut there (CODE): not joined.
- Networks whose name begins "PicoPanel-setup-" are left out of the list: other
  panels' hotspots.
- Two networks of ONE NAME are one to the panel: one line, one password kept.

## 4. What is kept

- Eight networks; a ninth takes the place of the one added longest ago.
- The list has the 16 strongest; a weaker one is typed by name.
- In the board's flash, not on the card; the passwords are NOT SEALED there (to
  be, with the chip's own key: spike.md 11). Never printed, never logged, never
  sent back by the page.
- wifi.cmake's network is built into the firmware and tried last: not to be
  forgotten by the page, nor by /factory-reset (spike.md 40).

## 5. Once it is joined

- An address by DHCP only, IPv4 only: no fixed address can be typed. A router
  can keep one for the panel.
- THE READERS MUST BE ON THE SAME NETWORK: they find the panel by its
  announcements, which a router does not pass on to another. A guest network, or
  one that keeps its devices apart ("client isolation"), joins the panel and
  hides it from them. NOT SEEN.
- The clock's time zone comes from the PHONE, by the page. A network set on the
  panel itself brings none: the one kept before, else the UK's. To be asked for,
  or shown to be changed, when the keyboard is made.

## 6. The ways to set it

| Way | Needs | State |
|---|---|---|
| The phone's page (hotspot, QR code) | a phone, tablet or computer with WiFi | made (68); Android's step mended in 78, not seen yet |
| On the panel: touch the network, type the password | nothing else | made in 82 (spike.md 44), not seen on a board |
| `wifi.txt` on the card | a computer with a card reader | offered, not decided |
| `wifi.cmake` | a build | made; for development |

THE PHONE'S PAGE IS THE WAY; the panel's keyboard is the FALLBACK, and need not do
all that the page does. What it will not do: section 2's last line, section 3's
hidden names, section 5's time zone unless made.

## 7. The keyboard: what is known before it is made

- SIZE: ten keys across are some 7 mm each on both (the ResTouch's picture is
  73.4 mm wide; the Presto's 4 inches, taken corner to corner, some 72).
- MADE IN 81 (spike.md 43), as a phone's: the digits always there, letters and
  capitals, one layer of signs. It has all 95 plain characters.
- THE PASSWORD IS SHOWN as it is typed: whoever types it stands before the panel,
  and a hidden one on small keys is not to be got right. So it is a code on the
  screen: no /grab meanwhile.
- TOUCH IS READ SINCE 80 (spike.md 42), by its test alone: /touch has keys of
  this size to be tried. NOT SEEN on a board yet: what it finds decides.
- THE SAME JOINING as the page's (setup.c, join_chosen): the limits of section 1
  are the same for both.
