namespace TeleprompterApp.Avalonia.Services;

public interface IScriptStore
{
    string ScriptText   { get; set; }
    bool   IsScrolling  { get; set; }

    /// <summary>Raised on any thread when ScriptText changes (e.g. via WiFi server).</summary>
    event Action? ScriptTextChanged;
}
