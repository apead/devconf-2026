using Microsoft.Extensions.Logging;
using TeleprompterApp.Pages;
using TeleprompterApp.Services;
using TeleprompterApp.ViewModels;

namespace TeleprompterApp;

public static class MauiProgram
{
	public static MauiApp CreateMauiApp()
	{
		var builder = MauiApp.CreateBuilder();
		builder
			.UseMauiApp<App>()
			.ConfigureFonts(fonts =>
			{
				fonts.AddFont("OpenSans-Regular.ttf", "OpenSansRegular");
				fonts.AddFont("OpenSans-Semibold.ttf", "OpenSansSemibold");
			});

		// Services
		builder.Services.AddSingleton<ScriptStore>();
		builder.Services.AddSingleton<IScriptStore>(sp => sp.GetRequiredService<ScriptStore>());
		builder.Services.AddSingleton<WifiServerService>();
		builder.Services.AddSingleton<ScriptService>();

		// ViewModels
		builder.Services.AddSingleton<SettingsViewModel>();
		builder.Services.AddSingleton<TeleprompterViewModel>();
		builder.Services.AddSingleton<ScriptEditorViewModel>();
		builder.Services.AddSingleton<WifiServerViewModel>();

		// Pages
		builder.Services.AddTransient<ScriptEditorPage>();
		builder.Services.AddTransient<TeleprompterPage>();
		builder.Services.AddTransient<WifiServerPage>();
		builder.Services.AddTransient<SettingsPage>();

#if DEBUG
		builder.Logging.AddDebug();
#endif

		return builder.Build();
	}
}
