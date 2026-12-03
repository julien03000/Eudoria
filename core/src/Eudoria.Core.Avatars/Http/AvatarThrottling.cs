using System.Threading.RateLimiting;
using Eudoria.Core.Identity.Throttling;
using Microsoft.AspNetCore.Http;
using Microsoft.AspNetCore.RateLimiting;

namespace Eudoria.Core.Avatars.Http;

/// <summary>Requests per client address, per route (section "Avatars:Throttling" of the configuration).</summary>
internal sealed class AvatarThrottlingOptions
{
    public const string SectionName = "Avatars:Throttling";

    public AvatarRateLimit Read { get; set; } = new() { PermitLimit = 60, Window = TimeSpan.FromMinutes(1) };

    public AvatarRateLimit Write { get; set; } = new() { PermitLimit = 30, Window = TimeSpan.FromMinutes(1) };

    public AvatarRateLimit Catalog { get; set; } = new() { PermitLimit = 60, Window = TimeSpan.FromMinutes(1) };

    public bool IsValid() => Read.IsValid() && Write.IsValid() && Catalog.IsValid();
}

/// <summary>A sliding window: at most <see cref="PermitLimit"/> requests per <see cref="Window"/>.</summary>
internal sealed class AvatarRateLimit
{
    public int PermitLimit { get; set; }

    public TimeSpan Window { get; set; }

    public bool IsValid() => PermitLimit >= 1 && Window >= TimeSpan.FromSeconds(1);
}

/// <summary>One sliding window per client address; rejections get the contract's 429 with Retry-After.</summary>
internal sealed class AvatarRateLimitPolicy(AvatarRateLimit limit) : IRateLimiterPolicy<string>
{
    public const string Read = "avatars-read";
    public const string Write = "avatars-write";
    public const string Catalog = "avatars-catalog";

    private const int SegmentsPerWindow = 6;

    public Func<OnRejectedContext, CancellationToken, ValueTask>? OnRejected { get; } = async (context, _) =>
    {
        TimeSpan retryAfter = context.Lease.TryGetMetadata(MetadataName.RetryAfter, out TimeSpan fromLease)
            ? fromLease
            : limit.Window / SegmentsPerWindow;
        await AvatarProblems.TooManyRequests(context.HttpContext, retryAfter).ExecuteAsync(context.HttpContext);
    };

    public RateLimitPartition<string> GetPartition(HttpContext httpContext) =>
        RateLimitPartition.GetSlidingWindowLimiter(
            ClientAddress.Key(httpContext.Connection.RemoteIpAddress),
            _ => new SlidingWindowRateLimiterOptions
            {
                PermitLimit = limit.PermitLimit,
                Window = limit.Window,
                SegmentsPerWindow = SegmentsPerWindow,
                QueueLimit = 0,
            });

    public static void Configure(RateLimiterOptions limiter, AvatarThrottlingOptions settings)
    {
        limiter.AddPolicy(Read, new AvatarRateLimitPolicy(settings.Read));
        limiter.AddPolicy(Write, new AvatarRateLimitPolicy(settings.Write));
        limiter.AddPolicy(Catalog, new AvatarRateLimitPolicy(settings.Catalog));
    }
}
