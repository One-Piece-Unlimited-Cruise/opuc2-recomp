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

    /// <summary>The only supported disc: One Piece Unlimited Cruise Episode 2, PAL.</summary>
    public const string GameId = "RIUPAF";
    public const string GameTitle = "One Piece Unlimited Cruise Episode 2";

    public static string GameExecutableFileName =>
        OperatingSystem.IsWindows() ? GameExecutableBaseName + ".exe" : GameExecutableBaseName;
}
