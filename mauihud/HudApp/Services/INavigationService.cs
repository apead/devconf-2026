namespace HudApp.Services;

/// <summary>Provides turn-by-turn navigation data (street name, direction, distance to turn).</summary>
public interface INavigationService
{
	event EventHandler<NavigationReading>? NavigationChanged;
	void Start();
	void Stop();
	bool IsRunning { get; }
}

public readonly record struct NavigationReading(
	bool IsNavigating,
	string TurnDirection,
	string DistanceToTurn,
	string StreetName);
