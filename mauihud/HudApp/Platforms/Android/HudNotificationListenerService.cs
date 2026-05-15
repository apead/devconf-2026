using Android.App;
using Android.Content;
using Android.OS;
using Android.Service.Notification;
using HudApp.Services;
using Microsoft.Extensions.DependencyInjection;

namespace HudApp.Platforms.Android;

[Service(
	Permission = "android.permission.BIND_NOTIFICATION_LISTENER_SERVICE",
	Exported = true,
	Label = "HUD Navigation Listener")]
[IntentFilter(new[] { "android.service.notification.NotificationListenerService" })]
public class HudNotificationListenerService : NotificationListenerService
{
	private static readonly HashSet<string> NavPackages = new(StringComparer.OrdinalIgnoreCase)
	{
		"com.google.android.apps.maps",
		"com.waze",
	};

	private NotificationNavService? GetNavService()
	{
		var services = IPlatformApplication.Current?.Services;
		return services?.GetService<INavigationService>() as NotificationNavService;
	}

	public override void OnNotificationPosted(StatusBarNotification? sbn)
	{
		if (sbn?.PackageName is null || !NavPackages.Contains(sbn.PackageName))
			return;

		var extras = sbn.Notification?.Extras;
		if (extras is null) return;

		var title = extras.GetCharSequence(global::Android.App.Notification.ExtraTitle)?.ToString();
		var text = extras.GetCharSequence(global::Android.App.Notification.ExtraText)?.ToString();

		GetNavService()?.Update(title, text);
	}

	public override void OnNotificationRemoved(StatusBarNotification? sbn)
	{
		if (sbn?.PackageName is not null && NavPackages.Contains(sbn.PackageName))
			GetNavService()?.Clear();
	}
}
