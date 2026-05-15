using TeleprompterApp.Pages;

namespace TeleprompterApp;

public partial class AppShell : Shell
{
	public AppShell()
	{
		InitializeComponent();
		Routing.RegisterRoute("teleprompter", typeof(TeleprompterPage));
		Routing.RegisterRoute("wifi",         typeof(WifiServerPage));
		Routing.RegisterRoute("settings",     typeof(SettingsPage));
	}
}
