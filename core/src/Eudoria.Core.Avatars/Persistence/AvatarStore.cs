using System.Text;
using Eudoria.Core.Avatars.Documents;
using Microsoft.EntityFrameworkCore;

namespace Eudoria.Core.Avatars.Persistence;

internal sealed record StoredAvatar(AvatarDocument Avatar, DateTimeOffset UpdatedAt);

/// <summary>Reads and replaces the avatar of an account.</summary>
internal sealed class AvatarStore(AvatarsDbContext database, TimeProvider time)
{
    public async Task<StoredAvatar?> FindAsync(Guid accountId, CancellationToken cancellationToken)
    {
        AvatarRecord? record = await database.Avatars.AsNoTracking()
            .SingleOrDefaultAsync(avatar => avatar.AccountId == accountId, cancellationToken);
        if (record is null)
        {
            return null;
        }

        AvatarDocument avatar = AvatarDocument.Parse(Encoding.UTF8.GetBytes(record.Document))
            ?? throw new InvalidOperationException("A stored avatar is not readable."); // never written by this core
        return new StoredAvatar(avatar, record.UpdatedAt);
    }

    /// <summary>Last save wins, even for simultaneous first saves (single statement).</summary>
    public async Task<DateTimeOffset> SaveAsync(Guid accountId, AvatarDocument avatar, CancellationToken cancellationToken)
    {
        // PostgreSQL keeps microseconds: the answer must be the date that will be read back.
        DateTimeOffset now = time.GetUtcNow();
        DateTimeOffset updatedAt = now.AddTicks(-(now.Ticks % TimeSpan.TicksPerMicrosecond));
        await database.Database.ExecuteSqlAsync(
            $"""
            INSERT INTO avatars.avatar (account_id, format_version, catalog, document, updated_at)
            VALUES ({accountId}, {avatar.FormatVersion}, {avatar.Catalog}, {avatar.ToCanonicalJson()}::jsonb, {updatedAt})
            ON CONFLICT (account_id) DO UPDATE SET
                format_version = excluded.format_version, catalog = excluded.catalog,
                document = excluded.document, updated_at = excluded.updated_at
            """,
            cancellationToken);
        return updatedAt;
    }
}
