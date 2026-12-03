using System.Text;
using System.Text.Json;
using Eudoria.Core.Avatars.Catalogs;

namespace Eudoria.Core.Avatars.Tests;

/// <summary>The published catalog, and the checks that make the core refuse an unsound one.</summary>
public sealed class AvatarCatalogTests
{
    private static readonly AvatarCatalogs Catalogs = AvatarCatalogs.LoadEmbedded();

    private static readonly string CurrentJson = Encoding.UTF8.GetString(Catalogs.Current.Json);

    [Fact]
    public void TheCurrentCatalog_MatchesItsSource()
    {
        using JsonDocument source = JsonDocument.Parse(File.ReadAllBytes(Path.Combine(AppContext.BaseDirectory, "avatar-catalog-source.json")));
        JsonElement root = source.RootElement;
        AvatarCatalogDefinition catalog = Catalogs.Current;

        Assert.Equal(root.GetProperty("id").GetString(), catalog.Id);
        Assert.Equal(Ids(root.GetProperty("face").GetProperty("bases")), catalog.Bases);
        Assert.Equal(Ids(root.GetProperty("face").GetProperty("faces")), catalog.Faces);
        Assert.Equal(root.GetProperty("face").GetProperty("maxMix").GetInt32(), catalog.MaxMix);
        JsonElement[] options = [.. root.GetProperty("options").EnumerateArray()];
        Assert.Equal(options.Select(Id).Order(StringComparer.Ordinal), catalog.Options.Keys.Order(StringComparer.Ordinal));
        foreach (JsonElement option in options)
        {
            Assert.Equal(Ids(option.GetProperty("values")), catalog.Options[Id(option)]);
            Assert.Equal(option.GetProperty("default").GetString(), catalog.DefaultAvatar.Options[Id(option)]);
        }
    }

    [Fact]
    public void TheDefaultAvatar_IsTheBaseFaceAlone()
    {
        Assert.Equal(Catalogs.Current.Bases[0], Catalogs.Current.DefaultAvatar.FaceBase);
        Assert.Empty(Catalogs.Current.DefaultAvatar.FaceMix);
        Assert.Equal("eudoria-avatar-1", Catalogs.Current.DefaultAvatar.Catalog);
    }

    [Fact]
    public void CatalogsAreFoundByExactIdentifier()
    {
        Assert.Same(Catalogs.Current, Catalogs.Find("eudoria-avatar-1"));
        Assert.Null(Catalogs.Find("Eudoria-avatar-1"));
        Assert.Null(Catalogs.Find("eudoria-avatar-2"));
    }

    [Theory]
    [InlineData("\"formatVersion\": 1", "\"formatVersion\": 2")] // unknown format
    [InlineData("\"maxMix\": 3", "\"maxMix\": 0")]
    [InlineData("[\"ada\"]", "[]")] // no base
    [InlineData("[\"ada\"]", "[\"ada\", \"ada\"]")] // repeated
    [InlineData("\"kelvin\"", "\"Kelvin\"")] // not lower case
    [InlineData("\"kelvin\"", "\"kel vin\"")]
    [InlineData("\"kelvin\"", "\"kelvin\\n\"")]
    [InlineData("[\"afro\", \"cornrows\"]", "[\"afro\", \"afro\"]")]
    [InlineData("[\"afro\", \"cornrows\"]", "[\"afro\"]")] // the default avatar uses a value that no longer exists
    [InlineData("\"mix\": {}", "\"mix\": { \"kelvin\": 0.1234 }")] // default avatar not canonical
    [InlineData("\"mix\": {}", "\"mix\": { \"nobody\": 0.1 }")]
    [InlineData("\"catalog\": \"eudoria-avatar-1\"", "\"catalog\": \"another\"")]
    [InlineData("\"mix\": {}", "\"mix\": []")] // default avatar unreadable
    public void AnUnsoundCatalog_IsRefused(string replaced, string by)
    {
        string json = ReplaceFirst(CurrentJson, replaced, by);

        Assert.Throws<InvalidOperationException>(() => AvatarCatalogDefinition.Load(Encoding.UTF8.GetBytes(json)));
    }

    [Fact]
    public void TheCurrentCatalogMustExist() =>
        Assert.Throws<KeyNotFoundException>(() => new AvatarCatalogs([Catalogs.Current], "no-such-catalog"));

    private static string ReplaceFirst(string text, string replaced, string by)
    {
        int index = text.IndexOf(replaced, StringComparison.Ordinal);
        Assert.True(index >= 0, $"'{replaced}' is not in the catalog.");
        return string.Concat(text.AsSpan(0, index), by, text.AsSpan(index + replaced.Length));
    }

    private static string Id(JsonElement element) => element.GetProperty("id").GetString()!;

    private static IEnumerable<string> Ids(JsonElement array) => array.EnumerateArray().Select(Id).Order(StringComparer.Ordinal);
}
