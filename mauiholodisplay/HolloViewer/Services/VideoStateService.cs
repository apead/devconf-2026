namespace HolloViewer.Services;

public class VideoStateService : IVideoStateService
{
    private const string LastVideoPathKey = "last_video_path";

    public void SaveLastVideo(string path) =>
        Preferences.Default.Set(LastVideoPathKey, path);

    public string? LoadLastVideo() =>
        Preferences.Default.Get<string?>(LastVideoPathKey, null);
}
