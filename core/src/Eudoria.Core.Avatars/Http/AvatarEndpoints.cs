using System.Security.Claims;
using System.Text.Json;
using Eudoria.Core.Avatars.Catalogs;
using Eudoria.Core.Avatars.Documents;
using Eudoria.Core.Avatars.Persistence;
using Microsoft.AspNetCore.Http;
using Microsoft.AspNetCore.Http.HttpResults;

namespace Eudoria.Core.Avatars.Http;

/// <summary>The avatar routes (contract: shared/api/core-v1.yaml, tag "avatars").</summary>
internal static class AvatarEndpoints
{
    private const string JsonContentType = "application/json; charset=utf-8";

    public static async Task<IResult> GetMineAsync(ClaimsPrincipal user, AvatarStore store, AvatarCatalogs catalogs, CancellationToken cancellationToken)
    {
        if (!TryGetAccountId(user, out Guid accountId))
        {
            return TypedResults.Challenge();
        }

        StoredAvatar? stored = await store.FindAsync(accountId, cancellationToken);
        return stored is null
            ? MyAvatar(catalogs.Current.DefaultAvatar, catalogs, updatedAt: null)
            : MyAvatar(stored.Avatar, catalogs, stored.UpdatedAt);
    }

    public static async Task<IResult> ReplaceMineAsync(
        HttpRequest request, ClaimsPrincipal user, AvatarStore store, AvatarCatalogs catalogs, CancellationToken cancellationToken)
    {
        if (!TryGetAccountId(user, out Guid accountId))
        {
            return TypedResults.Challenge();
        }

        byte[]? body = await ReadBodyAsync(request, cancellationToken);
        AvatarDocument? avatar = body is null ? null : AvatarDocument.Parse(body);
        if (avatar is null)
        {
            return AvatarProblems.BadRequest([new FieldError(AvatarRules.Fields.Body, AvatarRules.ErrorCodes.BodyInvalid)]);
        }

        AvatarCatalogDefinition? catalog = catalogs.Find(avatar.Catalog);
        if (catalog is null)
        {
            return AvatarProblems.BadRequest([new FieldError(AvatarRules.Fields.Catalog, AvatarRules.ErrorCodes.CatalogUnknown)]);
        }

        if (catalog != catalogs.Current)
        {
            return AvatarProblems.Conflict(new FieldError(AvatarRules.Fields.Catalog, AvatarRules.ErrorCodes.CatalogObsolete));
        }

        AvatarValidation validation = AvatarValidator.Validate(avatar, catalog);
        if (validation.Avatar is null)
        {
            return AvatarProblems.BadRequest(validation.Errors);
        }

        DateTimeOffset updatedAt = await store.SaveAsync(accountId, validation.Avatar, cancellationToken);
        return MyAvatar(validation.Avatar, catalogs, updatedAt);
    }

    public static IResult GetCatalog(string catalogId, AvatarCatalogs catalogs) =>
        catalogs.Find(catalogId) is { } catalog
            ? TypedResults.Bytes(catalog.Json, JsonContentType)
            : AvatarProblems.NotFound(new FieldError(AvatarRules.Fields.CatalogId, AvatarRules.ErrorCodes.CatalogUnknown));

    /// <summary>The account comes from the verified access token only ("sub", claim mapping is off).</summary>
    private static bool TryGetAccountId(ClaimsPrincipal user, out Guid accountId) =>
        Guid.TryParse(user.FindFirstValue("sub"), out accountId);

    /// <summary>Contract schema MyAvatar, the avatar in canonical form.</summary>
    private static FileContentHttpResult MyAvatar(AvatarDocument avatar, AvatarCatalogs catalogs, DateTimeOffset? updatedAt)
    {
        using MemoryStream buffer = new();
        using (Utf8JsonWriter writer = new(buffer))
        {
            writer.WriteStartObject();
            writer.WritePropertyName("avatar");
            avatar.WriteTo(writer);
            writer.WriteString("currentCatalog", catalogs.Current.Id);
            if (updatedAt is { } date)
            {
                writer.WriteString("updatedAt", date);
            }

            writer.WriteEndObject();
        }

        return TypedResults.Bytes(buffer.ToArray(), JsonContentType);
    }

    /// <summary>Null when the body is not declared as JSON or is too large (whatever Content-Length says).</summary>
    private static async Task<byte[]?> ReadBodyAsync(HttpRequest request, CancellationToken cancellationToken)
    {
        if (!request.HasJsonContentType() || request.ContentLength > AvatarRules.MaxBodyBytes)
        {
            return null;
        }

        byte[] buffer = new byte[AvatarRules.MaxBodyBytes + 1];
        int length = await request.Body.ReadAtLeastAsync(buffer, buffer.Length, throwOnEndOfStream: false, cancellationToken);
        return length > AvatarRules.MaxBodyBytes ? null : buffer[..length];
    }
}
