using System.Net;
using System.Net.NetworkInformation;
using System.Net.Sockets;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using TeleprompterApp.Services;

namespace TeleprompterApp.ViewModels;

public partial class WifiServerViewModel : ObservableObject
{
    private readonly WifiServerService _server;

    [ObservableProperty] private bool   _isRunning;
    [ObservableProperty] private string _serverUrl = "Server stopped";

    public string ToggleServerText  => IsRunning ? "Stop Server" : "Start Server";
    public Color  ToggleServerColor => IsRunning
        ? Color.FromArgb("#cc3333")
        : Color.FromArgb("#1a73e8");

    public WifiServerViewModel(WifiServerService server) => _server = server;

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
            : $"http://<phone-ip>:{_server.Port}";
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
    private async Task GoBack() => await Shell.Current.GoToAsync("..");

    // ── Property side-effects ─────────────────────────────────────────────────

    partial void OnIsRunningChanged(bool value)
    {
        OnPropertyChanged(nameof(ToggleServerText));
        OnPropertyChanged(nameof(ToggleServerColor));
    }

    // ── Helpers ───────────────────────────────────────────────────────────────

    /// <summary>
    /// Enumerate active network interfaces and return the first IPv4 address on a
    /// Wi-Fi or Ethernet adapter. <c>Dns.GetHostEntry</c> is unreliable on Android
    /// (often returns only loopback), so we walk the interface list directly.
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
