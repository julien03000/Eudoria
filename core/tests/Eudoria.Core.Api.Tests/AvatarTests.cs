using System.Net;
using System.Net.Http.Headers;
using System.Text;
using System.Text.Json.Nodes;
using Eudoria.Core.Api.Tests.Infrastructure;
using Eudoria.Core.Avatars.Catalogs;
using Eudoria.Core.Avatars.Persistence;
using Microsoft.AspNetCore.Authorization;
using Microsoft.AspNetCore.Routing;
using Microsoft.AspNetCore.TestHost;
using Microsoft.EntityFrameworkCore;
using Microsoft.Extensions.DependencyInjection;

namespace Eudoria.Core.Api.Tests;

/// <summary>
/// The avatar of an account (plan 2.2), on a real database: read back identical, private to its
/// account, refused when a rule is broken. The rules themselves are in Eudoria.Core.Avatars.Tests.
/// </summary>
[Collection(PostgresCollectionDefinition.Name)]
public sealed class AvatarTests(PostgresFixture database)
{
    /// <summary>A catalog that exists but is not the current one, see <see cref="WithObsoleteCatalog"/>.</summary>
    internal const string ObsoleteCatalog = "eudoria-avatar-0";

    private const string CurrentCatalog = "eudoria-avatar-1";

    private static readonly Uri AvatarRoute = new("/v1/me/avatar", UriKind.Relative);

    private static CancellationToken Cancellation => TestContext.Current.CancellationToken;

    [Fact]
    public async Task ANewAccount_HasTheDefaultAvatarOfTheCatalog_AndNothingIsStored()
    {
        await using CoreApiFactory factory = new(database.ConnectionString);
        using HttpClient client = factory.CreateClient();
        (string accessToken, Guid accountId) = await LogInAsync(client);

        string body = await GetTextAsync(client, accessToken);

        Assert.Equal(
            """{"avatar":{"formatVersion":1,"catalog":"eudoria-avatar-1","face":{"base":"ada","mix":{}},"options":{"hair":"cornrows","shirt":"on","shoes":"on","trousers":"on"}},"currentCatalog":"eudoria-avatar-1"}""",
            body);
        await using AvatarsDbContext avatars = database.CreateAvatarsDbContext();
        Assert.False(await avatars.Avatars.AnyAsync(avatar => avatar.AccountId == accountId, Cancellation));
    }

    [Fact]
    public async Task ASavedAvatar_IsReadBackByteForByte_FromAnotherSessionAndAnotherCore()
    {
        string saved;
        string email;
        await using (CoreApiFactory factory = new(database.ConnectionString))
        {
            using HttpClient client = factory.CreateClient();
            (email, _) = await SessionTests.RegisterAsync(client);
            string accessToken = AccountSecurityTests.Access(await SessionTests.LoginJsonAsync(client, email));
            using HttpResponseMessage put = await PutAsync(client, accessToken, AvatarJson(mix: "\"vivian\":0.2999999,\"kelvin\":0.071428574621677399"));
            Assert.Equal(HttpStatusCode.OK, put.StatusCode);
            saved = await put.Content.ReadAsStringAsync(Cancellation);
        }

        await using CoreApiFactory restarted = new(database.ConnectionString);
        using HttpClient otherDevice = restarted.CreateClient();
        string otherToken = AccountSecurityTests.Access(await SessionTests.LoginJsonAsync(otherDevice, email));

        string readBack = await GetTextAsync(otherDevice, otherToken);

        Assert.Equal(saved, readBack); // the date included
        Assert.StartsWith(
            """{"avatar":{"formatVersion":1,"catalog":"eudoria-avatar-1","face":{"base":"ada","mix":{"kelvin":0.071,"vivian":0.3}},"options":{"hair":"afro","shirt":"on","shoes":"on","trousers":"on"}},"currentCatalog":"eudoria-avatar-1","updatedAt":""",
            readBack, StringComparison.Ordinal);
    }

    [Fact]
    public async Task SavingAgain_ReplacesTheAvatar_AndMovesTheDate()
    {
        await using CoreApiFactory factory = new(database.ConnectionString);
        using HttpClient client = factory.CreateClient();
        (string accessToken, Guid accountId) = await LogInAsync(client);

        JsonNode first = await PutOkAsync(client, accessToken, AvatarJson(mix: "\"kelvin\":0.5"));
        JsonNode second = await PutOkAsync(client, accessToken, AvatarJson(hair: "cornrows"));

        Assert.Equal("cornrows", second["avatar"]!["options"]!["hair"]!.GetValue<string>());
        Assert.Empty(second["avatar"]!["face"]!["mix"]!.AsObject());
        Assert.True(second["updatedAt"]!.GetValue<DateTimeOffset>() > first["updatedAt"]!.GetValue<DateTimeOffset>());
        await using AvatarsDbContext avatars = database.CreateAvatarsDbContext();
        AvatarRecord stored = await avatars.Avatars.SingleAsync(avatar => avatar.AccountId == accountId, Cancellation);
        Assert.Equal(1, stored.FormatVersion);
        Assert.Equal(CurrentCatalog, stored.Catalog);
        Assert.Contains("cornrows", stored.Document, StringComparison.Ordinal);
        Assert.Equal(second["updatedAt"]!.GetValue<DateTimeOffset>(), stored.UpdatedAt);
    }

    [Fact]
    public async Task AnAccount_NeverSeesNorChangesTheAvatarOfAnother()
    {
        await using CoreApiFactory factory = new(database.ConnectionString);
        using HttpClient client = factory.CreateClient();
        (string ana, _) = await LogInAsync(client);
        (string ben, _) = await LogInAsync(client);
        await PutOkAsync(client, ana, AvatarJson(mix: "\"kelvin\":0.5"));
        string anaBefore = await GetTextAsync(client, ana);

        Assert.DoesNotContain("kelvin", await GetTextAsync(client, ben), StringComparison.Ordinal);
        await PutOkAsync(client, ben, AvatarJson(mix: "\"vivian\":0.9"));

        Assert.Equal(anaBefore, await GetTextAsync(client, ana));
        Assert.Contains("vivian", await GetTextAsync(client, ben), StringComparison.Ordinal);
    }

    [Fact]
    public async Task SimultaneousFirstSaves_AllSucceed_AndOneAvatarRemains()
    {
        await using CoreApiFactory factory = new(database.ConnectionString);
        using HttpClient client = factory.CreateClient();
        (string accessToken, Guid accountId) = await LogInAsync(client);

        HttpResponseMessage[] responses = await Task.WhenAll(
            Enumerable.Range(1, 8).Select(i => PutAsync(client, accessToken, AvatarJson(mix: $"\"kelvin\":0.{i}"))));

        Assert.All(responses, response => Assert.Equal(HttpStatusCode.OK, response.StatusCode));
        Array.ForEach(responses, response => response.Dispose());
        await using AvatarsDbContext avatars = database.CreateAvatarsDbContext();
        Assert.Equal(1, await avatars.Avatars.CountAsync(avatar => avatar.AccountId == accountId, Cancellation));
    }

    [Theory]
    [InlineData("missing")]
    [InlineData("garbage")]
    [InlineData("revoked")]
    [InlineData("entry-ticket")]
    public async Task WithoutAValidAccessToken_EveryAvatarRouteReturns401(string kind)
    {
        await using CoreApiFactory factory = new(database.ConnectionString);
        using HttpClient client = factory.CreateClient();
        (string accessToken, _) = await LogInAsync(client);
        string? token = null;
        switch (kind)
        {
            case "garbage":
                token = "not-a-jwt";
                break;
            case "revoked":
                using (await AccountSecurityTests.RevokeAllAsync(client, accessToken))
                {
                    token = accessToken;
                }

                break;
            case "entry-ticket":
                token = await EntryTicketTests.TicketAsync(client, accessToken, "sandbox");
                break;
        }

        using HttpResponseMessage get = await GetAsync(client, AvatarRoute, token);
        using HttpResponseMessage put = await PutAsync(client, token, AvatarJson());
        using HttpResponseMessage catalog = await GetAsync(client, CatalogRoute(CurrentCatalog), token);

        Assert.All([get, put, catalog], response => Assert.Equal(HttpStatusCode.Unauthorized, response.StatusCode));
    }

    [Theory]
    [InlineData("\"kelvin\":0.8,\"vivian\":0.7", "afro", "face.mix", "face_total_exceeded")]
    [InlineData("\"kelvin\":-0.1", "afro", "face.mix", "face_share_invalid")]
    [InlineData("\"nobody\":0.1", "afro", "face.mix", "face_unknown")]
    [InlineData("", "mohawk", "options", "option_value_unknown")]
    public async Task ABrokenRule_Returns400_AndTheSavedAvatarIsKept(string mix, string hair, string field, string code)
    {
        await using CoreApiFactory factory = new(database.ConnectionString);
        using HttpClient client = factory.CreateClient();
        (string accessToken, _) = await LogInAsync(client);
        await PutOkAsync(client, accessToken, AvatarJson(mix: "\"kelvin\":0.5"));
        string before = await GetTextAsync(client, accessToken);

        using HttpResponseMessage response = await PutAsync(client, accessToken, AvatarJson(mix: mix, hair: hair));

        await AssertProblemAsync(response, HttpStatusCode.BadRequest, "Bad Request", field, code);
        Assert.Equal(before, await GetTextAsync(client, accessToken));
    }

    [Theory]
    [InlineData("eudoria-avatar-2")]
    [InlineData("")]
    [InlineData("EUDORIA-AVATAR-1")]
    public async Task AnUnknownCatalog_Returns400(string catalog)
    {
        await using CoreApiFactory factory = new(database.ConnectionString);
        using HttpClient client = factory.CreateClient();
        (string accessToken, _) = await LogInAsync(client);

        using HttpResponseMessage response = await PutAsync(client, accessToken, AvatarJson(catalog: catalog));

        await AssertProblemAsync(response, HttpStatusCode.BadRequest, "Bad Request", "catalog", "catalog_unknown");
    }

    [Fact]
    public async Task AnObsoleteCatalog_Returns409_ButItsAvatarsAreStillReadAndItIsStillServed()
    {
        (string email, string oldAvatar) = ("", "");
        await using (CoreApiFactory before = new(database.ConnectionString,
            configureServices: services => Replace(services, currentId: ObsoleteCatalog)))
        {
            using HttpClient client = before.CreateClient();
            (email, _) = await SessionTests.RegisterAsync(client);
            string token = AccountSecurityTests.Access(await SessionTests.LoginJsonAsync(client, email));
            oldAvatar = (await PutOkAsync(client, token, AvatarJson(catalog: ObsoleteCatalog)))["avatar"]!.ToJsonString();
        }

        await using CoreApiFactory factory = new(database.ConnectionString, configureServices: WithObsoleteCatalog);
        using HttpClient updated = factory.CreateClient();
        string accessToken = AccountSecurityTests.Access(await SessionTests.LoginJsonAsync(updated, email));

        using HttpResponseMessage put = await PutAsync(updated, accessToken, AvatarJson(catalog: ObsoleteCatalog));
        JsonNode read = JsonNode.Parse(await GetTextAsync(updated, accessToken))!;
        using HttpResponseMessage catalog = await GetAsync(updated, CatalogRoute(ObsoleteCatalog), accessToken);

        await AssertProblemAsync(put, HttpStatusCode.Conflict, "Conflict", "catalog", "catalog_obsolete");
        Assert.Equal(oldAvatar, read["avatar"]!.ToJsonString());
        Assert.Equal(CurrentCatalog, read["currentCatalog"]!.GetValue<string>());
        Assert.Equal(HttpStatusCode.OK, catalog.StatusCode);
    }

    [Fact]
    public async Task ABodyOfMoreThan4KiB_OrNotDeclaredAsJson_IsRefused()
    {
        await using CoreApiFactory factory = new(database.ConnectionString);
        using HttpClient client = factory.CreateClient();
        (string accessToken, _) = await LogInAsync(client);
        string json = AvatarJson();
        string atTheLimit = json + new string(' ', 4096 - Encoding.UTF8.GetByteCount(json));

        using HttpResponseMessage accepted = await PutAsync(client, accessToken, atTheLimit);
        using HttpResponseMessage tooLarge = await PutAsync(client, accessToken, atTheLimit + " ");
        using HttpResponseMessage tooLargeChunked = await PutAsync(client, accessToken, atTheLimit + " ", chunked: true);
        using HttpResponseMessage notJson = await PutAsync(client, accessToken, json, mediaType: "text/plain");

        Assert.Equal(HttpStatusCode.OK, accepted.StatusCode);
        foreach (HttpResponseMessage refused in new[] { tooLarge, tooLargeChunked, notJson })
        {
            await AssertProblemAsync(refused, HttpStatusCode.BadRequest, "Bad Request", "body", "body_invalid");
        }
    }

    [Fact]
    public async Task TheCatalog_IsServedAsPublished()
    {
        await using CoreApiFactory factory = new(database.ConnectionString);
        using HttpClient client = factory.CreateClient();
        (string accessToken, _) = await LogInAsync(client);

        using HttpResponseMessage response = await GetAsync(client, CatalogRoute(CurrentCatalog), accessToken);

        Assert.Equal(HttpStatusCode.OK, response.StatusCode);
        Assert.Equal(AvatarCatalogs.LoadEmbedded().Current.Json, await response.Content.ReadAsByteArrayAsync(Cancellation));
    }

    [Theory]
    [InlineData("Read")]
    [InlineData("Write")]
    [InlineData("Catalog")]
    public async Task EachRoute_HasItsOwnLimitPerClientAddress(string route)
    {
        await using CoreApiFactory factory = new(database.ConnectionString,
            settings: new Dictionary<string, string> { [$"Avatars:Throttling:{route}:PermitLimit"] = "1" });
        using HttpClient client = factory.CreateClient();
        (string accessToken, _) = await LogInAsync(client);
        Dictionary<string, Func<string, Task<HttpResponseMessage>>> routes = new()
        {
            ["Read"] = address => GetAsync(client, AvatarRoute, accessToken, address),
            ["Write"] = address => PutAsync(client, accessToken, AvatarJson(), address: address),
            ["Catalog"] = address => GetAsync(client, CatalogRoute(CurrentCatalog), accessToken, address),
        };

        using HttpResponseMessage first = await routes[route]("192.0.2.1");
        using HttpResponseMessage second = await routes[route]("192.0.2.1");
        using HttpResponseMessage elsewhere = await routes[route]("192.0.2.2");

        Assert.Equal(HttpStatusCode.OK, first.StatusCode);
        await AssertProblemAsync(second, HttpStatusCode.TooManyRequests, "Too Many Requests", "request", "too_many_attempts");
        Assert.Equal(TimeSpan.FromSeconds(10), second.Headers.RetryAfter?.Delta);
        Assert.Equal(HttpStatusCode.OK, elsewhere.StatusCode);
        foreach (string other in routes.Keys.Where(name => name != route))
        {
            using HttpResponseMessage response = await routes[other]("192.0.2.1");
            Assert.Equal(HttpStatusCode.OK, response.StatusCode);
        }
    }

    /// <summary>The handlers also answer 401 without an account: this one checks the first barrier on its own.</summary>
    [Fact]
    public async Task EveryAvatarRoute_RequiresAuthorization()
    {
        await using CoreApiFactory factory = new(database.ConnectionString);

        RouteEndpoint[] routes =
        [
            .. factory.Services.GetRequiredService<EndpointDataSource>().Endpoints.OfType<RouteEndpoint>()
                .Where(route => route.RoutePattern.RawText!.Contains("avatar", StringComparison.Ordinal)),
        ];

        Assert.Equal(3, routes.Length);
        Assert.All(routes, route => Assert.NotNull(route.Metadata.GetMetadata<IAuthorizeData>()));
    }

    [Fact]
    public async Task Model_HasNoChangeWithoutAMigration()
    {
        await using AvatarsDbContext avatars = database.CreateAvatarsDbContext();

        Assert.False(avatars.Database.HasPendingModelChanges(),
            "The Avatars model changed without a migration: run 'dotnet ef migrations add <Name> --project core/src/Eudoria.Core.Avatars --output-dir Persistence/Migrations'.");
        Assert.Empty(await avatars.Database.GetPendingMigrationsAsync(Cancellation));
    }

    // ---------- Helpers (also used by the contract tests) ----------

    internal static string AvatarJson(string mix = "", string hair = "afro", string catalog = CurrentCatalog) =>
        $$$"""{"formatVersion":1,"catalog":"{{{catalog}}}","face":{"base":"ada","mix":{{{{mix}}}}},"options":{"hair":"{{{hair}}}","shirt":"on","shoes":"on","trousers":"on"}}""";

    /// <summary>A core that knows an older catalog besides the current one.</summary>
    internal static void WithObsoleteCatalog(IServiceCollection services) => Replace(services, CurrentCatalog);

    internal static async Task<HttpResponseMessage> PutAsync(
        HttpClient client, string? accessToken, string body, string mediaType = "application/json", bool chunked = false, string? address = null)
    {
        using HttpRequestMessage request = new(HttpMethod.Put, AvatarRoute);
        request.Content = new StringContent(body, Encoding.UTF8, mediaType);
        request.Headers.TransferEncodingChunked = chunked ? true : null;
        return await SendAsync(client, request, accessToken, address);
    }

    private static async Task<HttpResponseMessage> GetAsync(HttpClient client, Uri route, string? accessToken, string? address = null)
    {
        using HttpRequestMessage request = new(HttpMethod.Get, route);
        return await SendAsync(client, request, accessToken, address);
    }

    private static async Task<HttpResponseMessage> SendAsync(HttpClient client, HttpRequestMessage request, string? accessToken, string? address)
    {
        if (accessToken is not null)
        {
            request.Headers.Authorization = new AuthenticationHeaderValue("Bearer", accessToken);
        }

        if (address is not null)
        {
            request.Headers.Add(CoreApiFactory.ClientAddressHeader, address);
        }

        return await client.SendAsync(request, Cancellation);
    }

    private static async Task<JsonNode> PutOkAsync(HttpClient client, string accessToken, string body)
    {
        using HttpResponseMessage response = await PutAsync(client, accessToken, body);
        Assert.Equal(HttpStatusCode.OK, response.StatusCode);
        return await SessionTests.ReadJsonAsync(response);
    }

    private static async Task<string> GetTextAsync(HttpClient client, string accessToken)
    {
        using HttpResponseMessage response = await GetAsync(client, AvatarRoute, accessToken);
        Assert.Equal(HttpStatusCode.OK, response.StatusCode);
        return await response.Content.ReadAsStringAsync(Cancellation);
    }

    private static Uri CatalogRoute(string id) => new($"/v1/avatar-catalogs/{id}", UriKind.Relative);

    private static async Task<(string AccessToken, Guid AccountId)> LogInAsync(HttpClient client)
    {
        (string email, _) = await SessionTests.RegisterAsync(client);
        string accessToken = AccountSecurityTests.Access(await SessionTests.LoginJsonAsync(client, email));
        using HttpResponseMessage me = await SessionTests.GetMeAsync(client, accessToken);
        return (accessToken, (await SessionTests.ReadJsonAsync(me))["id"]!.GetValue<Guid>());
    }

    private static void Replace(IServiceCollection services, string currentId)
    {
        AvatarCatalogDefinition current = AvatarCatalogs.LoadEmbedded().Current;
        AvatarCatalogDefinition older = AvatarCatalogDefinition.Load(Encoding.UTF8.GetBytes(
            Encoding.UTF8.GetString(current.Json).Replace(CurrentCatalog, ObsoleteCatalog, StringComparison.Ordinal)));
        services.AddSingleton(new AvatarCatalogs([older, current], currentId));
    }

    private static async Task AssertProblemAsync(HttpResponseMessage response, HttpStatusCode status, string title, string field, string code)
    {
        Assert.Equal(status, response.StatusCode);
        Assert.Equal("application/problem+json", response.Content.Headers.ContentType?.MediaType);
        Assert.Equal(
            $$"""{"type":"about:blank","title":"{{title}}","status":{{(int)status}},"errors":[{"field":"{{field}}","code":"{{code}}"}]}""",
            await response.Content.ReadAsStringAsync(Cancellation));
    }
}
