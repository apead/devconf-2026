using Microsoft.Extensions.DependencyInjection;

namespace HudApp;

public partial class App : Application
{
	public App()
	{
		InitializeComponent();
	}

	protected override Window CreateWindow(IActivationState? activationState)
	{
		var services = IPlatformApplication.Current?.Services
			?? throw new InvalidOperationException("Service provider unavailable");
		var page = services.GetRequiredService<MainPage>();
		return new Window(page);
	}
}