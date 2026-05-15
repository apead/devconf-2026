namespace HudApp.Services;

/// <summary>Provides current vehicle speed.</summary>
public interface ISpeedService
{
	event EventHandler<SpeedReading>? SpeedChanged;
	Task StartAsync();
	void Stop();
	bool IsRunning { get; }
}

public readonly record struct SpeedReading(double SpeedKph, double HeadingDegrees, double AltitudeMetres, bool HasFix);
