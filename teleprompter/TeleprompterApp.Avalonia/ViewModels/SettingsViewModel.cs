using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using Avalonia.Media;
using TeleprompterApp.Avalonia.Models;
using TeleprompterApp.Avalonia.Services;

namespace TeleprompterApp.Avalonia.ViewModels;

/// <summary>
/// Persists scroll speed, font size, and text colour via JSON file.
/// Shared singleton — TeleprompterViewModel reads it on page entry.
/// </summary>
public partial class SettingsViewModel : ViewModelBase
{
    private readonly SettingsStore _settingsStore;
    private readonly INavigationService _navigation;

    [ObservableProperty] private double _scrollSpeed   = 60.0;
    [ObservableProperty] private double _fontSize      = 48.0;
    [ObservableProperty] private string _textColorName = "White";

    public SettingsViewModel(SettingsStore settingsStore, INavigationService navigation)
    {
        _settingsStore = settingsStore;
        _navigation = navigation;
        Load();
    }

    // ── Persistence ──────────────────────────────────────────────────────────

    public void Load()
    {
        var s = _settingsStore.Load();
        ScrollSpeed   = s.ScrollSpeed;
        FontSize      = s.FontSize;
        TextColorName = s.TextColorName;
    }

    private void Save()
    {
        _settingsStore.Save(new TeleprompterSettings
        {
            ScrollSpeed = ScrollSpeed,
            FontSize = FontSize,
            TextColorName = TextColorName
        });
    }

    // Notify dependents when values change
    partial void OnScrollSpeedChanged(double value)   => Save();
    partial void OnFontSizeChanged(double value)      => Save();
    partial void OnTextColorNameChanged(string value)
    {
        Save();
        OnPropertyChanged(nameof(TextBrush));
        OnPropertyChanged(nameof(WhiteButtonBrush));
        OnPropertyChanged(nameof(YellowButtonBrush));
        OnPropertyChanged(nameof(LimeButtonBrush));
    }

    // ── Computed brushes (Avalonia Foreground/Background need IBrush, not Color) ─

    public SolidColorBrush TextBrush => TextColorName switch
    {
        "Yellow" => new SolidColorBrush(Colors.Yellow),
        "Lime"   => new SolidColorBrush(Colors.Lime),
        _        => new SolidColorBrush(Colors.White)
    };

    // Highlight active colour button
    public SolidColorBrush WhiteButtonBrush  => TextColorName == "White"  ? new SolidColorBrush(Colors.White)  : new SolidColorBrush(Color.Parse("#333333"));
    public SolidColorBrush YellowButtonBrush => TextColorName == "Yellow" ? new SolidColorBrush(Colors.Yellow) : new SolidColorBrush(Color.Parse("#333333"));
    public SolidColorBrush LimeButtonBrush   => TextColorName == "Lime"   ? new SolidColorBrush(Colors.Lime)   : new SolidColorBrush(Color.Parse("#333333"));

    // ── Commands ─────────────────────────────────────────────────────────────

    [RelayCommand]
    private void SetColor(string colorName) => TextColorName = colorName;

    [RelayCommand]
    private void GoBack() => _navigation.GoBack();

    // ── Model accessor ───────────────────────────────────────────────────────

    public TeleprompterSettings GetSettings() => new()
    {
        ScrollSpeed   = ScrollSpeed,
        FontSize      = FontSize,
        TextColorName = TextColorName
    };
}
