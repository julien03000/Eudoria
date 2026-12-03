using Microsoft.EntityFrameworkCore;
using Microsoft.EntityFrameworkCore.Metadata.Builders;

namespace Eudoria.Core.Avatars.Persistence;

/// <summary>Database of the Avatars module: PostgreSQL schema "avatars", owned by this module only.</summary>
internal sealed class AvatarsDbContext(DbContextOptions<AvatarsDbContext> options) : DbContext(options)
{
    public const string Schema = "avatars";
    public const string MigrationsHistoryTable = "__ef_migrations_history";

    public DbSet<AvatarRecord> Avatars => Set<AvatarRecord>();

    protected override void OnModelCreating(ModelBuilder modelBuilder)
    {
        modelBuilder.HasDefaultSchema(Schema);
        EntityTypeBuilder<AvatarRecord> avatar = modelBuilder.Entity<AvatarRecord>();
        avatar.ToTable("avatar");
        avatar.HasKey(record => record.AccountId).HasName("pk_avatar");
        avatar.Property(record => record.AccountId).HasColumnName("account_id").ValueGeneratedNever();
        avatar.Property(record => record.FormatVersion).HasColumnName("format_version");
        avatar.Property(record => record.Catalog).HasColumnName("catalog").HasMaxLength(64);
        avatar.Property(record => record.Document).HasColumnName("document").HasColumnType("jsonb");
        avatar.Property(record => record.UpdatedAt).HasColumnName("updated_at");
    }
}
