# Pepper's Ghost Teleprompter

A DIY teleprompter that combines a 3D-printed hood, a beam-splitter glass, an
Android phone, and a USB webcam. The phone displays horizontally-mirrored,
auto-scrolling text that reflects off a 45° beam-splitter so the presenter
reads it while looking straight into the camera.

```
                 ┌───────────────┐
                 │  Phone screen │   ← face DOWN, text mirrored
                 └───────┬───────┘
                         │ (light path)
                ╲        ▼
                 ╲   ╱ 45° beam-splitter glass
        webcam ──▶ ╳ ──▶  speaker reads here
                 ╱   ╲
```

---

## What's in this repo

```
teleprompter/
├── TeleprompterApp/          .NET 10 MAUI Android app (the phone display)
├── cad/                      OpenSCAD files for the 3D-printed hood
├── .github/prompts/          Reusable Copilot prompt to restore project context
└── teleprompter.sln
```

### `TeleprompterApp/` — Android app

A single-target MAUI app (`net10.0-android`, portrait, immersive fullscreen)
that:

- Shows auto-scrolling script text that is **horizontally mirrored** so it reads
  correctly after reflecting off the glass. The entire optical fix is one XAML
  attribute: `ScaleX="-1"` on the inner `Grid` wrapping the `ScrollView`
  ([TeleprompterPage.xaml](TeleprompterApp/Pages/TeleprompterPage.xaml#L29)).
- Accepts script text via three paths:
  1. **Direct edit** on the phone (Editor on the home screen).
  2. **Wi-Fi companion server** — the phone runs an HTTP server on port `8765`
     and the presenter pastes text from a PC browser on the same LAN.
  3. **File import** — `.txt` or `.docx` from the Android file picker.
     `.docx` is parsed in-process via `ZipArchive` + `XDocument` (no extra
     NuGet) — see [ScriptService.cs](TeleprompterApp/Services/ScriptService.cs).
- **Volume keys** speed up / slow down the scroll (±10) — the activity
  consumes the events so the system volume HUD does not appear
  ([MainActivity.cs](TeleprompterApp/Platforms/Android/MainActivity.cs#L23-L30)).
- Settings (scroll speed, font size, text colour) persist via
  `Preferences.Default`.

#### Architecture

| Layer | Notes |
|---|---|
| `Pages/` | 4 ContentPages — Editor, Teleprompter, Wifi, Settings |
| `ViewModels/` | CommunityToolkit.Mvvm source-gen (`[ObservableProperty]`, `[RelayCommand]`) |
| `Services/` | `IScriptStore` (singleton shared state), `ScriptService` (file import), `WifiServerService` (TcpListener + hand-rolled HTTP) |
| `Models/` | `TeleprompterSettings` POCO |
| `Platforms/Android/` | `MainActivity` — portrait lock, immersive UI, volume-key event |

Navigation uses Shell with routes `editor` (default), `teleprompter`, `wifi`,
`settings` — registered in [AppShell.xaml.cs](TeleprompterApp/AppShell.xaml.cs).
The shared `IScriptStore` raises a `ScriptTextChanged` event so a script
arriving on the Wi-Fi server's background thread is marshalled to the UI
thread by `ScriptEditorViewModel`.

The Wi-Fi server is built on raw `TcpListener` (not `HttpListener`, which is
unreliable on Android) and serves an inline HTML editor page using a
double-dollar raw-string literal (`$$"""..."""`) so CSS braces survive
unescaped. POST `/script` uses the Post-Redirect-Get pattern.

---

## Build & run the app

Requires .NET 10 SDK with MAUI Android workload installed.

```powershell
cd TeleprompterApp
dotnet build -f net10.0-android
dotnet build -t:Run -f net10.0-android      # deploy to attached device
```

The app is Android-only (iOS / macOS / Windows targets are intentionally
stripped from the csproj). Permissions: `INTERNET` and
`ACCESS_NETWORK_STATE` are declared in
[AndroidManifest.xml](TeleprompterApp/Platforms/Android/AndroidManifest.xml)
for the Wi-Fi companion server.


## Use it

1. Launch the app — type, paste, or import a script.
2. (Optional) Tap the Wi-Fi icon → **Start Server** → on a PC on the same LAN,
   open the URL shown (e.g. `http://192.168.1.42:8765`), paste the script,
   submit.
3. Tap **Start** to enter the fullscreen teleprompter.
4. Tap anywhere to show the overlay (play/pause, speed slider, back).
   Volume keys nudge speed ±10.
5. Place the phone face-down in the hood. The webcam looks through the
   beam-splitter; the presenter reads the reflected (un-mirrored) text.
