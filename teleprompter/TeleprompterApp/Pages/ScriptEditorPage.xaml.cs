using TeleprompterApp.ViewModels;

namespace TeleprompterApp.Pages;

public partial class ScriptEditorPage : ContentPage
{
    public ScriptEditorPage(ScriptEditorViewModel vm)
    {
        InitializeComponent();
        BindingContext = vm;
    }
}
