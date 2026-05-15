namespace HolloViewer.Services;

public interface IVideoStateService
{
    void SaveLastVideo(string path);
    string? LoadLastVideo();
}
