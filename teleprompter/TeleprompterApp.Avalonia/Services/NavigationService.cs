using System;
using System.Collections.Generic;
using Microsoft.Extensions.DependencyInjection;
using TeleprompterApp.Avalonia.ViewModels;

namespace TeleprompterApp.Avalonia.Services;

public class NavigationService : INavigationService
{
    private readonly IServiceProvider _services;
    private readonly Stack<ViewModelBase> _stack = new();
    private ViewModelBase? _current;

    public event Action<ViewModelBase>? CurrentChanged;

    public NavigationService(IServiceProvider services)
    {
        _services = services;
    }

    public void NavigateTo<T>() where T : ViewModelBase
    {
        if (_current is not null)
            _stack.Push(_current);

        var vm = _services.GetRequiredService<T>();
        _current = vm;
        CurrentChanged?.Invoke(vm);
    }

    public void GoBack()
    {
        if (_stack.Count > 0)
        {
            _current = _stack.Pop();
            CurrentChanged?.Invoke(_current);
        }
    }
}
