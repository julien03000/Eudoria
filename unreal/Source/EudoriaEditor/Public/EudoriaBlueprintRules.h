#pragma once

#include "CoreMinimal.h"

class UBlueprint;

/**
 * ADR-0003 rule: Blueprints only assign assets and settings to C++ classes; their graphs hold NO logic.
 *
 * A graph node counts as logic unless it is one of the nodes Unreal places on its own and that do nothing:
 * the disabled "ghost" events of a new Blueprint (BeginPlay, Tick...), function entry/result nodes, macro
 * tunnels, and comments. (Python cannot do this check: graph nodes are protected from scripts; see plan 1.5, § 14.)
 *
 * ADR-0010, rule R1, for animation:
 *  - Epic's animation Blueprints and Control Rigs needed by the MetaHumans are accepted untouched, listed by name with
 *    the SHA-1 of their .uasset file in unreal/Config/EudoriaBlueprintWhitelist.txt. A listed asset that changed or
 *    disappeared is an error.
 *  - Our own animation Blueprints: parent class = a C++ class of our modules; event graph empty; the animation graph
 *    only assembles poses with nodes of a closed list; a transition reads one C++ variable and compares it at most once.
 *  - Control Rigs that are not on the list are refused (none written by us for now).
 */
namespace EudoriaBlueprintRules
{
	/** One accepted Epic asset: long package name and SHA-1 (lowercase hex) of its .uasset file. */
	struct FWhitelistEntry
	{
		FString PackageName;
		FString Sha1;
	};

	/** One line per logic node found in the Blueprint ("Graph: node title [node class]"); empty = compliant. */
	EUDORIAEDITOR_API TArray<FString> FindLogic(const UBlueprint& Blueprint);

	/**
	 * Every breach of ADR-0003 / ADR-0010 in this Blueprint; empty = compliant. A Blueprint whose package is on the
	 * whitelist with the right SHA-1 is accepted as it is; otherwise animation Blueprints get rule R1, Control Rigs
	 * are refused, and other Blueprints get FindLogic.
	 */
	EUDORIAEDITOR_API TArray<FString> FindViolations(const UBlueprint& Blueprint, const TArray<FWhitelistEntry>& Whitelist);

	/** Path of the whitelist file (unreal/Config/EudoriaBlueprintWhitelist.txt). */
	EUDORIAEDITOR_API FString GetWhitelistPath();

	/** Reads a whitelist file: "<sha1> <package>" per line, '#' starts a comment. Format errors go to OutErrors. */
	EUDORIAEDITOR_API TArray<FWhitelistEntry> LoadWhitelist(const FString& FilePath, TArray<FString>& OutErrors);

	/** SHA-1 (lowercase hex) of the package's .uasset file on disk; empty if there is no such file. */
	EUDORIAEDITOR_API FString ComputePackageSha1(const FString& PackageName);

	/** One line per listed asset that is missing on disk or whose SHA-1 changed; empty = the whitelist holds. */
	EUDORIAEDITOR_API TArray<FString> CheckWhitelist(const TArray<FWhitelistEntry>& Whitelist);

	/** Content roots of the project: /Game and every project plugin that has content. */
	EUDORIAEDITOR_API TArray<FName> GetProjectContentRoots();

	/**
	 * Workshop folders: content made on this PC by our editor scripts, git-ignored and never referenced by the game
	 * (/Game/AvatarFaces: the faces made with MetaHuman Creator, whose build copies Epic's Control Rigs and animation
	 * Blueprints there). The project scans skip them; what the game takes from them is checked where it lands.
	 */
	EUDORIAEDITOR_API const TArray<FString>& GetWorkshopContentPaths();

	/** True if the package (long name) is inside a workshop folder. */
	EUDORIAEDITOR_API bool IsWorkshopContent(const FString& PackageName);

	/**
	 * Checks the whitelist, then every Blueprint (widget and animation Blueprints, Control Rigs included) and every
	 * new-style Control Rig asset under the project content roots
	 * (workshop folders excepted). Returns one line per problem, prefixed by the
	 * asset path; OutBlueprintCount = Blueprints and Control Rig assets checked.
	 */
	EUDORIAEDITOR_API TArray<FString> ScanProjectBlueprints(int32& OutBlueprintCount);
}
