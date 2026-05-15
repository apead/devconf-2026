# HolloViewer

A .NET MAUI mobile app that plays an MP4 video on a continuous loop in immersive fullscreen landscape. It remembers the last video played, resumes automatically on relaunch, and hides all system chrome for a clean, kiosk-like experience. A menu button and triple-tap gesture let you select a new video at any time.

## Features

- **Looping video playback** — MP4 plays continuously with no gaps
- **Auto-resume** — the last selected video is persisted and restarted on every launch
- **Always landscape** — orientation locked to landscape on Android
- **Immersive fullscreen** — hides Android status bar and navigation bar
- **Hidden menu** — triple-tap anywhere on screen (or tap the ☰ button when no video is loaded) to reveal the file-picker overlay
- **Screen stays on** — display never sleeps while a video is playing
- **MVVM architecture** — clean separation of concerns using `CommunityToolkit.Mvvm`

## How It Works

### Video Playback

The main view (`VideoPlayerPage`) uses a full-screen [`MediaElement`](https://learn.microsoft.com/en-us/dotnet/communitytoolkit/maui/views/mediaelement) from the .NET MAUI Community Toolkit. It is configured to:

- Auto-play as soon as a source is set (`ShouldAutoPlay="True"`)
- Loop indefinitely (`ShouldLoopPlayback="True"`)
- Hide the platform transport controls (`ShouldShowPlaybackControls="False"`)

### Remembering the Last Video

When the user picks a video, its file path is saved using the MAUI [`Preferences`](https://learn.microsoft.com/en-us/dotnet/maui/platform-integration/storage/preferences) API. Each time the app starts, `VideoPlayerViewModel.OnAppearing()` reads that saved path and restores it as the video source automatically.

### Hidden Menu

A `TapGestureRecognizer` on the root `Grid` captures single taps. The code counts taps within an 800ms window and triggers the menu on the third tap (`ToggleMenuCommand`), revealing a semi-transparent bottom overlay with:

- **Browse for MP4…** — opens the system file picker filtered to `video/mp4`
- **Close** — dismisses the overlay without changing the video

### Immersive & Landscape Lock

- **Android** — `ScreenOrientation.Landscape` on `[Activity]` plus `SystemUiFlags.ImmersiveSticky | HideNavigation | Fullscreen` in `MainActivity.cs` hides the status and navigation bars

## Project Structure

```
HolloViewer/
├── .gitignore
├── README.md
├── HolloViewer.slnx
└── HolloViewer/
    ├── HolloViewer.csproj          # MAUI project, dependencies, Android SDK config
    ├── MauiProgram.cs              # App bootstrap: toolkit, DI services, fonts
    ├── App.xaml / AppShell.xaml    # Shell with single VideoPlayerPage
    ├── Services/
    │   ├── IVideoStateService.cs   # Persistence contract
    │   └── VideoStateService.cs    # Preferences-backed implementation
    ├── ViewModels/
    │   ├── BaseViewModel.cs        # ObservableObject base with IsBusy
    │   └── VideoPlayerViewModel.cs # Playback logic, file pick, menu state
    ├── Views/
    │   ├── VideoPlayerPage.xaml    # Full-screen MediaElement + gesture overlay
    │   └── VideoPlayerPage.xaml.cs # Lifecycle (KeepScreenOn), manual triple-tap
    └── Platforms/
        ├── Android/
        │   ├── MainActivity.cs     # Landscape + immersive fullscreen
        │   └── AndroidManifest.xml # Permissions (INTERNET, FOREGROUND_SERVICE)
        └── iOS/
            └── Info.plist          # Landscape orientations (not currently built)
```

## Tech Stack

| Dependency | Version | Purpose |
|---|---|---|
| .NET MAUI | 10.0 | Cross-platform mobile framework |
| CommunityToolkit.Maui.MediaElement | 9.0.0 | Video playback control |
| CommunityToolkit.Mvvm | 8.4.2 | MVVM helpers (`ObservableObject`, `RelayCommand`) |
| Microsoft.Maui.Controls | 10.0.41 | Pinned to satisfy MediaElement minimum version |

## Prerequisites

- [.NET 10 SDK](https://dotnet.microsoft.com/download/dotnet/10.0)
- Android SDK (API 26+) for Android targets
- Visual Studio 2022 (17.14+) with .NET MAUI workload, or VS Code with C# Dev Kit

## Build & Run

```bash
# Build for Android
dotnet build HolloViewer/HolloViewer.csproj -f net10.0-android

# Deploy to a connected Android device or emulator
dotnet run --project HolloViewer/HolloViewer.csproj -f net10.0-android
```

Or open `HolloViewer.slnx` in Visual Studio and press **F5**.

## Usage

1. Launch the app.
2. On first launch, a **"No video loaded"** screen appears with a ☰ menu button in the top-right.
3. Tap the menu button (or triple-tap anywhere after picking a video) to open the overlay.
4. Tap **Browse for MP4…** and select a file from your device.
5. The new video starts playing, looping forever, and is saved as the default.
6. Triple-tap again to reopen the menu and switch videos.
