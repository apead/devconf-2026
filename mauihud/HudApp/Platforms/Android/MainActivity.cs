using Android.App;
using Android.Content.PM;
using Android.OS;
using Android.Views;
using AndroidX.Core.View;

namespace HudApp;

[Activity(
	Theme = "@style/Maui.SplashTheme",
	MainLauncher = true,
	LaunchMode = LaunchMode.SingleTop,
	ScreenOrientation = ScreenOrientation.SensorLandscape,
	ConfigurationChanges = ConfigChanges.ScreenSize | ConfigChanges.Orientation | ConfigChanges.UiMode | ConfigChanges.ScreenLayout | ConfigChanges.SmallestScreenSize | ConfigChanges.Density)]
public class MainActivity : MauiAppCompatActivity
{
	protected override void OnResume()
	{
		base.OnResume();
		if (Window?.Attributes is { } lp)
		{
			lp.ScreenBrightness = 1.0f;
			Window.Attributes = lp;
		}
	}

	public override void OnWindowFocusChanged(bool hasFocus)
	{
		base.OnWindowFocusChanged(hasFocus);
		if (hasFocus)
			EnableImmersiveMode();
	}

	private void EnableImmersiveMode()
	{
		if (Window?.DecorView is null) return;
		WindowCompat.SetDecorFitsSystemWindows(Window, false);
		var controller = WindowCompat.GetInsetsController(Window, Window.DecorView);
		if (controller is null) return;
		controller.Hide(WindowInsetsCompat.Type.SystemBars());
		controller.SystemBarsBehavior = WindowInsetsControllerCompat.BehaviorShowTransientBarsBySwipe;
	}
}
