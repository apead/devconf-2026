# Holo Display Suite

<p align="center">
  <img src="images/devconflogo.png" alt="DevConf Logo" height="120" />
  <img src="images/cptmsdug.png" alt="Cape Town MSDUG Logo" height="120" />
</p>

> Pepper's Ghost hologram and HUD display projects for **DevConf South Africa**. A family of apps, tools, and 3D-printable hardware that turn phones, tablets, and Raspberry Pis into impressive optical-illusion displays.

---

## Quick Tour

| Folder | What it is | Tech |
|---|---|---|
| [`LiveAvatar`](./LiveAvatar) | Voice-driven Azure AI Avatar inside the pyramid | HTML / JavaScript, Azure Speech, OpenAI |
| [`compositor`](./compositor) | Wayland compositor that renders 4 cloned viewports for a pyramid hologram | C, wlroots, OpenGL |
| [`holofan`](./holofan) | Spinning POV LED clock with WiFi sync and 3D-printed hub | ESP32 Arduino (C++), Python |
| [`mauiholodisplay`](./mauiholodisplay) | Android video-looper app for kiosk-style pyramid playback | .NET 10 MAUI |
| [`mauihud`](./mauihud) | Car heads-up display (HUD) using Pepper's Ghost on your windscreen | .NET 10 MAUI |
| [`prints`](./prints) | 3D-printable enclosures, lids, and mirror mounts | STL / OpenSCAD |
| [`teleprompter`](./teleprompter) | DIY teleprompter with mirrored auto-scrolling text | .NET 10 MAUI, OpenSCAD |
| [`templates`](./templates) | Screen-size reference PDFs for cutting/fitting material | PDF |

---

## `LiveAvatar/` — Interactive AI Avatar

A single-file HTML page that brings a **real-time Azure AI Avatar** to life inside the hologram pyramid.

- Uses the **Azure Speech SDK** for avatar synthesis (WebRTC video + audio).
- Listens to your voice via the browser microphone.
- Sends transcript to **Azure OpenAI** for conversational responses.
- Streams the talking-avatar video back onto the phone/tablet screen — inside the pyramid it looks like a floating head!

> **Hardware:** any Android phone or tablet with a browser + the hologram pyramid.  
> **Internet required** — it calls Azure endpoints in real time.

---

## `compositor/` — Pyramid Wayland Compositor

A lightweight, hardware-accelerated **Wayland compositor** written in C on top of [wlroots](https://gitlab.freedesktop.org/wlroots/wlroots). It is purpose-built for the Pepper's Ghost pyramid: it clones a single desktop into four quadrants so when the panel lies flat under a glass pyramid, the image appears to float in 3-D space at the centre.

Key points
- Renders a **2×2 grid** or **diamond cross** layout of four identical viewports.
- Runs on a **Raspberry Pi** (or any DRM/KMS-capable Linux board) with no window manager needed.
- Hot-reloads its INI config on `SIGHUP`.
- Ships GLSL shaders for the final blit pass.
- Auto-starts a terminal or media player on launch.

> Run on a RPi with a Waveshare or compatible DSI/HDMI panel under the pyramid.  
> Clients connect over standard Wayland sockets.

---

## `holofan/` — Spinning POV LED Clock

A spinning **persistence-of-vision (POV)** clock built around an ESP32 DevKit. Two arms of 8 WS2812 LEDs spin at ~600 RPM, and a hall-effect sensor on the arm detects a magnet on the stationary base every revolution to keep timing locked.

**Hardware**
- **ESP32 DevKit V1** (30-pin) — sits on the spinning arm, powered through a slip ring
- **N20 800 RPM gearmotor** — drives the hub, wired directly to 5 V
- **Moflon MMC118-S08 slip ring** (8-wire) — carries 5 V + GND to the spinning arm
- **2 × WS2812 8-LED sticks** — one on each arm, driven from GPIO 13 / 14
- **Hall-effect sensor (KY-003 / OH3144)** — on the arm, magnet on the base for revolution sync
- **3D-printed hub** — holds the motor, slip ring, and PCB (see `BOM.md` for print specs)

**Firmware**
- `main.cpp` — boots, shows a rainbow splash, connects via WiFiManager, syncs time with NTP, then runs the POV engine.
- `pov_engine.cpp` — ISR-driven: hall sensor resets column 0 each revolution; a hardware timer fires 144 times per rev (2.5° / column) and adaptively tracks motor speed.
- `clock_face.cpp` — renders an analog clock (hour/minute/second hands + tick marks) into a 144×8 frame buffer every second.
- `display.cpp` — FastLED output to both arms with the second arm offset by 180°.
- `wifi_time.cpp` — WiFiManager captive portal + NTP + optional DS3231 RTC fallback.
- `config.h` — all tuneable constants (pins, geometry, colours, brightness, timezone).

**Tools**
- `tools/image_to_pov.py` — converts a 144×8 PNG/BMP to a `CRGB` C header for custom animations or logos.

**BOM**
A full bill of materials with South-African supplier links, SKUs, and prices is in [`BOM.md`](holofan/BOM.md). Total parts cost ≈ **R 537**.

---

## `mauiholodisplay/` — HolloViewer (MAUI Video Looper)

A **.NET MAUI Android app** that plays any MP4 on an endless loop in immersive fullscreen landscape. Designed to sit under the pyramid and show looping holographic content.

- Remembers the last video and resumes automatically.
- Triple-tap to open a hidden menu and switch videos.
- Keeps the screen awake at max brightness.

> Drop a phone running HolloViewer under the pyramid for a plug-and-play hologram demo.

---

## `mauihud/` — MauiHUD Car Heads-Up Display

A **.NET MAUI Android app** that turns your phone into a sci-fi car HUD.

- Reads **GPS speed / heading / altitude**, **accelerometer**, **gyroscope**, **compass**, **barometer**, and **navigation notifications** (Maps / Waze).
- Renders vector gauges in pure C# (`GraphicsView` / `IDrawable`) at ~30 FPS.
- Horizontally mirrored (`ScaleX="-1"`) so a 45° piece of glass on the dash reflects readable gauges towards the driver.
- Falls back to a **20-minute synthetic drive loop** for demos if real sensors are unavailable.

> Mount the phone face-up on the dashboard, place a clear acrylic sheet at ~45°, and drive.

---

## `prints/` — 3D Printable Hardware

Ready-to-slice **STL files** for building the physical enclosures and mounts.

| File | Purpose |
|---|---|
| `hologram_box.stl` | Main pyramid base box |
| `hologram_box_10_landscape.stl` | Landscape variant for 10" panels |
| `hologram_lid_10_landscape.stl` / `hologram_lid_55.stl` | Matching lids |
| `timetraveller_arcad_box.stl` / `timetraveller_arcad_lid.stl` | Arcade-style time-traveller box |
| `mirror_angle.stl` / `mirror_angle_nogroove.stl` | Mirror mounting brackets |
| `lid with rim.3mf` | Lid with retaining rim |

All parts are designed for **FDM printing** in matte black filament for best light-blocking.

---

## `teleprompter/` — DIY Teleprompter

A full **teleprompter system**: horizontally-mirrored, auto-scrolling text on an Android phone, plus a parametric 3D-printed hood that holds a beam-splitter glass at 45°.

- Import `.txt` / `.docx` scripts, edit on-device, or paste over **Wi-Fi** via a built-in HTTP server.
- Volume keys adjust scroll speed in real time.
- All hood dimensions live in one OpenSCAD `params.scad` file — adjust for your exact glass size.

> The presenter reads reflected text while looking straight into a webcam mounted behind the glass.

---

## `templates/` — Screen-Size Reference PDFs

Printable templates for cutting foam, acrylic, or back-light diffusers to exact panel sizes.

- `cd-case-max.pdf` / `cd-case-single-face.pdf`
- `iphone-se2-4_7in.pdf`
- `ipad-mini-7_9in.pdf`
- `waveshare-5_5in-amoled.pdf`
- `waveshare-7in-ips.pdf`
- `waveshare-10_1in-ips.pdf`

Lay the PDF print-out on your material and cut along the outline for a perfect fit.

---

## Getting Started

1. **Pick your display mode**
   - *Hologram pyramid* — use `compositor` (RPi) or `mauiholodisplay` (phone).
   - *Car HUD* — build & deploy `mauihud`.
   - *Teleprompter* — print the hood from `teleprompter/cad/` and install the app.
   - *Talking avatar* — open `LiveAvatar/avatar-hologram.html` on a browser inside the pyramid.

2. **Print the hardware**  
   Grab the STLs from [`prints/`](./prints) or generate custom parts from the OpenSCAD sources in `teleprompter/cad/`.

3. **Cut the material**  
   Use the PDF templates in [`templates/`](./templates) to cut acrylic, glass, or diffusers to size.

4. **Build the apps**  
   Each MAUI solution has its own README with `dotnet build` instructions — follow the individual readmes in `mauihud/`, `mauiholodisplay/`, and `teleprompter/`.

---

## Contribution

This collection is maintained for DevConf talks and demos. Feel free to open issues or PRs with new optical-illusion ideas, extra sensor widgets, or improved CAD models.
