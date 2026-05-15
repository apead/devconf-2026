using CommunityToolkit.Maui;
using HolloViewer.Services;
using HolloViewer.ViewModels;
using HolloViewer.Views;
using Microsoft.Extensions.Logging;

namespace HolloViewer;

public static class MauiProgram
{
	public static MauiApp CreateMauiApp()
	{
		var builder = MauiApp.CreateBuilder();
		builder
			.UseMauiApp<App>()
			.UseMauiCommunityToolkitMediaElement(isAndroidForegroundServiceEnabled: false)
			.ConfigureFonts(fonts =>
			{
				fonts.AddFont("OpenSans-Regular.ttf", "OpenSansRegular");
				fonts.AddFont("OpenSans-Semibold.ttf", "OpenSansSemibold");
			});

		builder.Services.AddSingleton<IVideoStateService, VideoStateService>();
		builder.Services.AddTransient<VideoPlayerViewModel>();
		builder.Services.AddTransient<VideoPlayerPage>();
		builder.Services.AddTransient<AppShell>();

#if DEBUG
		builder.Logging.AddDebug();
#endif

		return builder.Build();
	}
}
