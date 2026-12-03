namespace Eudoria.Core.Avatars.Persistence;

/// <summary>Row of avatars.avatar: the one avatar of an account.</summary>
internal sealed class AvatarRecord
{
    public Guid AccountId { get; init; }

    public int FormatVersion { get; init; }

    public string Catalog { get; init; } = "";

    /// <summary>The avatar (jsonb: PostgreSQL reorders the keys, reading puts them back in canonical order).</summary>
    public string Document { get; init; } = "";

    public DateTimeOffset UpdatedAt { get; init; }
}
