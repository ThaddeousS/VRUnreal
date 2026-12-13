#pragma once

#include "GameFramework/GameModeBase.h"
#include "VRUnrealGameMode.generated.h"

/**
 * Spawns the VR pawn (DefaultPawnClass) when a headset is active, and
 * DesktopPawnClass otherwise, so levels can be tested without a headset.
 * Pass -desktop on the command line to force desktop mode.
 */
UCLASS()
class VRUNREAL_API AVRUnrealGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AVRUnrealGameMode();

	UPROPERTY(EditDefaultsOnly, Category = "Classes")
	TSubclassOf<APawn> DesktopPawnClass;

	virtual UClass* GetDefaultPawnClassForController_Implementation(AController* InController) override;

	static bool IsHeadsetActive();
};
