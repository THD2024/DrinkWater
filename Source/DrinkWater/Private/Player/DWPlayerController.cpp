// Tian Handong


#include "Player/DWPlayerController.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"


ADWPlayerController::ADWPlayerController()
{
	
}

void ADWPlayerController::BeginPlay()
{
	Super::BeginPlay();
	bIsCouching = false;
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	check(Subsystem);
	Subsystem->AddMappingContext(DWContext,0);
	if (PlayerCameraManager)
	{
		PlayerCameraManager->ViewPitchMax = 35.f;
		PlayerCameraManager->ViewPitchMin = -80.f;
	}
}

void ADWPlayerController::AcknowledgePossession(class APawn* P)
{
	Super::AcknowledgePossession(P);
}

void ADWPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	if (UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(InputComponent))
	{
		EnhancedInputComponent->BindAction(Crouch,ETriggerEvent::Started,this,&ADWPlayerController::HandleCrouch);
		EnhancedInputComponent->BindAction(Run,ETriggerEvent::Triggered,this,&ADWPlayerController::HandleSlow);
		EnhancedInputComponent->BindAction(Run,ETriggerEvent::Completed,this,&ADWPlayerController::HandleStopSlow);
		EnhancedInputComponent->BindAction(InterAct,ETriggerEvent::Started,this,&ADWPlayerController::HandleInterAct);
		EnhancedInputComponent->BindAction(OpenBag,ETriggerEvent::Started,this,&ADWPlayerController::HandleOpenBag);
	}
}


void ADWPlayerController::HandleCrouch(const FInputActionValue& Value)
{
	if (GetCharacter())
	{
		if (bIsCouching)
		{
			GetCharacter()->UnCrouch();
		}
		else
		{
			GetCharacter()->Crouch();//内置蹲着
		}
	}
}

void ADWPlayerController::HandleSlow(const FInputActionValue& Value)
{
	if (GetCharacter() && GetCharacter()->GetCharacterMovement())
	{
		GetCharacter()->GetCharacterMovement()->MaxWalkSpeed = SlowSpeed;
	}
}

void ADWPlayerController::HandleStopSlow(const FInputActionValue& Value)
{
	if (GetCharacter() && GetCharacter()->GetCharacterMovement())
	{
		GetCharacter()->GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	}
}

void ADWPlayerController::HandleInterAct(const FInputActionValue& Value)
{
	//这里面用来广播，通知此时按下了交互键
	OnInteract.Broadcast();
}

void ADWPlayerController::HandleOpenBag(const FInputActionValue& Value)
{
	OnOpenBag.Execute();
}


