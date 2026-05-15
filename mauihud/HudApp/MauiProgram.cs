using CommunityToolkit.Maui;
using HudApp.Services;
using Microsoft.Extensions.Logging;

namespace HudApp;

public static class MauiProgram
{
	public static MauiApp CreateMauiApp()
	{
		var builder = MauiApp.CreateBuilder();
		builder
			.UseMauiApp<App>()
			.UseMauiCommunityToolkit()
			.ConfigureFonts(fonts =>
			{
				fonts.AddFont("OpenSans-Regular.ttf", "OpenSansRegular");
				fonts.AddFont("OpenSans-Semibold.ttf", "OpenSansSemibold");
			});

		// Services: swap to SimulatedDrivingService for desk demos (no GPS / sensors required)
		builder.Services.AddSingleton<SimulatedDrivingService>();
		builder.Services.AddSingleton<ISpeedService>(sp => sp.GetRequiredService<SimulatedDrivingService>());
		builder.Services.AddSingleton<IMotionService>(sp => sp.GetRequiredService<SimulatedDrivingService>());
		builder.Services.AddSingleton<INavigationService>(sp => sp.GetRequiredService<SimulatedDrivingService>());

		// View / ViewModel
		builder.Services.AddSingleton<HudViewModel>();
		builder.Services.AddSingleton<MainPage>();

#if DEBUG
		builder.Logging.AddDebug();
#endif

		return builder.Build();
	}
}
