using Microsoft.Maui.Devices.Sensors;
using System.Numerics;

namespace HudApp.Services;

/// <summary>
/// Aggregates MAUI Essentials motion sensors into a single MotionReading stream.
/// Applies low-pass filtering and feature-detects unsupported sensors gracefully.
/// </summary>
public sealed class MauiMotionService : IMotionService
{
	private const double LowPassAlpha = 0.8;
	private const double GradientWindowSeconds = 5.0;

	private double _lateralG, _longitudinalG, _yawRateDps;
	private double _pitchDeg, _rollDeg, _compassHeading;
	private double _pressureHpa, _altBaro;
	private double _gradientPercent;

	private readonly Queue<(DateTime t, double altitude)> _gradientHistory = new();
	private readonly object _lock = new();

	public event EventHandler<MotionReading>? MotionChanged;
	public bool IsRunning { get; private set; }

	public void Start()
	{
		if (IsRunning) return;

		try
		{
			if (Accelerometer.Default.IsSupported)
			{
				Accelerometer.Default.ReadingChanged += OnAccelerometer;
				Accelerometer.Default.Start(SensorSpeed.Game);
			}
		}
		catch { }

		try
		{
			if (Gyroscope.Default.IsSupported)
			{
				Gyroscope.Default.ReadingChanged += OnGyroscope;
				Gyroscope.Default.Start(SensorSpeed.Game);
			}
		}
		catch { }

		try
		{
			if (Compass.Default.IsSupported)
			{
				Compass.Default.ReadingChanged += OnCompass;
				Compass.Default.Start(SensorSpeed.UI);
			}
		}
		catch { }

		try
		{
			if (OrientationSensor.Default.IsSupported)
			{
				OrientationSensor.Default.ReadingChanged += OnOrientation;
				OrientationSensor.Default.Start(SensorSpeed.UI);
			}
		}
		catch { }

		try
		{
			if (Barometer.Default.IsSupported)
			{
				Barometer.Default.ReadingChanged += OnBarometer;
				Barometer.Default.Start(SensorSpeed.UI);
			}
		}
		catch { }

		IsRunning = true;
	}

	public void Stop()
	{
		if (!IsRunning) return;

		try { Accelerometer.Default.Stop(); Accelerometer.Default.ReadingChanged -= OnAccelerometer; } catch { }
		try { Gyroscope.Default.Stop(); Gyroscope.Default.ReadingChanged -= OnGyroscope; } catch { }
		try { Compass.Default.Stop(); Compass.Default.ReadingChanged -= OnCompass; } catch { }
		try { OrientationSensor.Default.Stop(); OrientationSensor.Default.ReadingChanged -= OnOrientation; } catch { }
		try { Barometer.Default.Stop(); Barometer.Default.ReadingChanged -= OnBarometer; } catch { }

		IsRunning = false;
	}

	private void OnAccelerometer(object? sender, AccelerometerChangedEventArgs e)
	{
		var v = e.Reading.Acceleration;
		// Phone lying flat on dash: X = lateral, Y = longitudinal
		_lateralG = LowPass(_lateralG, v.X);
		_longitudinalG = LowPass(_longitudinalG, v.Y);
		Emit();
	}

	private void OnGyroscope(object? sender, GyroscopeChangedEventArgs e)
	{
		var w = e.Reading.AngularVelocity;
		_yawRateDps = LowPass(_yawRateDps, w.Z * 180.0 / Math.PI);
		Emit();
	}

	private void OnCompass(object? sender, CompassChangedEventArgs e)
	{
		_compassHeading = e.Reading.HeadingMagneticNorth;
		Emit();
	}

	private void OnOrientation(object? sender, OrientationSensorChangedEventArgs e)
	{
		var q = e.Reading.Orientation;
		// Convert quaternion → Euler (pitch / roll), degrees
		var sinp = 2 * (q.W * q.X - q.Y * q.Z);
		var pitch = Math.Abs(sinp) >= 1 ? Math.CopySign(Math.PI / 2, sinp) : Math.Asin(sinp);
		var roll = Math.Atan2(2 * (q.W * q.Y + q.X * q.Z), 1 - 2 * (q.X * q.X + q.Y * q.Y));
		_pitchDeg = pitch * 180.0 / Math.PI;
		_rollDeg = roll * 180.0 / Math.PI;
		Emit();
	}

	private void OnBarometer(object? sender, BarometerChangedEventArgs e)
	{
		_pressureHpa = e.Reading.PressureInHectopascals;
		// Hypsometric: h = 44330 * (1 - (P/P0)^(1/5.255))
		_altBaro = 44330.0 * (1.0 - Math.Pow(_pressureHpa / 1013.25, 1.0 / 5.255));

		lock (_lock)
		{
			var now = DateTime.UtcNow;
			_gradientHistory.Enqueue((now, _altBaro));
			while (_gradientHistory.Count > 0 && (now - _gradientHistory.Peek().t).TotalSeconds > GradientWindowSeconds)
				_gradientHistory.Dequeue();

			if (_gradientHistory.Count >= 2)
			{
				var first = _gradientHistory.Peek();
				var last = (t: now, altitude: _altBaro);
				var dAlt = last.altitude - first.altitude;
				var dt = (last.t - first.t).TotalSeconds;
				// distance approx assumes ~1 m/s minimum to avoid div-by-zero noise; gradient % vs horizontal
				// We don't know horizontal distance here without speed, so report vertical rate as proxy gradient.
				// Simple: gradientPercent = dAlt/dt scaled (m/s vertical) → caller can refine with speed.
				_gradientPercent = dt > 0.1 ? (dAlt / dt) * 100.0 / Math.Max(1.0, 5.0) : 0.0;
			}
		}
		Emit();
	}

	private static double LowPass(double previous, double sample) =>
		previous * LowPassAlpha + sample * (1.0 - LowPassAlpha);

	private void Emit()
	{
		MotionChanged?.Invoke(this, new MotionReading(
			_lateralG, _longitudinalG, _yawRateDps,
			_compassHeading, _pitchDeg, _rollDeg,
				_pressureHpa, _altBaro, _gradientPercent, 0));
	}
}
