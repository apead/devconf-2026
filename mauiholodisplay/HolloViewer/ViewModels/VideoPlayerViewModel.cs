using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using HolloViewer.Services;

namespace HolloViewer.ViewModels;

public partial class VideoPlayerViewModel : BaseViewModel
{
    private readonly IVideoStateService _videoStateService;

    [ObservableProperty]
    [NotifyPropertyChangedFor(nameof(ShowPlaceholder))]
    private string? _videoSource;

    [ObservableProperty]
    private bool _isMenuVisible;

    public bool ShowPlaceholder => string.IsNullOrEmpty(VideoSource);

    public VideoPlayerViewModel(IVideoStateService videoStateService)
    {
        _videoStateService = videoStateService;
    }

    public void OnAppearing()
    {
        var lastPath = _videoStateService.LoadLastVideo();
        if (!string.IsNullOrEmpty(lastPath) && File.Exists(lastPath))
            VideoSource = lastPath;
    }

    [RelayCommand]
    private void ToggleMenu() => IsMenuVisible = !IsMenuVisible;

    [RelayCommand]
    private async Task PickVideoAsync()
    {
        try
        {
            var options = new PickOptions
            {
                PickerTitle = "Select MP4 Video",
                FileTypes = new FilePickerFileType(new Dictionary<DevicePlatform, IEnumerable<string>>
                {
                    { DevicePlatform.Android, new[] { "video/mp4" } },
                    { DevicePlatform.iOS, new[] { "public.mpeg-4" } },
                    { DevicePlatform.WinUI, new[] { ".mp4" } },
                })
            };

            var result = await FilePicker.Default.PickAsync(options);
            if (result is null)
                return;

            _videoStateService.SaveLastVideo(result.FullPath);

            VideoSource = null;
            VideoSource = result.FullPath;
            IsMenuVisible = false;
        }
        catch (Exception ex)
        {
            System.Diagnostics.Debug.WriteLine($"[HolloViewer] File pick error: {ex.Message}");
        }
    }
}
