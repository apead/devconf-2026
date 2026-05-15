using CommunityToolkit.Mvvm.ComponentModel;
using TeleprompterApp.Avalonia.Services;

namespace TeleprompterApp.Avalonia.ViewModels;

public partial class MainWindowViewModel : ViewModelBase
{
    private readonly INavigationService _navigation;

    [ObservableProperty] private ViewModelBase? _currentViewModel;

    public MainWindowViewModel(INavigationService navigation, ScriptEditorViewModel initial)
    {
        _navigation = navigation;
        _navigation.CurrentChanged += vm => CurrentViewModel = vm;
        _navigation.NavigateTo<ScriptEditorViewModel>();
    }
}
