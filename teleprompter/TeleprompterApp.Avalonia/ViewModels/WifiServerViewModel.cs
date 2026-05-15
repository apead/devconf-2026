using System.Net;
using System.Net.NetworkInformation;
using System.Net.Sockets;
using Avalonia.Media;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using TeleprompterApp.Avalonia.Services;

namespace TeleprompterApp.Avalonia.ViewModels;

public partial class WifiServerViewModel : ViewModelBase
{
    private readonly WifiServerService _server;
    private readonly INavigationService _navigation;

    [ObservableProperty] private bool   _isRunning;
    [ObservableProperty] private string _serverUrl = "Server stopped";

    public string ToggleServerText  => IsRunning ? "Stop Server" : "Start Server";
    public Color  ToggleServerColor => IsRunning
        ? Color.Parse("#cc3333")
        : Color.Parse("#1a73e8");

    public WifiServerViewModel(WifiServerService server, INavigationService navigation)
    {
        _server = server;
        _navigation = navigation;
    }

    // ── Lifecycle ─────────────────────────────────────────────────────────────

    public void Refresh()
    {
        IsRunning = _server.IsRunning;
        UpdateUrl();
    }

    private void UpdateUrl()
    {
        if (!IsRunning) { ServerUrl = "Server stopped"; return; }
        var ip  = GetLocalIpAddress();
        ServerUrl = ip is not null
            ? $"http://{ip}:{_server.Port}"
            : $"http://<ip>:{_server.Port}";
    }

    // ── Commands ─────────────────────────────────────────────────────────────

    [RelayCommand]
    private void ToggleServer()
    {
        if (_server.IsRunning) _server.Stop();
        else                   _server.Start();
        IsRunning = _server.IsRunning;
        UpdateUrl();
    }

    [RelayCommand]
    private void GoBack() => _navigation.GoBack();

    // ── Property side-effects ─────────────────────────────────────────────────

    partial void OnIsRunningChanged(bool value)
    {
        OnPropertyChanged(nameof(ToggleServerText));
        OnPropertyChanged(nameof(ToggleServerColor));
    }

    // ── Helpers ───────────────────────────────────────────────────────────────

    /// <summary>
    /// Enumerate active network interfaces and return the first IPv4 address on a
    /// Wi-Fi or Ethernet adapter.
    /// </summary>
    private static string? GetLocalIpAddress()
    {
        try
        {
            // Preferred order: Wi-Fi (Wireless80211), then Ethernet, then anything else up.
            var interfaces = NetworkInterface.GetAllNetworkInterfaces()
                .Where(ni => ni.OperationalStatus == OperationalStatus.Up &&
                             ni.NetworkInterfaceType != NetworkInterfaceType.Loopback)
                .OrderBy(ni => ni.NetworkInterfaceType switch
                {
                    NetworkInterfaceType.Wireless80211 => 0,
                    NetworkInterfaceType.Ethernet      => 1,
                    _                                  => 2
                });

            foreach (var ni in interfaces)
            {
                foreach (var addr in ni.GetIPProperties().UnicastAddresses)
                {
                    if (addr.Address.AddressFamily == AddressFamily.InterNetwork &&
                        !IPAddress.IsLoopback(addr.Address))
                    {
                        return addr.Address.ToString();
                    }
                }
            }
        }
        catch { /* fall through */ }
        return null;
    }
}
