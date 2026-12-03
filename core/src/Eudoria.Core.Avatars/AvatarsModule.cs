using Eudoria.Core.Avatars.Catalogs;
using Eudoria.Core.Avatars.Http;
using Eudoria.Core.Avatars.Persistence;
using Microsoft.AspNetCore.Builder;
using Microsoft.AspNetCore.RateLimiting;
using Microsoft.AspNetCore.Routing;
using Microsoft.EntityFrameworkCore;
using Microsoft.Extensions.DependencyInjection;
using Microsoft.Extensions.DependencyInjection.Extensions;
using Microsoft.Extensions.Options;
using Npgsql;
using Npgsql.EntityFrameworkCore.PostgreSQL.Infrastructure;

namespace Eudoria.Core.Avatars;

/// <summary>
/// Entry point of the Avatars module (the avatar of each account, plan 2.2). Everything else is
/// internal. The module knows accounts only by the identifier of the verified access token; it never
/// reads the tables of another module.
/// </summary>
public static class AvatarsModule
{
    /// <summary>
    /// Registers the module's services. The host provides the shared <see cref="NpgsqlDataSource"/>,
    /// authentication, and calls <c>UseRateLimiter()</c>. The catalogs are read and checked right
    /// now: the core refuses to start with an invalid catalog.
    /// </summary>
    public static IServiceCollection AddAvatarsModule(this IServiceCollection services)
    {
        services.AddSingleton(AvatarCatalogs.LoadEmbedded());
        services.AddDbContext<AvatarsDbContext>((serviceProvider, options) =>
            options.UseNpgsql(serviceProvider.GetRequiredService<NpgsqlDataSource>(), ConfigureNpgsql));
        services.TryAddSingleton(TimeProvider.System);
        services.AddScoped<AvatarStore>();

        services.AddOptions<AvatarThrottlingOptions>()
            .BindConfiguration(AvatarThrottlingOptions.SectionName)
            .Validate(options => options.IsValid(), "Invalid 'Avatars:Throttling' settings.")
            .ValidateOnStart();
        services.AddOptions<RateLimiterOptions>()
            .Configure<IOptions<AvatarThrottlingOptions>>((limiter, throttling) => AvatarRateLimitPolicy.Configure(limiter, throttling.Value));
        return services;
    }

    /// <summary>Maps the module's public routes under the given version group (e.g. /v1).</summary>
    public static RouteGroupBuilder MapAvatarsEndpoints(this RouteGroupBuilder api)
    {
        api.MapGet("/me/avatar", AvatarEndpoints.GetMineAsync)
            .RequireAuthorization().RequireRateLimiting(AvatarRateLimitPolicy.Read);
        api.MapPut("/me/avatar", AvatarEndpoints.ReplaceMineAsync)
            .RequireAuthorization().RequireRateLimiting(AvatarRateLimitPolicy.Write);
        api.MapGet("/avatar-catalogs/{catalogId}", AvatarEndpoints.GetCatalog)
            .RequireAuthorization().RequireRateLimiting(AvatarRateLimitPolicy.Catalog);
        return api;
    }

    /// <summary>The module keeps its migration history in its own schema.</summary>
    internal static void ConfigureNpgsql(NpgsqlDbContextOptionsBuilder npgsql) =>
        npgsql.MigrationsHistoryTable(AvatarsDbContext.MigrationsHistoryTable, AvatarsDbContext.Schema);
}
