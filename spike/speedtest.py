# speedtest.py - a throwaway WiFi timing for the Presto and the Pico Plus 2 W
# (PicoPanel notes/spike.md; fpcBookManager notes/kickstarter.md 14.7.3, 14.8.5).
# NOT product code.
#
# Serves N MB of bytes from memory over plain HTTP, so the WiFi is timed
# and not the SD card. On Windows, in PowerShell (curl.exe, not curl):
#
#   curl.exe -o NUL -w "%{size_download} bytes  %{time_total} s  %{speed_download} B/s`n" http://IP:8000/64
#
# (/64 = 64 MB; any number 1 - 2048.) The board prints its own timing too.
#
# Run it from Thonny (Run current script), with MODE set below:
#   "off"   - no screen is started by this script (the Plus 2 W; and the
#             Presto, to see what its screen costs - see the note at MODE)
#   "still" - Presto: one frame drawn, then left (the panel is still fed
#             by DMA all the time - that is what is being timed)
#   "draw"  - Presto: the whole screen redrawn after every 64 KB sent. In
#             MicroPython the drawing also takes the sending core's time,
#             so this times the bus AND the CPU; the C spike separates them.

import network
import socket
import time
import rp2

SSID = "your-ssid"
PASSWORD = "your-password"
COUNTRY = "GB"

# "off", "still" or "draw". On the Presto, "off" after the launcher has
# run may leave its screen fed: if the picture stays up, press RESET,
# stop the launcher from Thonny at once, then run this - and write down
# whether the screen went dark.
MODE = "off"
FULL_RES = True          # Presto: 480 x 480 (True) or 240 x 240 doubled (False)
PORT = 8000
CHUNK = 64 * 1024        # bytes per write

if SSID == "your-ssid":
    try:
        from secrets import WIFI_SSID as SSID, WIFI_PASSWORD as PASSWORD  # the Presto's own secrets.py
    except ImportError:
        raise SystemExit("Set SSID and PASSWORD at the top of speedtest.py")

# --- the screen (Presto only) ---------------------------------------------

presto = None
display = None
if MODE in ("still", "draw"):
    from presto import Presto
    presto = Presto(full_res=FULL_RES, ambient_light=False)
    display = presto.display
    W, H = display.get_bounds()
    BLACK = display.create_pen(0, 0, 0)
    WHITE = display.create_pen(255, 255, 255)
    COLOURS = [display.create_pen(200, 40, 40), display.create_pen(40, 200, 40),
               display.create_pen(40, 80, 220), display.create_pen(220, 180, 30)]
    SCALE = 3 if FULL_RES else 2


def show(lines, n=0):
    # One whole frame: a colour band that moves (so every frame differs), then text.
    if presto is None:
        return
    display.set_pen(BLACK)
    display.clear()
    if MODE == "draw":
        band = H // 8
        y = (n * 7) % (H - band)
        display.set_pen(COLOURS[n % len(COLOURS)])
        display.rectangle(0, y, W, band)
    display.set_pen(WHITE)
    y = 10
    for t in lines:
        display.text(t, 10, y, W - 20, SCALE)
        y += 12 * SCALE
    presto.update()


# --- WiFi ---------------------------------------------------------------------

rp2.country(COUNTRY)
wlan = network.WLAN(network.STA_IF)
wlan.active(True)
try:
    wlan.config(pm=network.WLAN.PM_NONE)       # power saving off: it halves the speed
except Exception:
    try:
        wlan.config(pm=0xa11140)
    except Exception as e:
        print("WiFi power saving left on:", e)
wlan.connect(SSID, PASSWORD)
for _ in range(30):
    if wlan.isconnected():
        break
    time.sleep(1)
if not wlan.isconnected():
    raise SystemExit("WiFi not joined, status %d" % wlan.status())

ip = wlan.ifconfig()[0]
try:
    rssi = wlan.status("rssi")
except Exception:
    rssi = 0
try:
    channel = wlan.config("channel")
except Exception:
    channel = 0
print("joined: %s  rssi %d dBm  channel %d  mode %s" % (ip, rssi, channel, MODE))
print('in PowerShell:  curl.exe -o NUL -w "%%{speed_download} B/s`n" http://%s:%d/64' % (ip, PORT))
show(["speedtest - mode " + MODE, ip + ":" + str(PORT), "rssi %d dBm" % rssi])

# --- the server ---------------------------------------------------------------

buf = bytearray(CHUNK)
for i in range(CHUNK):
    buf[i] = i & 0xFF
mv = memoryview(buf)

addr = socket.getaddrinfo("0.0.0.0", PORT)[0][-1]
srv = socket.socket()
srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
srv.bind(addr)
srv.listen(1)

while True:
    cl, remote = srv.accept()
    try:
        req = cl.recv(512)
        mb = 64
        try:
            path = req.split(b" ")[1]
            if len(path) > 1:
                mb = int(path[1:])
        except (IndexError, ValueError):
            pass
        mb = max(1, min(mb, 2048))
        total = mb * 1024 * 1024
        cl.write(("HTTP/1.0 200 OK\r\nContent-Type: application/octet-stream\r\n"
                  "Content-Length: %d\r\n\r\n" % total).encode())
        sent = 0
        n = 0
        t0 = time.ticks_ms()
        while sent < total:
            k = min(CHUNK, total - sent)
            cl.write(mv[:k])
            sent += k
            n += 1
            if MODE == "draw":
                show(["sending %d MB" % mb, "%d MB sent" % (sent >> 20)], n)
        secs = time.ticks_diff(time.ticks_ms(), t0) / 1000
        rate = sent / secs / 1e6 if secs > 0 else 0
        line = "%d MB in %.1f s = %.2f MB/s (%s, rssi %d)" % (mb, secs, rate, MODE, rssi)
        print(line)
        show(["speedtest - mode " + MODE, ip + ":" + str(PORT), line])
    except OSError as e:
        print("dropped:", e)
    finally:
        cl.close()
