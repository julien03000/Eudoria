using System.Reflection;

namespace Eudoria.Core.Avatars.Catalogs;

/// <summary>Every published catalog, and the current one (the only one new avatars are accepted for).</summary>
internal sealed class AvatarCatalogs
{
    public const string CurrentId = "eudoria-avatar-1";

    private const string ResourcePrefix = "Eudoria.Core.Avatars.AvatarCatalog.";

    private readonly Dictionary<string, AvatarCatalogDefinition> _catalogs;

    public AvatarCatalogs(IEnumerable<AvatarCatalogDefinition> catalogs, string currentId)
    {
        _catalogs = catalogs.ToDictionary(catalog => catalog.Id, StringComparer.Ordinal);
        Current = _catalogs[currentId];
    }

    public AvatarCatalogDefinition Current { get; }

    public AvatarCatalogDefinition? Find(string id) => _catalogs.GetValueOrDefault(id);

    /// <summary>The catalogs shipped with the core (core/src/Eudoria.Core.Avatars/AvatarCatalog).</summary>
    public static AvatarCatalogs LoadEmbedded()
    {
        Assembly assembly = typeof(AvatarCatalogs).Assembly;
        return new AvatarCatalogs(
            assembly.GetManifestResourceNames()
                .Where(name => name.StartsWith(ResourcePrefix, StringComparison.Ordinal))
                .Select(name => AvatarCatalogDefinition.Load(Read(assembly, name))),
            CurrentId);
    }

    private static byte[] Read(Assembly assembly, string name)
    {
        using Stream stream = assembly.GetManifestResourceStream(name)!;
        using MemoryStream buffer = new();
        stream.CopyTo(buffer);
        return buffer.ToArray();
    }
}
