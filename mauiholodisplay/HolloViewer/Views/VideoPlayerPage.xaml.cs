using HolloViewer.ViewModels;

namespace HolloViewer.Views;

public partial class VideoPlayerPage : ContentPage
{
    private int _tapCount;
    private DateTime _lastTapTime;
    private const int TripleTapThresholdMs = 800;

    public VideoPlayerPage(VideoPlayerViewModel viewModel)
    {
        InitializeComponent();
        BindingContext = viewModel;
    }

    private void OnGridTapped(object? sender, TappedEventArgs e)
    {
        System.Diagnostics.Debug.WriteLine($"[HolloViewer] OnGridTapped called");
        var now = DateTime.UtcNow;
        var elapsed = (now - _lastTapTime).TotalMilliseconds;
        if (elapsed > TripleTapThresholdMs)
            _tapCount = 0;

        _tapCount++;
        _lastTapTime = now;
        System.Diagnostics.Debug.WriteLine($"[HolloViewer] Tap count: {_tapCount}");

        if (_tapCount >= 3 && BindingContext is VideoPlayerViewModel vm)
        {
            _tapCount = 0;
            System.Diagnostics.Debug.WriteLine($"[HolloViewer] Triple tap detected - toggling menu");
            vm.ToggleMenuCommand.Execute(null);
        }
    }

    protected override void OnAppearing()
    {
        base.OnAppearing();
        DeviceDisplay.Current.KeepScreenOn = true;
        if (BindingContext is VideoPlayerViewModel vm)
            vm.OnAppearing();
    }

    protected override void OnDisappearing()
    {
        base.OnDisappearing();
        DeviceDisplay.Current.KeepScreenOn = false;
    }
}
