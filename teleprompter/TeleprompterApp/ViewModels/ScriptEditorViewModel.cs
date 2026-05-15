using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using TeleprompterApp.Services;

namespace TeleprompterApp.ViewModels;

public partial class ScriptEditorViewModel : ObservableObject
{
    private readonly IScriptStore  _store;
    private readonly ScriptService _scriptService;

    [ObservableProperty] private string _scriptText  = string.Empty;
    [ObservableProperty] private bool   _isImporting;

    public bool IsNotImporting => !IsImporting;

    public ScriptEditorViewModel(IScriptStore store, ScriptService scriptService)
    {
        _store         = store;
        _scriptService = scriptService;

        // Initialise from store (may already contain text from a previous session)
        _scriptText = store.ScriptText;

        // Keep editor in sync when WiFi server updates the script on a background thread
        store.ScriptTextChanged += () =>
            MainThread.BeginInvokeOnMainThread(() => ScriptText = store.ScriptText);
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
            var result  = await FilePicker.Default.PickAsync(new PickOptions
            {
                PickerTitle = "Select script (.txt or .docx)",
                FileTypes   = new FilePickerFileType(
                    new Dictionary<DevicePlatform, IEnumerable<string>>
                    {
                        {
                            DevicePlatform.Android,
                            ["text/plain",
                             "application/vnd.openxmlformats-officedocument.wordprocessingml.document"]
                        }
                    })
            });

            if (result is not null)
                ScriptText = await _scriptService.LoadFromFileAsync(result);
        }
        catch (Exception ex)
        {
            await Shell.Current.DisplayAlertAsync("Import Error", ex.Message, "OK");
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
            await Shell.Current.DisplayAlertAsync(
                "No Script", "Please enter or import a script first.", "OK");
            return;
        }
        await Shell.Current.GoToAsync("teleprompter");
    }

    [RelayCommand]
    private async Task OpenWifi() => await Shell.Current.GoToAsync("wifi");

    [RelayCommand]
    private async Task OpenSettings() => await Shell.Current.GoToAsync("settings");
}
