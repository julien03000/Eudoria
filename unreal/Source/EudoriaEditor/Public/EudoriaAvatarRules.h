#pragma once

#include "CoreMinimal.h"

class UGroomAsset;

/**
 * Rules on the avatar content (plan 2.3, step 7).
 *
 * Hair (ADR-0009, condition C7): every group of every groom uses the "Angular Springs" solver. "Cosserat Rods", the
 * solver of Epic's afro, explodes in 5.8; unreal/Scripts/retouch_avatar_content.py switches Epic's grooms at every
 * set-up, and this check proves the result (a groom added later with another solver is caught too).
 */
namespace EudoriaAvatarRules
{
	/** One line per hair group whose solver is not "Angular Springs" ("group 1: CosseratRods"); empty = compliant. */
	EUDORIAEDITOR_API TArray<FString> FindGroomSolverViolations(const UGroomAsset& Groom);

	/**
	 * Checks every groom under the project content roots (EudoriaBlueprintRules::GetProjectContentRoots), except the
	 * workshop folders that are never part of the game (EudoriaBlueprintRules::GetWorkshopContentPaths). Returns one
	 * line per problem, prefixed by the asset path; OutGroomCount = grooms checked.
	 */
	EUDORIAEDITOR_API TArray<FString> ScanProjectGrooms(int32& OutGroomCount);
}
