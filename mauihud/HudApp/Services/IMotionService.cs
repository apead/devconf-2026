namespace HudApp.Services;

/// <summary>Provides motion sensor data (accelerometer, gyroscope, compass, orientation, barometer).</summary>
public interface IMotionService
{
	event EventHandler<MotionReading>? MotionChanged;
	void Start();
	void Stop();
	bool IsRunning { get; }
}

public readonly record struct MotionReading(
	double LateralG,
	double LongitudinalG,
	double YawRateDps,
	double CompassHeading,
	double PitchDegrees,
	double RollDegrees,
	double PressureHpa,
	double AltitudeBaroMetres,
	double GradientPercent,
	double RpmPercent);
