#pragma once

#include "GameFramework/HUD.h"
#include "DesktopTestHUD.generated.h"

/** Crosshair and control hints for ADesktopTestPawn. */
UCLASS()
class VRUNREAL_API ADesktopTestHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};
