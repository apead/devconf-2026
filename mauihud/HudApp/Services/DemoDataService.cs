namespace HudApp.Services;

/// <summary>Feature-flag for demo / simulator mode (no GPS or sensors required).</summary>
public sealed class DemoDataService
{
	public static bool Enabled { get; set; } = true;
}
