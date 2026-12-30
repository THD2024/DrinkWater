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
		EnhancedInputComponent->BindAction(Storage,ETriggerEvent::Started,this,&ADWPlayerController::HandleStorage);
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

void ADWPlayerController::HandleStorage(const FInputActionValue& Value)
{
	//将手中的东西主动收到背包
	//思考，这里收纳只针对手中有物体的情况，手中没有物体按收纳直接返回。手中有物体，应该调用playend，在这里面写收纳逻辑，但是不要在调用
	//playbegin逻辑，因为我们这是只是收纳，内容和拾取的前半段将东西先装进背包是一致的。需要注意的是收纳有对应的动画，所以分辨有动画和没有动画的情况
	//没有动画好说，直接在playend里面收了就行了，然后取消绑定动画链接层。有动画就需要在endtoswitch里面调用添加背包函数然后取消绑定
	
	OnStorageItem.Execute(FDwGameplayTags::Get().Input_StorageItem);
}


