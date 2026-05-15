using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using Avalonia.Media;
using TeleprompterApp.Avalonia.Services;

namespace TeleprompterApp.Avalonia.ViewModels;

/// <summary>
/// Drives the fullscreen auto-scrolling teleprompter view.
/// </summary>
public partial class TeleprompterViewModel : ViewModelBase
{
    private readonly IScriptStore    _store;
    private readonly SettingsViewModel _settings;
    private readonly INavigationService _navigation;

    private CancellationTokenSource? _scrollCts;
    private CancellationTokenSource? _overlayCts;
    private double _scrollY;

    // Set by TeleprompterView code-behind — keeps View reference out of ViewModel
    public Func<double, Task>? ScrollToAsync { get; set; }
    public Func<bool>? IsFullscreen { get; set; }
    public Action<bool>? SetFullscreen { get; set; }

    [ObservableProperty] private string          _scriptText      = string.Empty;
    [ObservableProperty] private bool            _isScrolling;
    [ObservableProperty] private bool            _isOverlayVisible = true;
    [ObservableProperty] private double          _scrollSpeed     = 60;
    [ObservableProperty] private double          _fontSize        = 48;
    [ObservableProperty] private SolidColorBrush _textBrush       = new(Colors.White);
    [ObservableProperty] private bool            _flipHorizontal;
    [ObservableProperty] private bool            _flipVertical;

    public string PlayPauseText => IsScrolling ? "⏸  Pause" : "▶  Play";

    // ── colour cycle
    private static readonly Color[] s_cycleColors =
    {
        Colors.White, Colors.Yellow, Colors.Lime,
        Colors.Cyan, Colors.Magenta, Colors.Red, Colors.Orange
    };
    private int _colorIndex = 0;

    public TeleprompterViewModel(IScriptStore store, SettingsViewModel settings,
        INavigationService navigation)
    {
        _store    = store;
        _settings = settings;
        _navigation = navigation;
    }

    // ── Lifecycle (called by view) ───────────────────────────────────────────

    public void Prepare()
    {
        ScriptText  = _store.ScriptText;
        ScrollSpeed = _settings.ScrollSpeed;
        FontSize    = _settings.FontSize;
        TextBrush   = new SolidColorBrush(_settings.TextBrush.Color);
        _colorIndex = 0;
        _scrollY    = 0;
        IsScrolling = false;
        IsOverlayVisible = true;
    }

    public void Cleanup()
    {
        StopScrolling();
        ScrollToAsync = null;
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
    private void GoBack()
    {
        Cleanup();
        _navigation.GoBack();
    }

    [RelayCommand]
    private void IncreaseFontSize()
    {
        FontSize = Math.Min(FontSize + 4, 120);
    }

    [RelayCommand]
    private void DecreaseFontSize()
    {
        FontSize = Math.Max(FontSize - 4, 24);
    }

    [RelayCommand]
    private void CycleColor()
    {
        _colorIndex = (_colorIndex + 1) % s_cycleColors.Length;
        TextBrush = new SolidColorBrush(s_cycleColors[_colorIndex]);
    }

    [RelayCommand]
    private void ToggleFlipHorizontal() => FlipHorizontal = !FlipHorizontal;

    [RelayCommand]
    private void ToggleFlipVertical() => FlipVertical = !FlipVertical;

    [RelayCommand]
    private void ToggleFullscreen()
    {
        bool fs = IsFullscreen?.Invoke() ?? false;
        SetFullscreen?.Invoke(!fs);
    }

    // ── Scroll loop ─────────────────────────────────────────────────────────

    private async Task StartScrollingAsync()
    {
        IsScrolling        = true;
        _store.IsScrolling = true;
        OnPropertyChanged(nameof(PlayPauseText));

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
        }
    }

    private void StopScrolling() => _scrollCts?.Cancel();

    // ── Property change side-effects ─────────────────────────────────────────

    partial void OnIsScrollingChanged(bool value) =>
        OnPropertyChanged(nameof(PlayPauseText));
}
