using Android.App;
using Android.Content.PM;
using Android.OS;
using Android.Views;
using System.Runtime.Versioning;

namespace TeleprompterApp;

[Activity(
    Theme = "@style/Maui.SplashTheme",
    MainLauncher = true,
    LaunchMode = LaunchMode.SingleTop,
    ScreenOrientation = ScreenOrientation.Portrait,
    ConfigurationChanges = ConfigChanges.ScreenSize | ConfigChanges.Orientation |
                           ConfigChanges.UiMode | ConfigChanges.ScreenLayout |
                           ConfigChanges.SmallestScreenSize | ConfigChanges.Density)]
public class MainActivity : MauiAppCompatActivity
{
    /// <summary>Fired when volume Up (+10) or Down (-10) is pressed during teleprompter.</summary>
    public static event Action<int>? SpeedDelta;

    public override bool DispatchKeyEvent(KeyEvent? e)
    {
        if (e?.Action == KeyEventActions.Down)
        {
            if (e.KeyCode == Keycode.VolumeUp)   { SpeedDelta?.Invoke(+10); return true; }
            if (e.KeyCode == Keycode.VolumeDown) { SpeedDelta?.Invoke(-10); return true; }
        }
        return base.DispatchKeyEvent(e);
    }

    public override void OnWindowFocusChanged(bool hasFocus)
    {
        base.OnWindowFocusChanged(hasFocus);
        if (hasFocus) ApplyImmersiveMode();
    }

    private void ApplyImmersiveMode()
    {
        if (Build.VERSION.SdkInt >= BuildVersionCodes.R)
        {
#pragma warning disable CA1416  // runtime-guarded by SdkInt >= R check above
            ApplyImmersiveModeApi30();
#pragma warning restore CA1416
        }
        else
        {
            ApplyImmersiveModeLegacy();
        }
    }

    [SupportedOSPlatform("android30.0")]
    private void ApplyImmersiveModeApi30()
    {
        Window?.InsetsController?.Hide(WindowInsets.Type.SystemBars());
        if (Window?.InsetsController != null)
            Window.InsetsController.SystemBarsBehavior =
                (int)WindowInsetsControllerBehavior.ShowTransientBarsBySwipe;
    }

    private void ApplyImmersiveModeLegacy()
    {
#pragma warning disable CS0618
        Window!.DecorView.SystemUiVisibility = (StatusBarVisibility)(
            SystemUiFlags.Fullscreen        |
            SystemUiFlags.HideNavigation    |
            SystemUiFlags.ImmersiveSticky   |
            SystemUiFlags.LayoutStable      |
            SystemUiFlags.LayoutHideNavigation |
            SystemUiFlags.LayoutFullscreen);
#pragma warning restore CS0618
    }
}
