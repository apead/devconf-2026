using System.Text.RegularExpressions;

namespace HudApp.Services;

/// <summary>
/// Default navigation service that consumes notification updates parsed from
/// Google Maps / Waze by the Android NotificationListenerService.
/// </summary>
public sealed class NotificationNavService : INavigationService
{
	private static readonly Regex DirectionRegex = new(
		@"\b(turn\s+)?(slight\s+left|slight\s+right|sharp\s+left|sharp\s+right|left|right|straight|continue|u-turn|uturn|roundabout)\b",
		RegexOptions.IgnoreCase | RegexOptions.Compiled);

	public event EventHandler<NavigationReading>? NavigationChanged;
	public bool IsRunning { get; private set; }

	public void Start() => IsRunning = true;
	public void Stop() => IsRunning = false;

	/// <summary>Called by the platform NotificationListenerService when a Maps/Waze notification arrives.</summary>
	public void Update(string? title, string? text)
	{
		if (!IsRunning) return;

		var instruction = text ?? string.Empty;
		var distance = title ?? string.Empty;
		var direction = ParseDirection(instruction);
		var streetName = ExtractStreet(instruction);
		var navigating = !string.IsNullOrWhiteSpace(instruction);

		NavigationChanged?.Invoke(this, new NavigationReading(navigating, direction, distance, streetName));
	}

	public void Clear()
	{
		NavigationChanged?.Invoke(this, new NavigationReading(false, "straight", string.Empty, string.Empty));
	}

	private static string ParseDirection(string text)
	{
		var match = DirectionRegex.Match(text);
		if (!match.Success) return "straight";
		var d = match.Groups[2].Value.ToLowerInvariant().Replace(" ", "-");
		return d switch
		{
			"u-turn" or "uturn" => "uturn",
			"continue" => "straight",
			_ => d
		};
	}

	private static string ExtractStreet(string text)
	{
		// "Turn left onto Main St" → "Main St"
		var idx = text.IndexOf(" onto ", StringComparison.OrdinalIgnoreCase);
		if (idx >= 0 && idx + 6 < text.Length)
			return text[(idx + 6)..].Trim();
		return string.Empty;
	}
}
