using CommunityToolkit.Mvvm.ComponentModel;
using TeleprompterApp.Models;

namespace TeleprompterApp.ViewModels;

/// <summary>
/// Persists scroll speed, font size, and text colour via Preferences.
/// Shared singleton — TeleprompterViewModel reads it on page entry.
/// </summary>
public partial class SettingsViewModel : ObservableObject
{
    [ObservableProperty] private double _scrollSpeed   = 60.0;
    [ObservableProperty] private double _fontSize      = 48.0;
    [ObservableProperty] private string _textColorName = "White";

    public SettingsViewModel() => Load();

    // ── Persistence ──────────────────────────────────────────────────────────

    public void Load()
    {
        ScrollSpeed   = Preferences.Default.Get(nameof(ScrollSpeed),   60.0);
        FontSize      = Preferences.Default.Get(nameof(FontSize),      48.0);
        TextColorName = Preferences.Default.Get(nameof(TextColorName), "White");
    }

    private void Save()
    {
        Preferences.Default.Set(nameof(ScrollSpeed),   ScrollSpeed);
        Preferences.Default.Set(nameof(FontSize),      FontSize);
        Preferences.Default.Set(nameof(TextColorName), TextColorName);
    }

    // Notify dependents when values change
    partial void OnScrollSpeedChanged(double value)   => Save();
    partial void OnFontSizeChanged(double value)      => Save();
    partial void OnTextColorNameChanged(string value)
    {
        Save();
        OnPropertyChanged(nameof(TextColor));
        OnPropertyChanged(nameof(WhiteButtonColor));
        OnPropertyChanged(nameof(YellowButtonColor));
        OnPropertyChanged(nameof(LimeButtonColor));
    }

    // ── Computed ─────────────────────────────────────────────────────────────

    public Color TextColor => TextColorName switch
    {
        "Yellow" => Colors.Yellow,
        "Lime"   => Colors.Lime,
        _        => Colors.White
    };

    // Highlight active colour button
    public Color WhiteButtonColor  => TextColorName == "White"  ? Colors.White  : Color.FromArgb("#333333");
    public Color YellowButtonColor => TextColorName == "Yellow" ? Colors.Yellow : Color.FromArgb("#333333");
    public Color LimeButtonColor   => TextColorName == "Lime"   ? Colors.Lime   : Color.FromArgb("#333333");

    // ── Commands ─────────────────────────────────────────────────────────────

    [CommunityToolkit.Mvvm.Input.RelayCommand]
    private void SetColor(string colorName) => TextColorName = colorName;

    [CommunityToolkit.Mvvm.Input.RelayCommand]
    private async Task GoBack() => await Shell.Current.GoToAsync("..");

    // ── Model accessor ───────────────────────────────────────────────────────

    public TeleprompterSettings GetSettings() => new()
    {
        ScrollSpeed   = ScrollSpeed,
        FontSize      = FontSize,
        TextColorName = TextColorName
    };
}
