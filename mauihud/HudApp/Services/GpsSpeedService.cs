using Microsoft.Maui.Devices.Sensors;

namespace HudApp.Services;

/// <summary>GPS-based speed/heading/altitude via MAUI Essentials Geolocation.</summary>
public sealed class GpsSpeedService : ISpeedService
{
	private CancellationTokenSource? _cts;
	private Task? _loop;

	public event EventHandler<SpeedReading>? SpeedChanged;
	public bool IsRunning => _loop is { IsCompleted: false };

	public async Task StartAsync()
	{
		if (IsRunning) return;

		var status = await Permissions.RequestAsync<Permissions.LocationWhenInUse>();
		if (status != PermissionStatus.Granted) return;

		_cts = new CancellationTokenSource();
		_loop = Task.Run(() => PollLoopAsync(_cts.Token));
	}

	public void Stop()
	{
		_cts?.Cancel();
		_cts = null;
		_loop = null;
	}

	private async Task PollLoopAsync(CancellationToken ct)
	{
		var request = new GeolocationRequest(GeolocationAccuracy.Best, TimeSpan.FromSeconds(1));
		while (!ct.IsCancellationRequested)
		{
			try
			{
				var loc = await Geolocation.Default.GetLocationAsync(request, ct);
				if (loc is not null)
				{
					var kph = (loc.Speed ?? 0.0) * 3.6;
					var heading = loc.Course ?? double.NaN;
					var alt = loc.Altitude ?? 0.0;
					SpeedChanged?.Invoke(this, new SpeedReading(kph, heading, alt, true));
				}
			}
			catch (Exception)
			{
				// swallow transient GPS errors; loop continues
			}
			try { await Task.Delay(1000, ct); } catch { }
		}
	}
}
