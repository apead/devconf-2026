using Avalonia;
using Avalonia.Controls.ApplicationLifetimes;
using Avalonia.Data.Core;
using Avalonia.Data.Core.Plugins;
using System.Linq;
using Avalonia.Markup.Xaml;
using Microsoft.Extensions.DependencyInjection;
using TeleprompterApp.Avalonia.Services;
using TeleprompterApp.Avalonia.ViewModels;
using TeleprompterApp.Avalonia.Views;

namespace TeleprompterApp.Avalonia;

public partial class App : Application
{
    public new static App Current => (App)Application.Current!;

    public IServiceProvider Services { get; private set; } = null!;

    public override void Initialize()
    {
        AvaloniaXamlLoader.Load(this);
    }

    public override void OnFrameworkInitializationCompleted()
    {
        var services = new ServiceCollection();

        // Services
        services.AddSingleton<IScriptStore, ScriptStore>();
        services.AddSingleton<ScriptStore>(sp => (ScriptStore)sp.GetRequiredService<IScriptStore>());
        services.AddSingleton<WifiServerService>();
        services.AddSingleton<ScriptService>();
        services.AddSingleton<SettingsStore>();
        services.AddSingleton<IDialogService, DialogService>();
        services.AddSingleton<INavigationService, NavigationService>();

        // ViewModels
        services.AddSingleton<SettingsViewModel>();
        services.AddSingleton<TeleprompterViewModel>();
        services.AddSingleton<ScriptEditorViewModel>();
        services.AddSingleton<WifiServerViewModel>();

        services.AddSingleton<MainWindowViewModel>();

        Services = services.BuildServiceProvider();

        // Wire NavigationService to view-model resolution
        var nav = (NavigationService)Services.GetRequiredService<INavigationService>();
        // no-op — NavigationService uses IServiceProvider directly

        if (ApplicationLifetime is IClassicDesktopStyleApplicationLifetime desktop)
        {
            var mainVm = Services.GetRequiredService<MainWindowViewModel>();
            desktop.MainWindow = new MainWindow
            {
                DataContext = mainVm,
            };
        }

        base.OnFrameworkInitializationCompleted();
    }
}