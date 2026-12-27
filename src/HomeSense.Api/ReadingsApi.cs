using HomeSense.Shared;
using Kusto.Data.Common;
using Microsoft.AspNetCore.Http;
using Microsoft.AspNetCore.Mvc;
using Microsoft.Azure.Functions.Worker;

namespace HomeSense.Api;

public class ReadingsApi(ICslQueryProvider kusto)
{
	[Function("Latest")]
	public async Task<IActionResult> Latest([HttpTrigger(AuthorizationLevel.Anonymous, "get", Route = "readings/latest")] HttpRequest req) =>
		new OkObjectResult(await Query("""
			Readings
			| where Timestamp > ago(30d)
			| summarize arg_max(Timestamp, Value) by Device, Sensor, Field
			| project Timestamp, Device, Sensor, Field, Value
			""", new ClientRequestProperties()));

	[Function("History")]
	public async Task<IActionResult> History([HttpTrigger(AuthorizationLevel.Anonymous, "get", Route = "readings/history")] HttpRequest req)
	{
		if (!Ranges.Hours.TryGetValue(req.Query["range"].ToString(), out var hours))
			return new BadRequestObjectResult($"range must be one of: {string.Join(", ", Ranges.Hours.Keys)}");

		var properties = new ClientRequestProperties();
		properties.SetParameter("hours", hours);
		return new OkObjectResult(await Query("""
			declare query_parameters(hours: int);
			Readings
			| where Timestamp > ago(hours * 1h)
			| summarize Value = avg(Value) by Device, Sensor, Field, Timestamp = bin(Timestamp, max_of(1m, hours * 1h / 120))
			| project Timestamp, Device, Sensor, Field, Value
			| order by Timestamp asc
			""", properties));
	}

	async Task<List<Reading>> Query(string query, ClientRequestProperties properties)
	{
		using var reader = await kusto.ExecuteQueryAsync(kusto.DefaultDatabaseName, query, properties);
		var readings = new List<Reading>();
		while (reader.Read())
			readings.Add(new(DateTime.SpecifyKind(reader.GetDateTime(0), DateTimeKind.Utc), reader.GetString(1), reader.GetString(2), reader.GetString(3), reader.GetDouble(4)));
		return readings;
	}
}
