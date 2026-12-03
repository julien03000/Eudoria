namespace Eudoria.Core.Avatars.Documents;

/// <summary>Limits and error codes of avatars (contract: shared/api/core-v1.yaml, tag "avatars").</summary>
internal static class AvatarRules
{
    public const int FormatVersion = 1;

    /// <summary>Far above the largest valid avatar.</summary>
    public const int MaxBodyBytes = 4 * 1024;

    /// <summary>Decimals kept in a face share.</summary>
    public const int ShareDecimals = 3;

    /// <summary>Tolerated excess of the total before rounding (floating-point clients).</summary>
    public const decimal TotalTolerance = 0.0005m;

    public static class Fields
    {
        public const string Body = "body";
        public const string Request = "request";
        public const string FormatVersion = "formatVersion";
        public const string Catalog = "catalog";
        public const string CatalogId = "catalogId";
        public const string FaceBase = "face.base";
        public const string FaceMix = "face.mix";
        public const string Options = "options";
    }

    public static class ErrorCodes
    {
        public const string BodyInvalid = "body_invalid";
        public const string TooManyAttempts = "too_many_attempts";
        public const string FormatVersionUnsupported = "format_version_unsupported";
        public const string CatalogUnknown = "catalog_unknown";
        public const string CatalogObsolete = "catalog_obsolete";
        public const string FaceBaseUnknown = "face_base_unknown";
        public const string FaceUnknown = "face_unknown";
        public const string FaceShareInvalid = "face_share_invalid";
        public const string FaceTooMany = "face_too_many";
        public const string FaceTotalExceeded = "face_total_exceeded";
        public const string OptionUnknown = "option_unknown";
        public const string OptionValueUnknown = "option_value_unknown";
        public const string OptionMissing = "option_missing";
    }
}
