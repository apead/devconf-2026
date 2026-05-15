namespace TeleprompterApp.Avalonia.Services;

/// <summary>
/// Singleton shared state: script text + scroll status.
/// Updated by the WiFi server (background thread) or the editor (main thread).
/// </summary>
public class ScriptStore : IScriptStore
{
    private string _scriptText = string.Empty;

    public string ScriptText
    {
        get => _scriptText;
        set
        {
            if (_scriptText == value) return;
            _scriptText = value;
            ScriptTextChanged?.Invoke();
        }
    }

    public bool IsScrolling { get; set; }

    public event Action? ScriptTextChanged;
}
