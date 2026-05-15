using Microsoft.Maui.Graphics;
using Font = Microsoft.Maui.Graphics.Font;

namespace HudApp;

public sealed class HudDrawable : IDrawable
{
	public HudViewModel ViewModel { get; }
	public Color ThemeColor { get; set; } = Color.FromArgb("#00FFFF");
	public Color WarningColor { get; set; } = Color.FromArgb("#FFA500");
	public Color SecondaryColor { get; set; } = Color.FromArgb("#888888");

	public HudDrawable(HudViewModel vm) => ViewModel = vm;

	public void Draw(ICanvas canvas, RectF dirty)
	{
		canvas.FillColor = Colors.Black;
		canvas.FillRectangle(dirty);

		var w = dirty.Width;
		var h = dirty.Height;
		var cx = dirty.X + w / 2f;
		var cy = dirty.Y + h / 2f;
		var gaugeR = Math.Min(w, h) * 0.38f; // slightly smaller so nothing overlaps

		// Centre: speed + arc
		DrawSpeed(canvas, cx, cy, w, h);
		DrawSpeedArc(canvas, cx, cy, gaugeR);

		// Top row
		DrawNavigation(canvas, dirty.Left + 24, dirty.Top + 20);
		DrawRpmBar(canvas, cx, dirty.Top + 24, w);
		DrawCompass(canvas, dirty.Right - 110, dirty.Top + 20);

		// Mid-right
		DrawAltitude(canvas, dirty.Right - 150, cy - 40);

		// Bottom row
		DrawGForce(canvas, dirty.Left + 90, dirty.Bottom - 90);
		DrawClock(canvas, dirty.Right - 120, dirty.Bottom - 38);
		DrawWarning(canvas, dirty.Right - 90, dirty.Bottom - 90);
	}

	private void DrawSpeed(ICanvas canvas, float cx, float cy, float w, float h)
	{
		canvas.FontColor = Colors.White;
		canvas.FontSize = Math.Min(w, h) * 0.28f;
		canvas.Font = Font.DefaultBold;
		var text = $"{ViewModel.SpeedKph:0}";
		canvas.DrawString(text, cx - 200, cy - 100, 400, 200,
			HorizontalAlignment.Center, VerticalAlignment.Center);

		canvas.FontColor = SecondaryColor;
		canvas.FontSize = 24;
		canvas.Font = Font.Default;
		canvas.DrawString(ViewModel.SpeedUnit, cx - 100, cy + 70, 200, 30,
			HorizontalAlignment.Center, VerticalAlignment.Top);
	}

	private void DrawSpeedArc(ICanvas canvas, float cx, float cy, float r)
	{
		canvas.StrokeColor = SecondaryColor;
		canvas.StrokeSize = 4;
		canvas.DrawArc(cx - r, cy - r, 2 * r, 2 * r, -220, 40, true, false);

		var pct = Math.Clamp(ViewModel.SpeedKph / Math.Max(1, ViewModel.MaxSpeedRange), 0, 1);
		var endAngle = -220 + (40 - (-220)) * (float)pct;

		canvas.StrokeColor = ThemeColor;
		canvas.StrokeSize = 8;
		canvas.SetShadow(new SizeF(0, 0), 8, ThemeColor);
		canvas.DrawArc(cx - r, cy - r, 2 * r, 2 * r, -220, endAngle, true, false);
		canvas.SetShadow(SizeF.Zero, 0, Colors.Transparent);
	}

	private void DrawClock(ICanvas canvas, float x, float y)
	{
		canvas.FontColor = SecondaryColor;
		canvas.FontSize = 28;
		canvas.Font = Font.DefaultBold;
		canvas.DrawString(ViewModel.ClockText, x, y, 110, 32,
			HorizontalAlignment.Right, VerticalAlignment.Top);
	}

	private void DrawCompass(ICanvas canvas, float x, float y)
	{
		var cx = x + 50;
		var cy = y + 50;
		var r = 36f;

		canvas.StrokeColor = SecondaryColor;
		canvas.StrokeSize = 2;
		canvas.DrawCircle(cx, cy, r);

		var heading = ViewModel.CompassHeading;
		var rad = (heading - 90) * Math.PI / 180.0;
		var nx = cx + (float)(r * 0.85 * Math.Cos(rad - Math.PI));
		var ny = cy + (float)(r * 0.85 * Math.Sin(rad - Math.PI));

		canvas.StrokeColor = ThemeColor;
		canvas.StrokeSize = 3;
		canvas.DrawLine(cx, cy, nx, ny);

		canvas.FontColor = ThemeColor;
		canvas.FontSize = 10;
		canvas.DrawString("N", cx - 5, cy - r - 14, 10, 14, HorizontalAlignment.Center, VerticalAlignment.Top);

		canvas.FontColor = SecondaryColor;
		canvas.FontSize = 14;
		canvas.DrawString($"{(int)heading:000}\u00B0", cx - 30, cy + r + 4, 60, 18,
			HorizontalAlignment.Center, VerticalAlignment.Top);
	}

	private void DrawAltitude(ICanvas canvas, float x, float y)
	{
		canvas.FontColor = SecondaryColor;
		canvas.FontSize = 16;
		canvas.Font = Font.Default;
		var alt = ViewModel.AltitudeBaroMetres != 0 ? ViewModel.AltitudeBaroMetres : ViewModel.AltitudeMetres;
		canvas.DrawString($"ALT {alt:0} m", x, y, 150, 20,
			HorizontalAlignment.Right, VerticalAlignment.Top);

		var grad = ViewModel.GradientPercent;
		var arrow = grad >= 0.5 ? "\u25B2" : grad <= -0.5 ? "\u25BC" : "\u25AC";
		canvas.FontColor = Math.Abs(grad) > 5 ? WarningColor : SecondaryColor;
		canvas.DrawString($"{arrow} {Math.Abs(grad):0.0}%", x, y + 22, 150, 20,
			HorizontalAlignment.Right, VerticalAlignment.Top);
	}

	private void DrawNavigation(ICanvas canvas, float x, float y)
	{
		if (!ViewModel.IsNavigating) return;

		var size = 80f;

		canvas.StrokeColor = Colors.White;
		canvas.FillColor = Colors.White;
		canvas.StrokeSize = 4;
		canvas.SetShadow(SizeF.Zero, 6, Colors.White);

		var path = new PathF();
		switch (ViewModel.TurnDirection)
		{
			case "left":
			case "slight-left":
			case "sharp-left":
				path.MoveTo(x, y + size / 2);
				path.LineTo(x + size / 2, y);
				path.LineTo(x + size / 2, y + size / 4);
				path.LineTo(x + size, y + size / 4);
				path.LineTo(x + size, y + 3 * size / 4);
				path.LineTo(x + size / 2, y + 3 * size / 4);
				path.LineTo(x + size / 2, y + size);
				path.Close();
				break;
			case "right":
			case "slight-right":
			case "sharp-right":
				path.MoveTo(x + size, y + size / 2);
				path.LineTo(x + size / 2, y);
				path.LineTo(x + size / 2, y + size / 4);
				path.LineTo(x, y + size / 4);
				path.LineTo(x, y + 3 * size / 4);
				path.LineTo(x + size / 2, y + 3 * size / 4);
				path.LineTo(x + size / 2, y + size);
				path.Close();
				break;
			case "uturn":
				path.MoveTo(x, y + size);
				path.LineTo(x, y + size / 2);
				path.QuadTo(x, y, x + size / 2, y);
				path.QuadTo(x + size, y, x + size, y + size / 2);
				path.LineTo(x + size, y + size);
				break;
			default: // straight
				path.MoveTo(x + size / 2, y);
				path.LineTo(x + size, y + size / 2);
				path.LineTo(x + 3 * size / 4, y + size / 2);
				path.LineTo(x + 3 * size / 4, y + size);
				path.LineTo(x + size / 4, y + size);
				path.LineTo(x + size / 4, y + size / 2);
				path.LineTo(x, y + size / 2);
				path.Close();
				break;
		}
		canvas.FillPath(path);
		canvas.SetShadow(SizeF.Zero, 0, Colors.Transparent);

		canvas.FontColor = Colors.White;
		canvas.FontSize = 32;
		canvas.Font = Font.DefaultBold;
		canvas.DrawString(ViewModel.DistanceToTurn, x + size + 10, y + 10, 220, 36,
			HorizontalAlignment.Left, VerticalAlignment.Top);

		if (!string.IsNullOrEmpty(ViewModel.StreetName))
		{
			canvas.FontColor = SecondaryColor;
			canvas.FontSize = 18;
			canvas.Font = Font.Default;
			canvas.DrawString(ViewModel.StreetName, x + size + 10, y + 48, 280, 22,
				HorizontalAlignment.Left, VerticalAlignment.Top);
		}
	}

	private void DrawGForce(ICanvas canvas, float cx, float cy)
	{
		var r = 56f;

		canvas.StrokeColor = SecondaryColor;
		canvas.StrokeSize = 2;
		canvas.DrawCircle(cx, cy, r);
		canvas.DrawCircle(cx, cy, r * 0.66f);
		canvas.DrawCircle(cx, cy, r * 0.33f);
		canvas.DrawLine(cx - r, cy, cx + r, cy);
		canvas.DrawLine(cx, cy - r, cx, cy + r);

		var dx = (float)Math.Clamp(ViewModel.LateralG / 1.5, -1, 1) * r;
		var dy = (float)Math.Clamp(-ViewModel.LongitudinalG / 1.5, -1, 1) * r;

		canvas.FillColor = ThemeColor;
		canvas.SetShadow(SizeF.Zero, 6, ThemeColor);
		canvas.FillCircle(cx + dx, cy + dy, 6);
		canvas.SetShadow(SizeF.Zero, 0, Colors.Transparent);

		canvas.FontColor = SecondaryColor;
		canvas.FontSize = 12;
		canvas.DrawString("G", cx - 6, cy - r - 16, 12, 14,
			HorizontalAlignment.Center, VerticalAlignment.Top);
	}

	private void DrawRpmBar(ICanvas canvas, float cx, float y, float totalWidth)
	{
		var barW = totalWidth * 0.35f;
		var barH = 14f;
		var x = cx - barW / 2;

		canvas.StrokeColor = SecondaryColor;
		canvas.StrokeSize = 2;
		canvas.DrawRectangle(x, y, barW, barH);

		canvas.FillColor = ViewModel.RpmPercent > 0.85 ? WarningColor : ThemeColor;
		canvas.FillRectangle(x + 2, y + 2, (barW - 4) * (float)Math.Clamp(ViewModel.RpmPercent, 0, 1), barH - 4);

		canvas.FontColor = SecondaryColor;
		canvas.FontSize = 12;
		canvas.DrawString("RPM", x, y - 18, 50, 14, HorizontalAlignment.Left, VerticalAlignment.Top);
	}

	private void DrawWarning(ICanvas canvas, float cx, float cy)
	{
		if (!ViewModel.WarningActive) return;

		var r = 28f;
		var alpha = (float)Math.Clamp(ViewModel.WarningOpacity, 0, 1);
		var col = WarningColor.WithAlpha(alpha);

		canvas.StrokeColor = col;
		canvas.StrokeSize = 4;
		canvas.SetShadow(SizeF.Zero, 8, col);
		canvas.DrawCircle(cx, cy, r);
		canvas.SetShadow(SizeF.Zero, 0, Colors.Transparent);

		canvas.FontColor = col;
		canvas.FontSize = 32;
		canvas.Font = Font.DefaultBold;
		canvas.DrawString("!", cx - 10, cy - 22, 20, 40,
			HorizontalAlignment.Center, VerticalAlignment.Center);
	}
}
