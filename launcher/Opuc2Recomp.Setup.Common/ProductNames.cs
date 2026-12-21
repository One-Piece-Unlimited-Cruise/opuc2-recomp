namespace Opuc2Recomp.Setup.Common;

/// <summary>
/// The names every setup host, script, and the runtime agree on. The file-system name is the runtime's
/// <c>kApplicationDirectoryName</c> (runtime/include/runtime_config.h): it names the per-user data directory,
/// so the two must never drift apart.
/// </summary>
public static class ProductNames
{
    public const string DisplayName = "One Piece: Unlimited Recompilation Episode 2";
    public const string FileSystemName = "One Piece Unlimited Recompilation Episode 2";

    /// <summary>
    /// The per-user folder every One Piece Unlimited Recompilation episode shares for its managed NAND (the runtime's
    /// <c>kSharedDataDirectoryName</c>), so one game finds the other's save. Config.toml stays in <see cref="FileSystemName"/>.
    /// </summary>
    public const string SharedFileSystemName = "One Piece Unlimited Recompilation";
    public const string TechnicalId = "opuc2-recomp";

    /// <summary>The translated game executable without extension (CMake target <c>opuc2_recomp</c>).</summary>
    public const string GameExecutableBaseName = "opuc2-recomp";

    public const string SetupBaseName = "opuc2-recomp-setup";

    /// <summary>
    /// The supported discs of One Piece Unlimited Cruise Episode 2, one per projects/*/recomp.yml (Test-PinnedFacts.ps1):
    /// PAL (the canonical release the runtime names its guest addresses by) and NTSC-J.
    /// </summary>
    public static readonly IReadOnlyList<string> SupportedGameIds = ["RIUPAF", "RIUJAF"];

    /// <summary>The supported discs for messages. NTSC-J has two disc revisions (0 and 1), one project each.</summary>
    public const string SupportedReleasesText = "PAL RIUPAF or NTSC-J RIUJAF, revision 0 or 1";

    /// <summary>
    /// A release as messages name it: the region and game id, plus the disc revision when it is not 0
    /// ("NTSC-J (RIUJAF revision 1)"). <paramref name="region"/> is the region name of the game id.
    /// </summary>
    public static string DescribeRelease(string region, string gameId, int discRevision) =>
        discRevision == 0 ? $"{region} ({gameId})" : $"{region} ({gameId} revision {discRevision})";

    /// <summary>The disc of an installation whose state predates the recorded game id (only PAL existed then).</summary>
    public const string LegacyGameId = "RIUPAF";

    public static bool IsSupportedGameId(string gameId) => SupportedGameIds.Contains(gameId, StringComparer.Ordinal);

    /// <summary>The NTSC-J release (game id region letter J): Japanese text only.</summary>
    public static bool IsJapaneseRelease(string? gameId) => gameId is { Length: >= 4 } && gameId[3] == 'J';

    public const string GameTitle = "One Piece Unlimited Cruise Episode 2";

    public static string GameExecutableFileName =>
        OperatingSystem.IsWindows() ? GameExecutableBaseName + ".exe" : GameExecutableBaseName;
}
