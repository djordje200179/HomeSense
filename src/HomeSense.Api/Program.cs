using Azure.Identity;
using Kusto.Data;
using Kusto.Data.Net.Client;
using Microsoft.Azure.Functions.Worker.Builder;
using Microsoft.Extensions.DependencyInjection;
using Microsoft.Extensions.Hosting;

var builder = FunctionsApplication.CreateBuilder(args);
builder.ConfigureFunctionsWebApplication();

// In Azure: a service principal from AZURE_TENANT_ID, AZURE_CLIENT_ID and AZURE_CLIENT_SECRET. Locally: the az CLI login.
var credential = new ChainedTokenCredential(new EnvironmentCredential(), new AzureCliCredential());
var connection = new KustoConnectionStringBuilder(builder.Configuration["KustoCluster"], builder.Configuration["KustoDatabase"]).WithAadAzureTokenCredentialsAuthentication(credential);
builder.Services.AddSingleton(KustoClientFactory.CreateCslQueryProvider(connection));

builder.Build().Run();
