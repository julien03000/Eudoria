using System.Globalization;
using System.Text;
using System.Text.Json;

namespace Eudoria.Core.Avatars.Documents;

/// <summary>
/// An avatar as text. <see cref="Parse(ReadOnlyMemory{byte})"/> only checks the shape (the rules are in
/// <see cref="AvatarValidator"/>); <see cref="ToCanonicalJson"/> always writes the same bytes for the
/// same avatar, whatever the order of the keys it was read with.
/// </summary>
internal sealed record AvatarDocument(
    int FormatVersion,
    string Catalog,
    string FaceBase,
    IReadOnlyDictionary<string, decimal> FaceMix,
    IReadOnlyDictionary<string, string> Options)
{
    /// <summary>A share that is a JSON number but does not fit in a decimal (e.g. 1e400): never valid.</summary>
    private const decimal UnreadableShare = -1m;

    private static readonly JsonDocumentOptions StrictJson = new() { MaxDepth = 4, AllowDuplicateProperties = false };

    /// <summary>Null when the text is not exactly an avatar: not JSON, missing, unknown or repeated property, wrong type.</summary>
    public static AvatarDocument? Parse(ReadOnlyMemory<byte> utf8Json)
    {
        try
        {
            using JsonDocument json = JsonDocument.Parse(utf8Json, StrictJson);
            return Parse(json.RootElement);
        }
        catch (JsonException)
        {
            return null; // not JSON, too deep, or a repeated property
        }
        catch (InvalidOperationException)
        {
            return null; // a string that is not valid Unicode (e.g. a lone surrogate)
        }
    }

    public static AvatarDocument? Parse(JsonElement root)
    {
        if (!HasExactly(root, "formatVersion", "catalog", "face", "options")
            || !HasExactly(root.GetProperty("face"), "base", "mix"))
        {
            return null;
        }

        JsonElement version = root.GetProperty("formatVersion");
        JsonElement catalog = root.GetProperty("catalog");
        JsonElement faceBase = root.GetProperty("face").GetProperty("base");
        if (version.ValueKind != JsonValueKind.Number || !version.TryGetInt32(out int formatVersion)
            || catalog.ValueKind != JsonValueKind.String || faceBase.ValueKind != JsonValueKind.String)
        {
            return null;
        }

        Dictionary<string, decimal>? mix = ReadMap(root.GetProperty("face").GetProperty("mix"), JsonValueKind.Number,
            value => value.TryGetDecimal(out decimal share) ? share : UnreadableShare);
        Dictionary<string, string>? options = ReadMap(root.GetProperty("options"), JsonValueKind.String, value => value.GetString()!);
        return mix is null || options is null
            ? null
            : new AvatarDocument(formatVersion, catalog.GetString()!, faceBase.GetString()!, mix, options);
    }

    /// <summary>Properties in the order of the contract, keys sorted, shares without trailing zeros, no white space.</summary>
    public string ToCanonicalJson()
    {
        using MemoryStream buffer = new();
        using (Utf8JsonWriter writer = new(buffer))
        {
            WriteTo(writer);
        }

        return Encoding.UTF8.GetString(buffer.ToArray());
    }

    public void WriteTo(Utf8JsonWriter writer)
    {
        writer.WriteStartObject();
        writer.WriteNumber("formatVersion", FormatVersion);
        writer.WriteString("catalog", Catalog);
        writer.WriteStartObject("face");
        writer.WriteString("base", FaceBase);
        writer.WriteStartObject("mix");
        foreach ((string face, decimal share) in FaceMix.OrderBy(entry => entry.Key, StringComparer.Ordinal))
        {
            writer.WritePropertyName(face);
            writer.WriteRawValue(share.ToString("0.###", CultureInfo.InvariantCulture));
        }

        writer.WriteEndObject();
        writer.WriteEndObject();
        writer.WriteStartObject("options");
        foreach ((string option, string value) in Options.OrderBy(entry => entry.Key, StringComparer.Ordinal))
        {
            writer.WriteString(option, value);
        }

        writer.WriteEndObject();
        writer.WriteEndObject();
    }

    private static bool HasExactly(JsonElement element, params string[] names) =>
        element.ValueKind == JsonValueKind.Object
        && element.EnumerateObject().Count() == names.Length
        && names.All(name => element.TryGetProperty(name, out _));

    private static Dictionary<string, T>? ReadMap<T>(JsonElement element, JsonValueKind valueKind, Func<JsonElement, T> read)
    {
        if (element.ValueKind != JsonValueKind.Object || element.EnumerateObject().Any(property => property.Value.ValueKind != valueKind))
        {
            return null;
        }

        return element.EnumerateObject().ToDictionary(property => property.Name, property => read(property.Value), StringComparer.Ordinal);
    }
}
