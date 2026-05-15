# MauiHUD — Pepper's Ghost Car HUD

A .NET 10 MAUI Android app that turns a phone into a **heads-up display** for your car using the [Pepper's Ghost](https://en.wikipedia.org/wiki/Pepper%27s_ghost) optical illusion.

Place your phone face-up on the dashboard. A piece of glass or clear acrylic angled at ~45° reflects the screen toward the driver, making the gauges appear to float on the windshield. Pure-black pixels produce no light, so only the bright HUD elements are visible in the reflection.

---

## Features

| Widget | Data source |
|---|---|
| Speed (large, centre) with arc gauge | GPS |
| Clock | System time |
| Compass rose + heading | Compass / OrientationSensor |
| Altitude + road gradient (▲/▼/▬) | GPS + Barometer |
| Turn-by-turn navigation arrow | Notification listener (Google Maps / Waze) |
| G-force crosshair (lateral & longitudinal) | Accelerometer |
| Yaw rate | Gyroscope |
| RPM bar (demo / extensible) | Accelerometer-derived |
| Warning pulse indicator | Auto-triggered |

All gauges are fed by a `SimulatedDrivingService` that generates a realistic 20-minute synthetic drive loop (~30 FPS), so the display always looks live for demos. Replace the DI registrations in `MauiProgram.cs` with `GpsSpeedService`, `MauiMotionService`, and `NotificationNavService` to use real sensors.

---

## How Pepper's Ghost Works

```
  Phone (face-up)
       │
       │  light rays
       ▼
 ┌─────────────┐  45° glass/acrylic sheet
 │  HUD image  │──────────────────────────► driver sees floating image
 └─────────────┘
```

1. The root XAML grid has `ScaleX="-1"` which horizontally mirrors the canvas.
2. The phone screen faces upward; the angled reflector flips the image back to readable.
3. `BackgroundColor="Black"` on every container ensures unlit pixels stay dark in the reflection.
4. The display runs at max brightness (`ScreenBrightness = 1.0f`) in landscape, fullscreen immersive mode.

---

## Architecture

```
HudApp/
├── Platforms/
│   └── Android/
│       ├── MainActivity.cs                 # Landscape lock, max brightness, immersive mode
│       ├── HudNotificationListenerService.cs  # Reads Maps/Waze notifications
│       └── AndroidManifest.xml
├── Services/
│   ├── ISpeedService / GpsSpeedService     # GPS polling via MAUI Essentials Geolocation
│   ├── IMotionService / MauiMotionService  # Accelerometer, Gyroscope, Compass,
│   │                                       #   OrientationSensor, Barometer
│   ├── INavigationService / NotificationNavService  # Parses nav notification text
│   └── DemoDataService                     # Fallback animated data
├── HudViewModel.cs                         # ObservableObject; drives all canvas state
├── HudDrawable.cs                          # IDrawable; pure-code vector rendering
├── MainPage.xaml / .xaml.cs               # Single page; 33 ms redraw timer
└── MauiProgram.cs                          # DI container setup
```

### Data flow

```
Sensors (MAUI Essentials)
        │
        ▼
   Services (interfaces)
        │
        ▼
  HudViewModel  ←──── 33 ms IDispatcherTimer ──── Tick()
        │
        ▼
  HudDrawable.Draw()   (called by GraphicsView on each invalidation)
```

### Sensor stack

| Sensor | API | Speed |
|---|---|---|
| GPS speed / heading / altitude | `Geolocation.Default.GetLocationAsync` | 1 s poll |
| Lateral / longitudinal G | `Accelerometer` | `SensorSpeed.Game` |
| Yaw rate | `Gyroscope` | `SensorSpeed.Game` |
| Compass heading | `Compass` | `SensorSpeed.UI` |
| Pitch / roll | `OrientationSensor` (quaternion → Euler) | `SensorSpeed.UI` |
| Barometric altitude / gradient | `Barometer` + rolling 5 s window | `SensorSpeed.UI` |

### Navigation

A background `NotificationListenerService` watches notifications from `com.google.android.apps.maps` and `com.waze`. It parses direction keywords (left, right, slight-left, u-turn, etc.) and street names from the notification text and feeds them into `INavigationService`, which `HudViewModel` consumes.

You must grant **Notification Access** to the app in Android Settings on first launch. A permission overlay with a direct link is shown until access is granted.

---

## Requirements

- .NET 10 SDK
- MAUI Android workload: `dotnet workload install maui-android`
- Physical Android device (API 22+) — sensors and notifications do not work reliably on emulators

## Build

```powershell
cd HudApp
dotnet build -f net10.0-android
```

Deploy to a device:

```powershell
dotnet build -f net10.0-android -t:Run
```

---

## Hardware Setup

1. Print or cut a piece of clear acrylic / glass to fit your dashboard.
2. Angle it at ~45° facing the driver, held by a phone mount or dashboard tray.
3. Place the phone face-up behind or beneath the reflector.
4. Adjust phone position until the reflected image aligns with your line of sight.
5. Tint film on the reflector improves contrast in daylight.

---

## Extending

- **OBD-II RPM**: replace `DemoDataService` with a Bluetooth OBD reader feeding real RPM into `HudViewModel.RpmPercent`.
- **Custom theme**: change `ThemeColor` in `HudDrawable.cs` (default `#00FFFF` cyan).
- **Mirror axis**: swap `ScaleX` for `ScaleY` in `MainPage.xaml` for windshield-bounce setups.
- **Additional nav apps**: add package names to the filter list in `HudNotificationListenerService.cs`.
