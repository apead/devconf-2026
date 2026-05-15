using Avalonia.Controls;
using Avalonia.Controls.ApplicationLifetimes;
using MsBox.Avalonia;
using MsBox.Avalonia.Enums;

namespace TeleprompterApp.Avalonia.Services;

public class DialogService : IDialogService
{
    private Window? GetMainWindow()
        => (App.Current?.ApplicationLifetime as IClassicDesktopStyleApplicationLifetime)?.MainWindow;

    public async Task ShowAlertAsync(string title, string message, string cancel)
    {
        var box = MessageBoxManager.GetMessageBoxStandard(title, message, ButtonEnum.Ok);
        if (GetMainWindow() is { } w)
            await box.ShowWindowDialogAsync(w);
        else
            await box.ShowAsync();
    }

    public async Task<bool> ShowConfirmAsync(string title, string message, string accept, string cancel)
    {
        var box = MessageBoxManager.GetMessageBoxStandard(title, message, ButtonEnum.OkCancel);
        var result = ButtonResult.Cancel;
        if (GetMainWindow() is { } w)
            result = await box.ShowWindowDialogAsync(w);
        else
            result = await box.ShowAsync();
        return result == ButtonResult.Ok;
    }
}
