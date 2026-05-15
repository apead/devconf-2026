namespace HudApp.Services;

/// <summary>A single pre-computed snapshot of the synthetic drive.</summary>
public readonly record struct SimulatedFrame(
	double SpeedKph,
	double HeadingDegrees,
	double AltitudeMetres,
	double LateralG,
	double LongitudinalG,
	double YawRateDps,
	double CompassHeading,
	double PitchDegrees,
	double RollDegrees,
	double PressureHpa,
	double AltitudeBaroMetres,
	double GradientPercent,
	double RpmPercent,
	string TurnDirection,
	string DistanceToTurn,
	string StreetName);

/// <summary>Sampled synthetic drive: all data points are pre-generated at construction so the loop is a simple frame walk.</summary>
public sealed class SimulatedDrivingService : ISpeedService, IMotionService, INavigationService
{
	private const double LoopMinutes = 20.0;
	private static readonly TimeSpan TotalLoop = TimeSpan.FromMinutes(LoopMinutes);
	private readonly List<SimulatedFrame> _frames;

	private CancellationTokenSource? _cts;
	private Task? _loop;
	private int _frameIndex;

	event EventHandler<SpeedReading>? ISpeedService.SpeedChanged
	{
		add => _speedChanged += value;
		remove => _speedChanged -= value;
	}
	private event EventHandler<SpeedReading>? _speedChanged;

	event EventHandler<MotionReading>? IMotionService.MotionChanged
	{
		add => _motionChanged += value;
		remove => _motionChanged -= value;
	}
	private event EventHandler<MotionReading>? _motionChanged;

	event EventHandler<NavigationReading>? INavigationService.NavigationChanged
	{
		add => _navChanged += value;
		remove => _navChanged -= value;
	}
	private event EventHandler<NavigationReading>? _navChanged;

	bool ISpeedService.IsRunning => _loop is { IsCompleted: false };
	bool IMotionService.IsRunning => _loop is { IsCompleted: false };
	bool INavigationService.IsRunning => _loop is { IsCompleted: false };

	public SimulatedDrivingService()
	{
		_frames = GenerateFrames(sampleIntervalMs: 33);
	}

	Task ISpeedService.StartAsync() { StartCore(); return Task.CompletedTask; }
	void IMotionService.Start() => StartCore();
	void INavigationService.Start() => StartCore();

	public void Stop()
	{
		_cts?.Cancel();
		_cts = null;
		_loop = null;
	}

	/// <summary>Replace the current frame collection with a user-supplied trace (e.g. from JSON or a recorded GPS log).</summary>
	public void LoadFrames(IEnumerable<SimulatedFrame> frames)
	{
		Stop();
		_frames.Clear();
		_frames.AddRange(frames);
	}

	private void StartCore()
	{
		if (_loop is { IsCompleted: false }) return;
		_cts = new CancellationTokenSource();
		_loop = Task.Run(() => TickLoopAsync(_cts.Token));
	}

	private async Task TickLoopAsync(CancellationToken ct)
	{
		if (_frames.Count == 0) return;

		while (!ct.IsCancellationRequested)
		{
			var frame = _frames[_frameIndex];
			_frameIndex = (_frameIndex + 1) % _frames.Count;

			_speedChanged?.Invoke(this, new SpeedReading(frame.SpeedKph, frame.HeadingDegrees, frame.AltitudeMetres, true));
			_motionChanged?.Invoke(this, new MotionReading(
				frame.LateralG, frame.LongitudinalG, frame.YawRateDps,
				frame.CompassHeading, frame.PitchDegrees, frame.RollDegrees,
				frame.PressureHpa, frame.AltitudeBaroMetres, frame.GradientPercent, frame.RpmPercent));
			_navChanged?.Invoke(this, new NavigationReading(true, frame.TurnDirection, frame.DistanceToTurn, frame.StreetName));

			try { await Task.Delay(33, ct); } catch { return; }
		}
	}

	private List<SimulatedFrame> GenerateFrames(int sampleIntervalMs)
	{
		var frames = new List<SimulatedFrame>();
		var totalMs = TotalLoop.TotalMilliseconds;

		for (double ms = 0; ms < totalMs; ms += sampleIntervalMs)
		{
			var ratio = ms / totalMs;
			frames.Add(EvaluateFrame(ratio));
		}

		return frames;
	}

	private static readonly (double km, double maxKph, string road, string desc)[] Segments =
	{
		(0.8, 50, "Main St",       "Start on Main St"),
		(1.2, 50, "Market Ave",    "Continue on Market Ave"),
		(0.5, 30, "Market Ave",    "Sharp left onto Oak Blvd"),
		(1.5, 60, "Oak Blvd",      "Merge onto Oak Blvd"),
		(2.0, 80, "Highway 101 N", "Enter Highway 101 N"),
		(3.5,120, "Highway 101 N", "Highway 101 N"),
		(2.0, 90, "Highway 101 N", "Take exit 42"),
		(1.0, 50, "Pine Rd",       "Slight right onto Pine Rd"),
		(1.5, 70, "Pine Rd",       "Continue on Pine Rd"),
		(0.8, 40, "Elm St",        "Left onto Elm St"),
		(1.2, 50, "Elm St",        "Continue on Elm St"),
		(0.6, 30, "Center Blvd",   "Right onto Center Blvd"),
		(1.0, 50, "Center Blvd",   "Continue on Center Blvd → Main St"),
	};

	private static SimulatedFrame EvaluateFrame(double ratio)
	{
		var totalKm = Segments.Sum(s => s.km);
		var distAtRatio = totalKm * ratio;

		var cumKm = 0.0;
		(int index, double startKm, double endKm, double maxKph, string road, string desc) seg = (0, 0, Segments[0].km, Segments[0].maxKph, Segments[0].road, Segments[0].desc);
		for (int i = 0; i < Segments.Length; i++)
		{
			var s = Segments[i];
			var start = cumKm;
			var end = cumKm + s.km;
			if (distAtRatio >= start && distAtRatio < end)
			{
				seg = (i, start, end, s.maxKph, s.road, s.desc);
				break;
			}
			cumKm += s.km;
			if (i == Segments.Length - 1)
				seg = (i, start, end, s.maxKph, s.road, s.desc);
		}

		var segRatio = (distAtRatio - seg.startKm) / Math.Max(0.001, seg.endKm - seg.startKm);

		var trafficLight = ((int)(distAtRatio / 1.5) % 2 == 0) && segRatio > 0.65 && segRatio < 0.85 && seg.maxKph > 40;
		var kph = trafficLight
			? seg.maxKph * Math.Max(0.05, 1 - Math.Abs((segRatio - 0.75) * 10))
			: seg.maxKph * (0.75 + 0.25 * Math.Sin(ratio * 2 * Math.PI * 3 + seg.index));

		var heading = (ratio * 720 + Math.Sin(ratio * 4 * Math.PI) * 20) % 360;
		if (heading < 0) heading += 360;

		var alt = 120 + 30 * Math.Sin(ratio * 2 * Math.PI * 2);
		var gradient = 4 * Math.Cos(ratio * 2 * Math.PI * 2.5 + seg.index);

		var yaw = (Math.Cos(ratio * 2 * Math.PI * 4 + seg.index * 1.3) * 2 +
				   Math.Sin(ratio * 2 * Math.PI * 7) * 1.5) *
				   (kph / Math.Max(1, seg.maxKph));
		var lateralG = Math.Sin(ratio * 2 * Math.PI * 6 + seg.index) * 0.15 * (kph / 80);
		var longG = trafficLight
			? -0.3 * Math.Cos((segRatio - 0.75) * 10)
			: 0.08 * Math.Sin(ratio * 2 * Math.PI * 5 + seg.index * 2.1);

		var pitch = gradient * 0.3;
		var roll = lateralG * 3;
		var rpm = 0.25 + (kph / 200.0) * 0.6 + 0.05 * Math.Sin(ratio * 2 * Math.PI * 8);

		var direction = "straight";
		if (seg.desc.Contains("left")) direction = "left";
		else if (seg.desc.Contains("right")) direction = "right";
		else if (seg.desc.Contains("merge")) direction = "straight";
		else if (seg.desc.Contains("exit")) direction = "right";

		var distRemaining = (seg.endKm - distAtRatio) * 1000;

		return new SimulatedFrame(
			kph, heading, alt,
			lateralG, longG, yaw, heading, pitch, roll,
			1013 + gradient * 0.5, alt, gradient, rpm,
			direction, $"{distRemaining:0} m", seg.road);
	}
}
