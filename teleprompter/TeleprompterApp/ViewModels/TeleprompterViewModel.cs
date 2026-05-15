using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using TeleprompterApp.Services;

namespace TeleprompterApp.ViewModels;

/// <summary>
/// Drives the fullscreen auto-scrolling teleprompter view.
///
/// Key design notes:
///  - ScrollToAsync callback is wired by TeleprompterPage code-behind so the ViewModel
///    doesn't hold a direct reference to a View.
///  - Volume-key events come from MainActivity.SpeedDelta static event.
///  - ScaleX="-1" is applied in XAML on the scroll container — that single line is the
///    entire Pepper's Ghost horizontal-mirror fix.
/// </summary>
public partial class TeleprompterViewModel : ObservableObject
{
    private readonly IScriptStore    _store;
    private readonly SettingsViewModel _settings;

    private CancellationTokenSource? _scrollCts;
    private CancellationTokenSource? _overlayCts;
    private double _scrollY;

    // Set by TeleprompterPage.OnAppearing() — keeps View reference out of ViewModel
    public Func<double, Task>? ScrollToAsync { get; set; }

    [ObservableProperty] private string _scriptText      = string.Empty;
    [ObservableProperty] private bool   _isScrolling;
    [ObservableProperty] private bool   _isOverlayVisible = true;
    [ObservableProperty] private double _scrollSpeed     = 60;
    [ObservableProperty] private double _fontSize        = 48;
    [ObservableProperty] private Color  _textColor       = Colors.White;

    public string PlayPauseText => IsScrolling ? "⏸  Pause" : "▶  Play";

    public TeleprompterViewModel(IScriptStore store, SettingsViewModel settings)
    {
        _store    = store;
        _settings = settings;
    }

    // ── Lifecycle (called by page) ────────────────────────────────────────────

    public void Prepare()
    {
        ScriptText  = _store.ScriptText;
        ScrollSpeed = _settings.ScrollSpeed;
        FontSize    = _settings.FontSize;
        TextColor   = _settings.TextColor;
        _scrollY    = 0;
        IsScrolling = false;
        IsOverlayVisible = true;
        MainActivity.SpeedDelta += OnSpeedDelta;
    }

    public void Cleanup()
    {
        StopScrolling();
        ScrollToAsync = null;
        MainActivity.SpeedDelta -= OnSpeedDelta;
        DeviceDisplay.Current.KeepScreenOn = false;
        _store.IsScrolling = false;
    }

    // ── Commands ─────────────────────────────────────────────────────────────

    [RelayCommand]
    private async Task ToggleScrolling()
    {
        if (IsScrolling) StopScrolling();
        else             await StartScrollingAsync();
    }

    [RelayCommand]
    private async Task ShowOverlay()
    {
        IsOverlayVisible = true;
        _overlayCts?.Cancel();
        _overlayCts = new CancellationTokenSource();
        try
        {
            await Task.Delay(3000, _overlayCts.Token);
            IsOverlayVisible = false;
        }
        catch (OperationCanceledException) { /* reset by next tap */ }
    }

    [RelayCommand]
    private async Task GoBack()
    {
        Cleanup();
        await Shell.Current.GoToAsync("..");
    }

    // ── Scroll loop ───────────────────────────────────────────────────────────

    private async Task StartScrollingAsync()
    {
        IsScrolling        = true;
        _store.IsScrolling = true;
        OnPropertyChanged(nameof(PlayPauseText));
        DeviceDisplay.Current.KeepScreenOn = true;

        _scrollCts = new CancellationTokenSource();
        var token  = _scrollCts.Token;

        try
        {
            while (!token.IsCancellationRequested)
            {
                _scrollY += ScrollSpeed / 60.0;
                if (ScrollToAsync is not null)
                    await ScrollToAsync(_scrollY);
                await Task.Delay(16, token);
            }
        }
        catch (OperationCanceledException) { }
        finally
        {
            IsScrolling        = false;
            _store.IsScrolling = false;
            OnPropertyChanged(nameof(PlayPauseText));
            DeviceDisplay.Current.KeepScreenOn = false;
        }
    }

    private void StopScrolling() => _scrollCts?.Cancel();

    // ── Volume key handler ────────────────────────────────────────────────────

    private void OnSpeedDelta(int delta) =>
        ScrollSpeed = Math.Clamp(ScrollSpeed + delta, 20, 300);

    // ── Property change side-effects ──────────────────────────────────────────

    partial void OnIsScrollingChanged(bool value) =>
        OnPropertyChanged(nameof(PlayPauseText));
}
