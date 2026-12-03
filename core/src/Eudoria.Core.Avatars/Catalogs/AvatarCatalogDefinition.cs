using System.Text.Json;
using System.Text.RegularExpressions;
using Eudoria.Core.Avatars.Documents;

namespace Eudoria.Core.Avatars.Catalogs;

/// <summary>A published catalog: the faces and options avatars are made of, and the default avatar.</summary>
internal sealed partial class AvatarCatalogDefinition
{
    public required string Id { get; init; }

    public required IReadOnlyList<string> Bases { get; init; }

    public required IReadOnlyList<string> Faces { get; init; }

    public required int MaxMix { get; init; }

    public required IReadOnlyDictionary<string, IReadOnlyList<string>> Options { get; init; }

    public required AvatarDocument DefaultAvatar { get; init; }

    /// <summary>The catalog file, sent to clients as it is.</summary>
    public required byte[] Json { get; init; }

    /// <summary>Reads and checks a catalog file; throws when it is not a sound catalog (the core then refuses to start).</summary>
    public static AvatarCatalogDefinition Load(byte[] json)
    {
        using JsonDocument document = JsonDocument.Parse(json, new JsonDocumentOptions { AllowDuplicateProperties = false });
        JsonElement root = document.RootElement;
        JsonElement face = root.GetProperty("face");
        AvatarCatalogDefinition catalog = new()
        {
            Id = root.GetProperty("id").GetString()!,
            Bases = Strings(face.GetProperty("bases")),
            Faces = Strings(face.GetProperty("faces")),
            MaxMix = face.GetProperty("maxMix").GetInt32(),
            Options = root.GetProperty("options").EnumerateObject()
                .ToDictionary(option => option.Name, option => Strings(option.Value), StringComparer.Ordinal),
            DefaultAvatar = AvatarDocument.Parse(root.GetProperty("defaultAvatar"))
                ?? throw new InvalidOperationException("The default avatar of the catalog is not an avatar."),
            Json = json,
        };
        catalog.Check(root.GetProperty("formatVersion").GetInt32());
        return catalog;
    }

    private void Check(int formatVersion)
    {
        IEnumerable<string> identifiers = [Id, .. Bases, .. Faces, .. Options.Keys, .. Options.Values.SelectMany(values => values)];
        string? malformed = identifiers.FirstOrDefault(identifier => !IdentifierPattern().IsMatch(identifier));
        bool repeated = new[] { Bases, Faces }.Concat(Options.Values)
            .Any(list => list.Count == 0 || list.Distinct(StringComparer.Ordinal).Count() != list.Count);
        AvatarValidation validation = AvatarValidator.Validate(DefaultAvatar, this);
        bool canonical = validation.Avatar is { } checkedAvatar
            && checkedAvatar.FaceMix.OrderBy(entry => entry.Key, StringComparer.Ordinal)
                .SequenceEqual(DefaultAvatar.FaceMix.OrderBy(entry => entry.Key, StringComparer.Ordinal));
        if (formatVersion != AvatarRules.FormatVersion || malformed is not null || repeated || MaxMix < 1
            || DefaultAvatar.Catalog != Id || !canonical)
        {
            throw new InvalidOperationException(
                $"Avatar catalog '{Id}' is not valid (identifier: {malformed ?? "ok"}, default avatar: {(canonical ? "ok" : "refused")}). " +
                "Generate it again with tools/avatars/build-avatar-catalog.ps1.");
        }
    }

    private static IReadOnlyList<string> Strings(JsonElement array) => [.. array.EnumerateArray().Select(item => item.GetString()!)];

    [GeneratedRegex("^[a-z0-9]+(-[a-z0-9]+)*\\z", RegexOptions.CultureInvariant)]
    private static partial Regex IdentifierPattern();
}
