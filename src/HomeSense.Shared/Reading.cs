namespace HomeSense.Shared;

public record Reading(DateTime Timestamp, string Device, string Sensor, string Field, double Value);

public static class Ranges
{
	public static readonly IReadOnlyDictionary<string, int> Hours = new Dictionary<string, int> { ["1h"] = 1, ["24h"] = 24, ["7d"] = 168, ["30d"] = 720 };
}
