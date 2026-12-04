#pragma once

#include "Animation/AnimInstance.h"
#include "CoreMinimal.h"

#include "EudoriaTestAnimInstance.generated.h"

/**
 * For the tests of rule R1 only (EudoriaBlueprintRulesTests.cpp): a C++ parent of our modules for throwaway animation
 * Blueprints, with two C++ variables their graphs may read. Hidden from the editor's class pickers; never used in game.
 */
UCLASS(Transient, HideDropdown)
class UEudoriaTestAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, Category = "Test")
	double Speed = 0.0;

	UPROPERTY(BlueprintReadOnly, Category = "Test")
	bool bMoving = false;
};
