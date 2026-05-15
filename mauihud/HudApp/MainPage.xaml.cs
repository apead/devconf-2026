using HudApp.Services;

namespace HudApp;

public partial class MainPage : ContentPage
{
	private readonly HudViewModel _vm;
	private readonly HudDrawable _drawable;
	private IDispatcherTimer? _timer;

	public MainPage(HudViewModel vm)
	{
		InitializeComponent();
		_vm = vm;
		_drawable = new HudDrawable(vm);
		HudCanvas.Drawable = _drawable;
		BindingContext = vm;
		_vm.InvalidateCanvas = () =>
		{
			if (MainThread.IsMainThread)
				HudCanvas.Invalidate();
			else
				MainThread.BeginInvokeOnMainThread(() => HudCanvas.Invalidate());
		};
	}

	protected override async void OnAppearing()
	{
		base.OnAppearing();

		DeviceDisplay.Current.KeepScreenOn = true;

		await _vm.StartAsync();

		_timer = Dispatcher.CreateTimer();
		_timer.Interval = TimeSpan.FromMilliseconds(33);
		_timer.Tick += (_, _) => _vm.Tick();
		_timer.Start();
		StartWarningPulse();

		// Ensure at least one paint fires so the HUD shows immediately
		HudCanvas.Invalidate();

#if ANDROID
		// In demo mode we don't need notification access; hide the overlay straight away
		if (DemoDataService.Enabled)
		{
			PermissionOverlay.IsVisible = false;
		}
		else if (!IsNotificationAccessGranted())
		{
			PermissionOverlay.IsVisible = true;
		}
#endif
	}

	protected override void OnDisappearing()
	{
		base.OnDisappearing();
		_timer?.Stop();
		this.AbortAnimation("WarnPulse");
		_vm.Stop();
		DeviceDisplay.Current.KeepScreenOn = false;
	}

	private void StartWarningPulse()
	{
		var pulse = new Animation(v => _vm.WarningOpacity = v, 0.2, 1.0, Easing.SinInOut);
		pulse.Commit(this, "WarnPulse", rate: 16, length: 800,
			easing: Easing.Linear,
			repeat: () => true);
	}

	private void OnGrantNotifClicked(object? sender, EventArgs e)
	{
#if ANDROID
		var ctx = Platform.CurrentActivity ?? global::Android.App.Application.Context;
		var intent = new global::Android.Content.Intent(
			global::Android.Provider.Settings.ActionNotificationListenerSettings);
		intent.AddFlags(global::Android.Content.ActivityFlags.NewTask);
		ctx.StartActivity(intent);
#endif
		PermissionOverlay.IsVisible = false;
	}

	private void OnCloseOverlayClicked(object? sender, EventArgs e)
	{
		PermissionOverlay.IsVisible = false;
	}

#if ANDROID
	private static bool IsNotificationAccessGranted()
	{
		try
		{
			var ctx = global::Android.App.Application.Context;
			var enabled = global::Android.Provider.Settings.Secure.GetString(
				ctx.ContentResolver, "enabled_notification_listeners") ?? string.Empty;
			return enabled.Contains(ctx.PackageName ?? string.Empty, StringComparison.OrdinalIgnoreCase);
		}
		catch { return false; }
	}
#endif
}
