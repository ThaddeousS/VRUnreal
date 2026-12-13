#include "VRUnrealGameMode.h"

#include "DesktopTestPawn.h"
#include "Engine/Engine.h"
#include "IXRTrackingSystem.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

AVRUnrealGameMode::AVRUnrealGameMode()
{
	DesktopPawnClass = ADesktopTestPawn::StaticClass();
}

bool AVRUnrealGameMode::IsHeadsetActive()
{
	if (FParse::Param(FCommandLine::Get(), TEXT("desktop")))
	{
		return false;
	}
	return GEngine && GEngine->XRSystem.IsValid() && GEngine->XRSystem->IsHeadTrackingAllowed();
}

UClass* AVRUnrealGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
	if (!IsHeadsetActive() && DesktopPawnClass)
	{
		UE_LOG(LogGameMode, Log, TEXT("No headset active: spawning desktop test pawn %s"), *DesktopPawnClass->GetName());
		return DesktopPawnClass;
	}
	return Super::GetDefaultPawnClassForController_Implementation(InController);
}
