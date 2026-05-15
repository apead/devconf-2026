using Avalonia.Controls;
using Avalonia.Media;
using Avalonia.Threading;
using TeleprompterApp.Avalonia.ViewModels;

namespace TeleprompterApp.Avalonia.Views;

public partial class TeleprompterView : UserControl
{
    private TeleprompterViewModel? _vm;
    private Window? _hostWindow;

    public TeleprompterView()
    {
        InitializeComponent();
    }

    protected override void OnDataContextChanged(EventArgs e)
    {
        base.OnDataContextChanged(e);

        if (_vm is not null)
        {
            _vm.PropertyChanged -= OnVmPropertyChanged;
            _vm.Cleanup();
            _vm.ScrollToAsync = null;
        }

        _vm = DataContext as TeleprompterViewModel;
        if (_vm is not null)
        {
            _vm.ScrollToAsync = async y =>
            {
                await Dispatcher.UIThread.InvokeAsync(() =>
                {
                    scrollView.Offset = new global::Avalonia.Vector(0, y);
                });
            };
            _vm.PropertyChanged += OnVmPropertyChanged;
            _vm.Prepare();
            UpdateTextFromVm();
            UpdateFlipFromVm();
        }
    }

    private void OnVmPropertyChanged(object? sender, System.ComponentModel.PropertyChangedEventArgs e)
    {
        if (_vm is null) return;
        if (e.PropertyName == nameof(TeleprompterViewModel.ScriptText))
            UpdateTextFromVm();
        else if (e.PropertyName == nameof(TeleprompterViewModel.TextBrush))
            UpdateBrushFromVm();
        else if (e.PropertyName == nameof(TeleprompterViewModel.FlipHorizontal) ||
                 e.PropertyName == nameof(TeleprompterViewModel.FlipVertical))
            UpdateFlipFromVm();
    }

    private void UpdateTextFromVm()
    {
        if (_vm is null || scriptTextBlock is null) return;
        scriptTextBlock.Text = _vm.ScriptText;
        scriptTextBlock.Foreground = Brushes.White;
    }

    private void UpdateBrushFromVm()
    {
        if (_vm is null || scriptTextBlock is null) return;
        if (_vm.TextBrush is not null)
            scriptTextBlock.Foreground = _vm.TextBrush;
    }

    private void UpdateFlipFromVm()
    {
        if (_vm is null || rootGrid is null) return;
        if (rootGrid.RenderTransform is ScaleTransform st)
        {
            st.ScaleX = _vm.FlipHorizontal ? -1 : 1;
            st.ScaleY = _vm.FlipVertical   ? -1 : 1;
        }
        else
        {
            rootGrid.RenderTransform = new ScaleTransform(
                _vm.FlipHorizontal ? -1 : 1,
                _vm.FlipVertical   ? -1 : 1);
        }
    }

    protected override void OnAttachedToVisualTree(global::Avalonia.VisualTreeAttachmentEventArgs e)
    {
        base.OnAttachedToVisualTree(e);
        _hostWindow = TopLevel.GetTopLevel(this) as Window;
        if (_vm is not null && _hostWindow is not null)
        {
            _vm.IsFullscreen = () => _hostWindow.WindowState == WindowState.FullScreen;
            _vm.SetFullscreen = fs => _hostWindow.WindowState = fs ? WindowState.FullScreen : WindowState.Maximized;
        }
    }

    protected override void OnDetachedFromVisualTree(global::Avalonia.VisualTreeAttachmentEventArgs e)
    {
        base.OnDetachedFromVisualTree(e);
        _hostWindow = null;
    }

    protected override void OnLoaded(global::Avalonia.Interactivity.RoutedEventArgs e)
    {
        base.OnLoaded(e);
        Focus();
        UpdateTextFromVm();
    }

    private void OnRootPointerPressed(object? sender, global::Avalonia.Input.PointerPressedEventArgs e)
    {
        _vm?.ShowOverlayCommand.Execute(null);
    }

    private void OnRootKeyDown(object? sender, global::Avalonia.Input.KeyEventArgs e)
    {
        var modifiers = e.KeyModifiers;
        var key = e.Key;

        switch (key)
        {
            case global::Avalonia.Input.Key.Up when modifiers == global::Avalonia.Input.KeyModifiers.Control:
                _vm?.IncreaseFontSizeCommand.Execute(null);
                e.Handled = true;
                break;
            case global::Avalonia.Input.Key.Down when modifiers == global::Avalonia.Input.KeyModifiers.Control:
                _vm?.DecreaseFontSizeCommand.Execute(null);
                e.Handled = true;
                break;
            case global::Avalonia.Input.Key.C when modifiers == (global::Avalonia.Input.KeyModifiers.Control | global::Avalonia.Input.KeyModifiers.Shift):
                _vm?.CycleColorCommand.Execute(null);
                e.Handled = true;
                break;
            case global::Avalonia.Input.Key.H when modifiers == global::Avalonia.Input.KeyModifiers.Control:
                _vm?.ToggleFlipHorizontalCommand.Execute(null);
                e.Handled = true;
                break;
            case global::Avalonia.Input.Key.V when modifiers == global::Avalonia.Input.KeyModifiers.Control:
                _vm?.ToggleFlipVerticalCommand.Execute(null);
                e.Handled = true;
                break;
            case global::Avalonia.Input.Key.F11 when modifiers == global::Avalonia.Input.KeyModifiers.None:
                _vm?.ToggleFullscreenCommand.Execute(null);
                e.Handled = true;
                break;
        }
    }
}
