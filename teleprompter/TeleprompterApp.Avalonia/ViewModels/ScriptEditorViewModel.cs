using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using TeleprompterApp.Avalonia.Services;

namespace TeleprompterApp.Avalonia.ViewModels;

public partial class ScriptEditorViewModel : ViewModelBase
{
    private readonly IScriptStore  _store;
    private readonly ScriptService _scriptService;
    private readonly INavigationService _navigation;
    private readonly IDialogService _dialog;

    [ObservableProperty] private string _scriptText  = string.Empty;
    [ObservableProperty] private bool   _isImporting;

    public bool IsNotImporting => !IsImporting;

    public ScriptEditorViewModel(IScriptStore store, ScriptService scriptService,
        INavigationService navigation, IDialogService dialog)
    {
        _store         = store;
        _scriptService = scriptService;
        _navigation    = navigation;
        _dialog        = dialog;

        // Initialise from store (may already contain text from a previous session)
        _scriptText = store.ScriptText;

        // Keep editor in sync when WiFi server updates the script on a background thread
        store.ScriptTextChanged += () =>
            global::Avalonia.Threading.Dispatcher.UIThread.Post(() => ScriptText = store.ScriptText);
    }

    // Push editor changes back to the shared store
    partial void OnScriptTextChanged(string value) => _store.ScriptText = value;

    partial void OnIsImportingChanged(bool value) => OnPropertyChanged(nameof(IsNotImporting));

    // ── Commands ─────────────────────────────────────────────────────────────

    [RelayCommand]
    private async Task ImportFile()
    {
        try
        {
            IsImporting = true;
            var lifetime = global::Avalonia.Application.Current?.ApplicationLifetime as global::Avalonia.Controls.ApplicationLifetimes.IClassicDesktopStyleApplicationLifetime;
            var window = lifetime?.MainWindow;
            if (window?.StorageProvider is not { } provider) return;

            var files = await provider.OpenFilePickerAsync(new global::Avalonia.Platform.Storage.FilePickerOpenOptions
            {
                Title = "Select script (.txt or .docx)",
                AllowMultiple = false,
                FileTypeFilter = new[]
                {
                    new global::Avalonia.Platform.Storage.FilePickerFileType("Script files")
                    {
                        Patterns = new[] { "*.txt", "*.docx" }
                    }
                }
            });

            var file = files.FirstOrDefault();
            if (file is not null)
            {
                var path = file.Path.LocalPath;
                ScriptText = await _scriptService.LoadFromFileAsync(path);
            }
        }
        catch (Exception ex)
        {
            await _dialog.ShowAlertAsync("Import Error", ex.Message, "OK");
        }
        finally
        {
            IsImporting = false;
        }
    }

    [RelayCommand]
    private async Task StartTeleprompter()
    {
        if (string.IsNullOrWhiteSpace(ScriptText))
        {
            await _dialog.ShowAlertAsync(
                "No Script", "Please enter or import a script first.", "OK");
            return;
        }
        _navigation.NavigateTo<TeleprompterViewModel>();
    }

    [RelayCommand]
    private void OpenWifi() => _navigation.NavigateTo<WifiServerViewModel>();

    [RelayCommand]
    private void OpenSettings() => _navigation.NavigateTo<SettingsViewModel>();
}
