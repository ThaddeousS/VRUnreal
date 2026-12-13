#include "DesktopTestPawn.h"

#include "Camera/CameraComponent.h"
#include "DesktopTestHUD.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"

ADesktopTestPawn::ADesktopTestPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(35.f, 90.f);
	GetCharacterMovement()->MaxWalkSpeed = 350.f;
	bUseControllerRotationYaw = true;

	// Eye height of about 1.65 m, like a standing VR player.
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.f, 0.f, 75.f));
	Camera->bUsePawnControlRotation = true;

	PhysicsHandle = CreateDefaultSubobject<UPhysicsHandleComponent>(TEXT("PhysicsHandle"));
}

UInputAction* ADesktopTestPawn::MakeAction(const TCHAR* Name, bool bAxis2D)
{
	UInputAction* Action = NewObject<UInputAction>(this, Name);
	Action->ValueType = bAxis2D ? EInputActionValueType::Axis2D : EInputActionValueType::Boolean;
	return Action;
}

void ADesktopTestPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// Actions are built in code so this pawn needs no input assets.
	MoveAction = MakeAction(TEXT("IA_Desktop_Move"), true);
	LookAction = MakeAction(TEXT("IA_Desktop_Look"), true);
	JumpAction = MakeAction(TEXT("IA_Desktop_Jump"), false);
	GrabAction = MakeAction(TEXT("IA_Desktop_Grab"), false);
	ThrowAction = MakeAction(TEXT("IA_Desktop_Throw"), false);

	MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Desktop"));
	auto MapMove = [this](const FKey& Key, bool bForwardAxis, bool bNegate)
	{
		FEnhancedActionKeyMapping& Mapping = MappingContext->MapKey(MoveAction, Key);
		if (bForwardAxis)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(MappingContext));
		}
		if (bNegate)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(MappingContext));
		}
	};
	MapMove(EKeys::W, true, false);
	MapMove(EKeys::S, true, true);
	MapMove(EKeys::D, false, false);
	MapMove(EKeys::A, false, true);
	MappingContext->MapKey(LookAction, EKeys::Mouse2D);
	MappingContext->MapKey(JumpAction, EKeys::SpaceBar);
	MappingContext->MapKey(GrabAction, EKeys::LeftMouseButton);
	MappingContext->MapKey(ThrowAction, EKeys::RightMouseButton);

	if (UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ADesktopTestPawn::Move);
		Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &ADesktopTestPawn::Look);
		Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		Input->BindAction(GrabAction, ETriggerEvent::Started, this, &ADesktopTestPawn::Grab);
		Input->BindAction(GrabAction, ETriggerEvent::Completed, this, &ADesktopTestPawn::Release);
		Input->BindAction(ThrowAction, ETriggerEvent::Started, this, &ADesktopTestPawn::Throw);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("DesktopTestPawn needs Enhanced Input (Project Settings > Input > Default Input Component Class)."));
	}
	NotifyControllerChanged();
}

void ADesktopTestPawn::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->IsLocalController())
	{
		return;
	}
	if (!Cast<ADesktopTestHUD>(PC->GetHUD()))
	{
		PC->ClientSetHUD(ADesktopTestHUD::StaticClass());
	}
	if (!MappingContext)
	{
		return;
	}
	if (auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
	{
		// Priority above the VR template's contexts, in case any are active.
		Subsystem->AddMappingContext(MappingContext, 10);
	}
}

void ADesktopTestPawn::Move(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	const FRotator Yaw(0.f, GetControlRotation().Yaw, 0.f);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), Axis.Y);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Axis.X);
}

void ADesktopTestPawn::Look(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(-Axis.Y);
}

void ADesktopTestPawn::Grab()
{
	const FVector Start = Camera->GetComponentLocation();
	const FVector End = Start + Camera->GetForwardVector() * ReachDistance;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DesktopGrab), false, this);
	FHitResult Hit;
	if (!GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		return;
	}

	UPrimitiveComponent* Target = Hit.GetComponent();
	if (!Target || Target->Mobility != EComponentMobility::Movable)
	{
		return;
	}
	// The template's grabbables only simulate physics once dropped, so turn it on.
	if (!Target->IsSimulatingPhysics())
	{
		if (Target->GetCollisionProfileName() != TEXT("PhysicsActor"))
		{
			return;
		}
		Target->SetSimulatePhysics(true);
	}
	if (Target->GetMass() > MaxGrabMass)
	{
		return;
	}

	HoldDistance = FMath::Max(Hit.Distance, 80.f);
	PhysicsHandle->GrabComponentAtLocationWithRotation(Target, NAME_None, Hit.ImpactPoint, Target->GetComponentRotation());
	UE_LOG(LogTemp, Log, TEXT("DesktopTestPawn: picked up %s"), *GetNameSafe(Target->GetOwner()));
}

void ADesktopTestPawn::Release()
{
	PhysicsHandle->ReleaseComponent();
}

void ADesktopTestPawn::Throw()
{
	if (UPrimitiveComponent* Held = PhysicsHandle->GetGrabbedComponent())
	{
		PhysicsHandle->ReleaseComponent();
		Held->SetPhysicsLinearVelocity(Camera->GetForwardVector() * ThrowSpeed);
	}
}

void ADesktopTestPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (PhysicsHandle->GetGrabbedComponent())
	{
		const FVector Target = Camera->GetComponentLocation() + Camera->GetForwardVector() * HoldDistance;
		PhysicsHandle->SetTargetLocationAndRotation(Target, PhysicsHandle->GetGrabbedComponent()->GetComponentRotation());
	}
}
