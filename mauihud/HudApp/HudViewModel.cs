using CommunityToolkit.Mvvm.ComponentModel;
using HudApp.Services;

namespace HudApp;

public partial class HudViewModel : ObservableObject
{
	private readonly ISpeedService _speed;
	private readonly IMotionService _motion;
	private readonly INavigationService _nav;

	// GPS
	[ObservableProperty] private double speedKph;
	[ObservableProperty] private double headingDegrees;
	[ObservableProperty] private double altitudeMetres;
	[ObservableProperty] private bool hasGpsFix;

	// Navigation
	[ObservableProperty] private bool isNavigating;
	[ObservableProperty] private string turnDirection = "straight";
	[ObservableProperty] private string distanceToTurn = string.Empty;
	[ObservableProperty] private string streetName = string.Empty;

	// Motion
	[ObservableProperty] private double lateralG;
	[ObservableProperty] private double longitudinalG;
	[ObservableProperty] private double yawRateDps;
	[ObservableProperty] private double compassHeading;
	[ObservableProperty] private double pitchDegrees;
	[ObservableProperty] private double rollDegrees;
	[ObservableProperty] private double pressureHpa;
	[ObservableProperty] private double altitudeBaroMetres;
	[ObservableProperty] private double gradientPercent;

	// Display state
	[ObservableProperty] private bool warningActive;
	[ObservableProperty] private double warningOpacity = 1.0;
	[ObservableProperty] private double rpmPercent;
	[ObservableProperty] private string speedUnit = "km/h";
	[ObservableProperty] private double maxSpeedRange = 180.0;
	[ObservableProperty] private string clockText = DateTime.Now.ToString("HH:mm");

	public Action? InvalidateCanvas { get; set; }

	public HudViewModel(ISpeedService speed, IMotionService motion, INavigationService nav)
	{
		_speed = speed;
		_motion = motion;
		_nav = nav;

		_speed.SpeedChanged += OnSpeedChanged;
		_motion.MotionChanged += OnMotionChanged;
		_nav.NavigationChanged += OnNavigationChanged;
	}

	public async Task StartAsync()
	{
		await _speed.StartAsync();
		_motion.Start();
		_nav.Start();
	}

	public void Stop()
	{
		_speed.Stop();
		_motion.Stop();
		_nav.Stop();
	}

	public void Tick()
	{
		ClockText = DateTime.Now.ToString("HH:mm");
		InvalidateCanvas?.Invoke();
	}

	private void OnSpeedChanged(object? sender, SpeedReading r)
	{
		MainThread.BeginInvokeOnMainThread(() =>
		{
			SpeedKph = r.SpeedKph;
			if (!double.IsNaN(r.HeadingDegrees)) HeadingDegrees = r.HeadingDegrees;
			AltitudeMetres = r.AltitudeMetres;
			HasGpsFix = r.HasFix;
		});
	}

	private void OnMotionChanged(object? sender, MotionReading r)
	{
		MainThread.BeginInvokeOnMainThread(() =>
		{
			LateralG = r.LateralG / 9.81;
			LongitudinalG = r.LongitudinalG / 9.81;
			YawRateDps = r.YawRateDps;
			CompassHeading = r.CompassHeading;
			PitchDegrees = r.PitchDegrees;
			RollDegrees = r.RollDegrees;
			PressureHpa = r.PressureHpa;
			AltitudeBaroMetres = r.AltitudeBaroMetres;
			GradientPercent = r.GradientPercent;
			RpmPercent = r.RpmPercent;
		});
	}

	private void OnNavigationChanged(object? sender, NavigationReading r)
	{
		MainThread.BeginInvokeOnMainThread(() =>
		{
			IsNavigating = r.IsNavigating;
			TurnDirection = r.TurnDirection;
			DistanceToTurn = r.DistanceToTurn;
			StreetName = r.StreetName;
		});
	}

}
