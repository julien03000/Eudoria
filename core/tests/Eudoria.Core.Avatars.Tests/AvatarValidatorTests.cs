using System.Text;
using Eudoria.Core.Avatars.Catalogs;
using Eudoria.Core.Avatars.Documents;

namespace Eudoria.Core.Avatars.Tests;

/// <summary>Every rule of an avatar, and its canonical form.</summary>
public sealed class AvatarValidatorTests
{
    private static readonly AvatarCatalogDefinition Catalog = AvatarCatalogs.LoadEmbedded().Current;

    private const string Canonical =
        """{"formatVersion":1,"catalog":"eudoria-avatar-1","face":{"base":"ada","mix":{"kelvin":0.3,"vivian":0.25}},"options":{"hair":"afro","shirt":"on","shoes":"on","trousers":"on"}}""";

    [Fact]
    public void ACanonicalAvatar_IsKeptByteForByte() =>
        Assert.Equal(Canonical, Validate(Canonical).Avatar!.ToCanonicalJson());

    [Fact]
    public void KeyOrderSpacesAndTrailingZeros_DoNotChangeTheCanonicalForm()
    {
        const string shuffled = """
            { "options": { "trousers": "on", "shoes": "on", "hair": "afro", "shirt": "on" },
              "face": { "mix": { "vivian": 0.2500, "kelvin": 3e-1, "lorenzo": 0.0 }, "base": "ada" },
              "catalog": "eudoria-avatar-1", "formatVersion": 1 }
            """;

        Assert.Equal(Canonical, Validate(shuffled).Avatar!.ToCanonicalJson());
    }

    [Theory]
    [InlineData("\"kelvin\":0.071428574621677399", "\"kelvin\":0.071")] // a float written by the prototype (P4)
    [InlineData("\"kelvin\":0.0715", "\"kelvin\":0.072")] // half away from zero
    [InlineData("\"kelvin\":0.0005", "\"kelvin\":0.001")]
    [InlineData("\"kelvin\":0.00049", "")] // rounded to nothing: dropped
    [InlineData("\"kelvin\":1e-28", "")]
    [InlineData("\"kelvin\":0", "")]
    [InlineData("\"kelvin\":-0", "")]
    [InlineData("\"kelvin\":1", "\"kelvin\":1")]
    [InlineData("\"kelvin\":1.0", "\"kelvin\":1")]
    [InlineData("\"kelvin\":1.00", "\"kelvin\":1")]
    [InlineData("\"kelvin\":0.3335,\"lorenzo\":0.3335,\"vivian\":0.333", "\"kelvin\":0.333,\"lorenzo\":0.334,\"vivian\":0.333")] // 1.001 -> 1
    [InlineData("\"kelvin\":0.2,\"lorenzo\":0.5996,\"vivian\":0.2005", "\"kelvin\":0.2,\"lorenzo\":0.599,\"vivian\":0.201")] // taken from the largest
    [InlineData("\"kelvin\":0.5,\"vivian\":0.5005", "\"kelvin\":0.5,\"vivian\":0.5")] // exactly the tolerance
    public void Shares_AreRoundedAndNeverExceedOne(string mix, string expected)
    {
        AvatarDocument? avatar = Validate(WithMix(mix)).Avatar;

        Assert.NotNull(avatar);
        Assert.Contains("\"mix\":{" + expected + "}", avatar.ToCanonicalJson(), StringComparison.Ordinal);
        Assert.True(avatar.FaceMix.Values.Sum() <= 1);
    }

    [Theory]
    [InlineData("\"kelvin\":0.3335,\"lorenzo\":0.3335,\"vivian\":0.333")]
    [InlineData("\"kelvin\":0.2,\"lorenzo\":0.5996,\"vivian\":0.2005")]
    [InlineData("\"kelvin\":0.071428574621677399,\"lorenzo\":0.5")]
    public void ACanonicalForm_IsItsOwnCanonicalForm(string mix)
    {
        string once = Validate(WithMix(mix)).Avatar!.ToCanonicalJson();

        Assert.Equal(once, Validate(once).Avatar!.ToCanonicalJson());
    }

    [Theory]
    [InlineData("\"kelvin\":-0.001", "face_share_invalid")]
    [InlineData("\"kelvin\":1.001", "face_share_invalid")]
    [InlineData("\"kelvin\":1e400", "face_share_invalid")]
    [InlineData("\"kelvin\":0.5,\"vivian\":0.5006", "face_total_exceeded")] // just over the tolerance
    [InlineData("\"kelvin\":0.8,\"vivian\":0.7", "face_total_exceeded")]
    [InlineData("\"nobody\":0.1", "face_unknown")]
    [InlineData("\"Kelvin\":0.1", "face_unknown")] // case matters
    [InlineData("\"ada\":0.1", "face_unknown")] // the base cannot be mixed with itself
    [InlineData("\"nobody\":0", "face_unknown")] // even for nothing
    public void AWrongMix_IsRefused(string mix, string code) =>
        AssertErrors(Validate(WithMix(mix)), ("face.mix", code));

    [Fact]
    public void MoreFacesThanTheCatalogAllows_AreRefused_ZeroSharesNotCounted()
    {
        AvatarCatalogDefinition small = CatalogWithMaxMix(2);

        AssertErrors(Validate(WithMix("\"kelvin\":0.1,\"lorenzo\":0.1,\"vivian\":0.1"), small), ("face.mix", "face_too_many"));
        Assert.NotNull(Validate(WithMix("\"kelvin\":0.1,\"lorenzo\":0.1,\"vivian\":0"), small).Avatar);
    }

    [Fact]
    public void ABaseThatIsAlsoAFace_MayBeMixedIntoAnotherBase_ButNotIntoItself()
    {
        AvatarCatalogDefinition shared = AvatarCatalogDefinition.Load(Encoding.UTF8.GetBytes(
            Encoding.UTF8.GetString(Catalog.Json)
                .Replace("\"bases\": [\"ada\"]", "\"bases\": [\"ada\", \"kelvin\"]", StringComparison.Ordinal)));

        Assert.NotNull(Validate(WithMix("\"kelvin\":0.1"), shared).Avatar);
        AssertErrors(
            Validate(WithMix("\"kelvin\":0.1").Replace("\"base\":\"ada\"", "\"base\":\"kelvin\"", StringComparison.Ordinal), shared),
            ("face.mix", "face_unknown"));
    }

    [Fact]
    public void EveryFaceOfTheCatalog_MayBeUsed() =>
        Assert.NotNull(Validate(WithMix("\"kelvin\":0.1,\"lorenzo\":0.1,\"vivian\":0.1")).Avatar);

    [Theory]
    [InlineData("\"formatVersion\":1", "\"formatVersion\":2", "formatVersion", "format_version_unsupported")]
    [InlineData("\"formatVersion\":1", "\"formatVersion\":0", "formatVersion", "format_version_unsupported")]
    [InlineData("\"base\":\"ada\"", "\"base\":\"kelvin2\"", "face.base", "face_base_unknown")]
    [InlineData("\"hair\":\"afro\"", "\"hair\":\"mohawk\"", "options", "option_value_unknown")]
    [InlineData("\"hair\":\"afro\"", "\"hair\":\"Afro\"", "options", "option_value_unknown")]
    [InlineData("\"hair\":\"afro\",", "", "options", "option_missing")]
    [InlineData("\"hair\":\"afro\",", "\"hair\":\"afro\",\"wings\":\"on\",", "options", "option_unknown")]
    public void ABrokenRule_IsNamed(string replaced, string by, string field, string code) =>
        AssertErrors(Validate(Canonical.Replace(replaced, by, StringComparison.Ordinal)), (field, code));

    [Fact]
    public void EveryBrokenRule_IsListedOnce()
    {
        string json = Canonical
            .Replace("\"formatVersion\":1", "\"formatVersion\":9", StringComparison.Ordinal)
            .Replace("\"kelvin\":0.3", "\"x\":0.3,\"y\":0.3", StringComparison.Ordinal)
            .Replace("\"hair\":\"afro\"", "\"hat\":\"on\"", StringComparison.Ordinal);

        AssertErrors(Validate(json),
            ("formatVersion", "format_version_unsupported"), ("face.mix", "face_unknown"),
            ("options", "option_unknown"), ("options", "option_missing"));
    }

    [Theory]
    [InlineData("")]
    [InlineData("not json")]
    [InlineData("[]")]
    [InlineData("null")]
    [InlineData("{}")]
    [InlineData("""{"formatVersion":1,"catalog":"c","face":{"base":"a","mix":{}},"options":{},"extra":1}""")]
    [InlineData("""{"formatVersion":1,"catalog":"c","face":{"base":"a","mix":{},"extra":1},"options":{}}""")]
    [InlineData("""{"formatVersion":1,"catalog":"c","face":{"base":"a"},"options":{}}""")]
    [InlineData("""{"formatVersion":1,"catalog":"c","options":{}}""")]
    [InlineData("""{"formatVersion":1,"catalog":"c","face":[],"options":{}}""")]
    [InlineData("""{"formatVersion":"1","catalog":"c","face":{"base":"a","mix":{}},"options":{}}""")]
    [InlineData("""{"formatVersion":1.5,"catalog":"c","face":{"base":"a","mix":{}},"options":{}}""")]
    [InlineData("""{"formatVersion":1,"catalog":null,"face":{"base":"a","mix":{}},"options":{}}""")]
    [InlineData("""{"formatVersion":1,"catalog":"c","face":{"base":1,"mix":{}},"options":{}}""")]
    [InlineData("""{"formatVersion":1,"catalog":"c","face":{"base":"a","mix":{"k":"0.3"}},"options":{}}""")]
    [InlineData("""{"formatVersion":1,"catalog":"c","face":{"base":"a","mix":[]},"options":{}}""")]
    [InlineData("""{"formatVersion":1,"catalog":"c","face":{"base":"a","mix":{}},"options":{"hair":true}}""")]
    [InlineData("""{"formatVersion":1,"catalog":"c","face":{"base":"a","mix":{}},"options":{"hair":"a","hair":"b"}}""")] // repeated
    [InlineData("""{"formatVersion":1,"formatVersion":1,"catalog":"c","face":{"base":"a","mix":{}},"options":{}}""")]
    [InlineData("""{"formatVersion":1,"catalog":"c","face":{"base":"a","mix":{}},"options":{"hair":"\ud800"}}""")] // lone surrogate
    [InlineData("""{"formatVersion":1,"catalog":"c","face":{"base":"a","mix":{}},"options":{}} trailing""")]
    public void ATextThatIsNotExactlyAnAvatar_IsNotRead(string json) =>
        Assert.Null(AvatarDocument.Parse(Encoding.UTF8.GetBytes(json)));

    internal static AvatarCatalogDefinition CatalogWithMaxMix(int maxMix) =>
        AvatarCatalogDefinition.Load(Encoding.UTF8.GetBytes(
            Encoding.UTF8.GetString(Catalog.Json).Replace("\"maxMix\": 3", $"\"maxMix\": {maxMix}", StringComparison.Ordinal)));

    private static string WithMix(string mix) => Canonical.Replace("\"kelvin\":0.3,\"vivian\":0.25", mix, StringComparison.Ordinal);

    private static AvatarValidation Validate(string json, AvatarCatalogDefinition? catalog = null)
    {
        AvatarDocument? avatar = AvatarDocument.Parse(Encoding.UTF8.GetBytes(json));
        Assert.NotNull(avatar);
        return AvatarValidator.Validate(avatar, catalog ?? Catalog);
    }

    private static void AssertErrors(AvatarValidation validation, params (string Field, string Code)[] expected)
    {
        Assert.Null(validation.Avatar);
        Assert.Equal(expected, validation.Errors.Select(error => (error.Field, error.Code)));
    }
}
