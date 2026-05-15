using System.Text.Json;
using TeleprompterApp.Avalonia.Models;

namespace TeleprompterApp.Avalonia.Services;

/// <summary>
/// Simple JSON-based settings persistence. Replaces MAUI Preferences.
/// </summary>
public class SettingsStore
{
    private readonly string _path;

    public SettingsStore()
    {
        var appData = Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData);
        var dir = Path.Combine(appData, "TeleprompterApp");
        Directory.CreateDirectory(dir);
        _path = Path.Combine(dir, "settings.json");
    }

    public TeleprompterSettings Load()
    {
        if (!File.Exists(_path))
            return new TeleprompterSettings();
        try
        {
            var json = File.ReadAllText(_path);
            return JsonSerializer.Deserialize<TeleprompterSettings>(json) ?? new TeleprompterSettings();
        }
        catch
        {
            return new TeleprompterSettings();
        }
    }

    public void Save(TeleprompterSettings settings)
    {
        var json = JsonSerializer.Serialize(settings);
        File.WriteAllText(_path, json);
    }
}
