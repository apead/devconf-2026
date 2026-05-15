using TeleprompterApp.ViewModels;

namespace TeleprompterApp.Pages;

public partial class WifiServerPage : ContentPage
{
    private readonly WifiServerViewModel _vm;

    public WifiServerPage(WifiServerViewModel vm)
    {
        InitializeComponent();
        _vm            = vm;
        BindingContext = vm;
    }

    protected override void OnAppearing()
    {
        base.OnAppearing();
        _vm.Refresh(); // sync IsRunning + URL with actual server state
    }
}
