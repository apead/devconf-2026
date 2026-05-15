using TeleprompterApp.Avalonia.ViewModels;

namespace TeleprompterApp.Avalonia.Services;

public interface INavigationService
{
    event Action<ViewModelBase>? CurrentChanged;
    void NavigateTo<T>() where T : ViewModelBase;
    void GoBack();
}
