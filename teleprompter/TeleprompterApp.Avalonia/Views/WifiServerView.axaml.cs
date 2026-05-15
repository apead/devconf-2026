using Avalonia.Controls;
using TeleprompterApp.Avalonia.ViewModels;

namespace TeleprompterApp.Avalonia.Views;

public partial class WifiServerView : UserControl
{
    private WifiServerViewModel? _vm;

    public WifiServerView()
    {
        InitializeComponent();
    }

    protected override void OnDataContextChanged(EventArgs e)
    {
        base.OnDataContextChanged(e);
        _vm = DataContext as WifiServerViewModel;
        _vm?.Refresh();
    }
}
