#pragma once

#include "GameFramework/Character.h"
#include "DesktopTestPawn.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UPhysicsHandleComponent;
struct FInputActionValue;

/**
 * Keyboard and mouse stand-in for the VR pawn: WASD to walk, mouse to look,
 * Space to jump, hold left mouse to carry a physics object, right mouse to throw it.
 */
UCLASS()
class VRUNREAL_API ADesktopTestPawn : public ACharacter
{
	GENERATED_BODY()

public:
	ADesktopTestPawn();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void NotifyControllerChanged() override;

	/** How far away an object can be picked up, in cm. */
	UPROPERTY(EditAnywhere, Category = "Grab")
	float ReachDistance = 300.f;

	/** Objects heavier than this (kg) can't be picked up. */
	UPROPERTY(EditAnywhere, Category = "Grab")
	float MaxGrabMass = 50.f;

	UPROPERTY(EditAnywhere, Category = "Grab")
	float ThrowSpeed = 900.f;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPhysicsHandleComponent> PhysicsHandle;

private:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void Grab();
	void Release();
	void Throw();

	UInputAction* MakeAction(const TCHAR* Name, bool bAxis2D);

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> MappingContext;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> JumpAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> GrabAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ThrowAction;

	float HoldDistance = 0.f;
};
