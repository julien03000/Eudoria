using Eudoria.Core.Avatars.Catalogs;
using Eudoria.Core.Avatars.Http;

namespace Eudoria.Core.Avatars.Documents;

/// <summary>An avatar in canonical form, or every rule it breaks.</summary>
internal sealed record AvatarValidation(AvatarDocument? Avatar, IReadOnlyList<FieldError> Errors);

/// <summary>Checks an avatar against a catalog and puts it in canonical form (the server has the last word).</summary>
internal static class AvatarValidator
{
    public static AvatarValidation Validate(AvatarDocument avatar, AvatarCatalogDefinition catalog)
    {
        List<FieldError> errors = [];
        if (avatar.FormatVersion != AvatarRules.FormatVersion)
        {
            errors.Add(new(AvatarRules.Fields.FormatVersion, AvatarRules.ErrorCodes.FormatVersionUnsupported));
        }

        Dictionary<string, decimal> mix = CheckFace(avatar, catalog, errors);
        CheckOptions(avatar, catalog, errors);
        return errors.Count > 0
            ? new AvatarValidation(null, [.. errors.Distinct()])
            : new AvatarValidation(avatar with { FaceMix = mix }, []);
    }

    private static Dictionary<string, decimal> CheckFace(AvatarDocument avatar, AvatarCatalogDefinition catalog, List<FieldError> errors)
    {
        if (!catalog.Bases.Contains(avatar.FaceBase))
        {
            errors.Add(new(AvatarRules.Fields.FaceBase, AvatarRules.ErrorCodes.FaceBaseUnknown));
        }

        Dictionary<string, decimal> rounded = new(StringComparer.Ordinal);
        decimal total = 0;
        foreach ((string face, decimal share) in avatar.FaceMix)
        {
            if (!catalog.Faces.Contains(face) || face == avatar.FaceBase)
            {
                errors.Add(new(AvatarRules.Fields.FaceMix, AvatarRules.ErrorCodes.FaceUnknown));
            }

            if (share is < 0 or > 1)
            {
                errors.Add(new(AvatarRules.Fields.FaceMix, AvatarRules.ErrorCodes.FaceShareInvalid));
                continue;
            }

            total += share;
            decimal kept = Math.Round(share, AvatarRules.ShareDecimals, MidpointRounding.AwayFromZero);
            if (kept > 0)
            {
                rounded.Add(face, kept);
            }
        }

        if (total > 1 + AvatarRules.TotalTolerance)
        {
            errors.Add(new(AvatarRules.Fields.FaceMix, AvatarRules.ErrorCodes.FaceTotalExceeded));
        }

        if (rounded.Count > catalog.MaxMix)
        {
            errors.Add(new(AvatarRules.Fields.FaceMix, AvatarRules.ErrorCodes.FaceTooMany));
        }

        // Rounding may add a few thousandths: taken back from the largest share, so that the total is at most 1.
        decimal excess = rounded.Values.Sum() - 1;
        if (errors.Count == 0 && excess > 0)
        {
            string largest = rounded.OrderByDescending(entry => entry.Value).ThenBy(entry => entry.Key, StringComparer.Ordinal).First().Key;
            rounded[largest] -= excess;
        }

        return rounded;
    }

    private static void CheckOptions(AvatarDocument avatar, AvatarCatalogDefinition catalog, List<FieldError> errors)
    {
        foreach ((string option, string value) in avatar.Options)
        {
            if (!catalog.Options.TryGetValue(option, out IReadOnlyList<string>? allowed))
            {
                errors.Add(new(AvatarRules.Fields.Options, AvatarRules.ErrorCodes.OptionUnknown));
            }
            else if (!allowed.Contains(value))
            {
                errors.Add(new(AvatarRules.Fields.Options, AvatarRules.ErrorCodes.OptionValueUnknown));
            }
        }

        if (catalog.Options.Keys.Any(option => !avatar.Options.ContainsKey(option)))
        {
            errors.Add(new(AvatarRules.Fields.Options, AvatarRules.ErrorCodes.OptionMissing));
        }
    }
}
