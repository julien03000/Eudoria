using System.Globalization;
using Eudoria.Core.Avatars.Documents;
using Microsoft.AspNetCore.Http;
using Microsoft.AspNetCore.Http.HttpResults;

namespace Eudoria.Core.Avatars.Http;

/// <summary>One error of the contract's Problem.errors list.</summary>
internal sealed record FieldError(string Field, string Code);

/// <summary>RFC 9457 problem details, with one machine-readable code per error.</summary>
internal sealed record Problem(string Type, string Title, int Status, IReadOnlyList<FieldError> Errors);

/// <summary>The contract's error responses (application/problem+json).</summary>
internal static class AvatarProblems
{
    public static JsonHttpResult<Problem> BadRequest(IReadOnlyList<FieldError> errors) =>
        Create(StatusCodes.Status400BadRequest, "Bad Request", errors);

    public static JsonHttpResult<Problem> Conflict(FieldError error) =>
        Create(StatusCodes.Status409Conflict, "Conflict", [error]);

    public static JsonHttpResult<Problem> NotFound(FieldError error) =>
        Create(StatusCodes.Status404NotFound, "Not Found", [error]);

    /// <summary>429 too_many_attempts, with Retry-After (whole seconds, rounded up, at least 1).</summary>
    public static JsonHttpResult<Problem> TooManyRequests(HttpContext context, TimeSpan retryAfter)
    {
        long seconds = Math.Max(1, (long)Math.Ceiling(retryAfter.TotalSeconds));
        context.Response.Headers.RetryAfter = seconds.ToString(CultureInfo.InvariantCulture);
        return Create(StatusCodes.Status429TooManyRequests, "Too Many Requests",
            [new FieldError(AvatarRules.Fields.Request, AvatarRules.ErrorCodes.TooManyAttempts)]);
    }

    private static JsonHttpResult<Problem> Create(int status, string title, IReadOnlyList<FieldError> errors) =>
        TypedResults.Json(new Problem("about:blank", title, status, errors), contentType: "application/problem+json", statusCode: status);
}
