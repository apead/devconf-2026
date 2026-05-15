using Android.App;
using Android.Content.PM;
using Android.OS;
using Android.Views;

namespace HolloViewer;

[Activity(
    Theme = "@style/Maui.SplashTheme",
    MainLauncher = true,
    LaunchMode = LaunchMode.SingleTask,
    ResizeableActivity = true,
    ScreenOrientation = ScreenOrientation.Landscape,
    ConfigurationChanges = ConfigChanges.ScreenSize | ConfigChanges.Orientation | ConfigChanges.UiMode | ConfigChanges.ScreenLayout | ConfigChanges.SmallestScreenSize | ConfigChanges.Density)]
public class MainActivity : MauiAppCompatActivity
{
    protected override void OnCreate(Bundle? savedInstanceState)
    {
        base.OnCreate(savedInstanceState);
        SetImmersiveMode();
    }

    public override void OnWindowFocusChanged(bool hasFocus)
    {
        base.OnWindowFocusChanged(hasFocus);
        if (hasFocus)
            SetImmersiveMode();
    }

    [System.Diagnostics.CodeAnalysis.SuppressMessage("Interoperability", "CA1422")]
    private void SetImmersiveMode()
    {
        Window?.AddFlags(WindowManagerFlags.Fullscreen);
        Window?.ClearFlags(WindowManagerFlags.ForceNotFullscreen);

#pragma warning disable CS0618
        Window!.DecorView!.SystemUiVisibility = (StatusBarVisibility)(
            SystemUiFlags.ImmersiveSticky
            | SystemUiFlags.HideNavigation
            | SystemUiFlags.Fullscreen
            | SystemUiFlags.LayoutStable
            | SystemUiFlags.LayoutFullscreen
            | SystemUiFlags.LayoutHideNavigation);
#pragma warning restore CS0618
    }
}
