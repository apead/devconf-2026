using TeleprompterApp.ViewModels;

namespace TeleprompterApp.Pages;

public partial class TeleprompterPage : ContentPage
{
    private readonly TeleprompterViewModel _vm;

    public TeleprompterPage(TeleprompterViewModel vm)
    {
        InitializeComponent();
        _vm            = vm;
        BindingContext = vm;
    }

    protected override void OnAppearing()
    {
        base.OnAppearing();
        // Wire scroll callback: keeps ScrollView reference out of the ViewModel
        _vm.ScrollToAsync = y => scrollView.ScrollToAsync(0, y, false);
        _vm.Prepare();
    }

    protected override void OnDisappearing()
    {
        base.OnDisappearing();
        _vm.Cleanup();
    }
}
