// Tian Handong


#include "Player/DWCharacter.h"

#include "ClassViewerFilter.h"
#include "DWGameplayTags.h"
#include "BlueprintFunctionLibrary/DWBlueprintFunctionLibrary.h"
#include "Data/CharInteractAnimDataAsset.h"
#include "GameFramework/CharacterMovementComponent.h"
#include"Interaction/InteractableInterface.h"
#include "Player/DWPlayerController.h"
#include "Player/DWPlayerState.h"
#include "UI/DWHUD.h"
#include"DWGameplayTags.h"

//装备逻辑
/*这个装备相当于是中间插进来的，那么就有两种情况
 * 1：手中有东西，这个时候肯定是需要先走end逻辑，播放上一个东西的动画，然后在生成新的直接附到手上
 * 2.手中没东西，那就是直接生成新的直接附到手上
 * 这两个有共同点都是被重新拿到手上然后动画切换，所以切入点还是在end里面，因为不管手中有没有东西end里面都有逻辑管理，然后在Play中也需要
 * 修改逻辑，不能在播放拾取动画而是直接切换动画。所以这里就需要某个标识来表明这是装备操作。不要把装备和视线有东西的情况混在一起，
 * 因为在这个装备逻辑中视线和这个是没关系的。而且装备后需要从背包里面把这个东西拿出去就相当于从背包中删除。
 * 
 *流程关键就是itemtag，给play和end函数都添加itemtag参数，然后基本上都是从end为起点朝后传递，在play里面才会用到这个itemtag，表明这是
 *装备逻辑，然后进入对应的装备逻辑。deleteitemfromtag这个函数不要忘记调用了。调用end直接在蓝图中通过绑定到装备按键事件来触发。 
 *
 *另外手里如果有东西且可以存放，逻辑肯定是先把背包里的拿出来，然后在把手里存入到背包。
 *
 *现在逻辑理清楚，首先play和end这两个函数都会添加一个tag参数。在end里面处理的有两种情况，一种手中有东西播放动画靠用endswitch，
 *另外一种就是手中没有东西，直接调用Play函数，不管这里调用那个tag参数都会传下去。
 *如果是endswitch，那么这里面如果tag有效，就直接单独走装备逻辑，在这里要做的就三件事，删除背包中的，把手中的存进背包，然后把删除的这个tag传给play，也就是这里调用Play
 *然后在play中不管是直接有end传来的tag，还是说直接从endswitch传来的tag，tag都是表示的背包中删除的那个，都要单独走装备逻辑。这里的装备逻辑
 *就是直接学play里面的，把这个tag代表的东西当做和要拾取的东西一样，直接播放对应的动画，然后拿在手上就行了。
 */


ADWCharacter::ADWCharacter()
{
	BagComponent = CreateDefaultSubobject<UDWBagComponent>("BagComponent");
}

void ADWCharacter::BegintoSwitchAnim(const FGameplayTag& PassedItemTag)
{
	//这里面需要保证对应物体的逻辑和动画的对应
	//如果是拾取动画就要就要拾取，如果是交互动画，不要管,而且也只有拾取动画的情况需要切换动画蓝图
	//这里最妙的是，我的交互接口里面包含了对于拾取和普通交互的情况，我不需要在这里细分，我直接调用交互接口就行了
	AActor* Target = InteractItem;
	InteractItem = nullptr;
	if (PassedItemTag.IsValid())
	{
		if (TSubclassOf<ADWItem> ItemClass = UDWBlueprintFunctionLibrary::GetItemDataAssetFromGameState(this)->GetItemClass(PassedItemTag))
		{
			FVector SpawnLocation = GetOwner()->GetActorLocation();
			FRotator SpawnRotation = GetOwner()->GetActorRotation();
			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			ADWItem* Item = GetWorld()->SpawnActor<ADWItem>(ItemClass, SpawnLocation, SpawnRotation,SpawnParams);
			IInteractableInterface::Execute_OnInterAct(Item,this,this);
			BeginToBindAnimLayer(Item);
			InteractState = EInteractState::Empty;
			return;
		}
	}
	if (!Target || Target != CurrentFocusActor ||!CurrentFocusActor->Implements<UInteractableInterface>())
	{//如果当前视线没有对准对应物体，或者对准的物体和在begin时不一样了，那么就不应该可以拾取到物体，这个时候直接return.
		InteractState = EInteractState::Empty;
		return;
		//这里主要处理的是在拾取过程中，需要实现对准物体才能拾取到，如果在这个过程中，实现没有对准物体，那么就会拾取失败，也就是当前就是播放了end动画，然后播放拾取动画但是没有拾取到东西
	}
	IInteractableInterface::Execute_OnInterAct(Target,this,this);
	BeginToBindAnimLayer(Target);
	EquippedTag = FGameplayTag();
	InteractState = EInteractState::Empty;
}

void ADWCharacter::EndtoSwithBegin(const FGameplayTag& PassedItemTag)
{
	//进入这里表示动画时机到了，我们需要判断手中的东西是可收纳还是不可收纳，然后根据情况去写逻辑
	if (AActor*CurrentAttachActor =  GetCurrentAttachActor())//手中没东西的情况在playend中，处理了，这里还是留个心眼
	{
		if (CurrentAttachActor->ActorHasTag(FName("PNC")))//不可收纳
		{
			if (PassedItemTag.IsValid() && PassedItemTag == FDwGameplayTags::Get().Input_StorageItem)
			{
				GEngine->AddOnScreenDebugMessage(1,1.f,FColor::Blue,FString(TEXT("该物品不可收纳")));
				InteractState = EInteractState::Empty;
				EquippedTag = FGameplayTag();
				return;
			}
			//直接脱落
			IInteractableInterface::Execute_SetItemPhysic(CurrentAttachActor,true);
			CurrentAttachActor->SetActorEnableCollision(true);
			CurrentAttachActor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
			
			if (PassedItemTag.IsValid())
			{
				BagComponent->EquippedItem(PassedItemTag);
			}
			EndToUnbindAnimLayer(CurrentAttachActor,false);
		}
		else if (CurrentAttachActor->ActorHasTag(FName("PAC")))//可以收纳
		{
			if (CurrentAttachActor->Implements<UInteractableInterface>())
			{
				FGameplayTag IdentityTag = IInteractableInterface::Execute_GetTagFromItem(CurrentAttachActor);
				if (!UDWBlueprintFunctionLibrary::GetItemDataAssetFromGameState(this))
					{
					InteractState = EInteractState::Empty;
					return;
					}
				FDWItemInfo Iteminfo = UDWBlueprintFunctionLibrary::GetItemDataAssetFromGameState(this)->GetItemInfoByTag(IdentityTag);
				if (!Iteminfo.Name.IsValid() || !Iteminfo.ItemPhoto)
				{
					InteractState = EInteractState::Empty; 
					return;
				}//如果名字是空,图片是空，那就说明返回的是个空的info，就不存，反之存.虽然这种情况逻辑上不存在，但是以防万一
				FItemBag BagInfo(Iteminfo.Name,Iteminfo.ItemPhoto,Iteminfo.Description,Iteminfo.IdentityTag,Iteminfo.ItemClass);
				
				if (PassedItemTag.IsValid() && PassedItemTag == FDwGameplayTags::Get().Input_StorageItem)
				{
					BagComponent->AddItemtoBag(BagInfo);
					EndToUnbindAnimLayer(CurrentAttachActor,true);
					InteractState = EInteractState::Empty; 
					return;
				}
				if (PassedItemTag.IsValid())
				{//装备逻辑,这里先删除，背包中要拿出来的东西，因为删除逻辑里面会自动在更新一次背包Ui.
					BagComponent->EquippedItem(PassedItemTag);//删除函数里面会自己更新
					//在调用添加函数，这个时候就会添加到背包
					bool bSuccessful = AddItem(BagInfo);
					if (!bSuccessful){GEngine->AddOnScreenDebugMessage(1,2.f,FColor::Black,TEXT("装备逻辑中，物品添加失败"));}
					BagComponent->OnBagUpdated.Broadcast();//这里当添加完成之后，就调用广播在更新一次ui。
					//这里既然从背包里面删除东西出来了，那么就必然能够装东西，所以这里肯定是要candestory = true
					EndToUnbindAnimLayer(CurrentAttachActor,true);

				}
				else
				{
					//普通拾取逻辑
					if (!AddItem(BagInfo))//添加,如果没添加成功就执行下面的逻辑
					{
						EndToUnbindAnimLayer(CurrentAttachActor,false);
						IInteractableInterface::Execute_SetItemPhysic(CurrentAttachActor,true);
						CurrentAttachActor->SetActorEnableCollision(true);
						CurrentAttachActor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);

					}
					else
					{
						EndToUnbindAnimLayer(CurrentAttachActor,true);
					}
				}
				
			}
		}
	}
	InteractState = EInteractState::Empty;
	PlayBeginCharInteractAnim(PassedItemTag);
}

void ADWCharacter::BeginPlay()
{
	Super::BeginPlay();
	InitInfo();//单机情况下，只需要在beginplay中进行actorinfo。
	if (ADWPlayerController* PC = Cast<ADWPlayerController>(GetController()))
	{
		PC->OnInteract.AddUObject(this, &ADWCharacter::BegintoInteract);
		PC->OnOpenBag.BindUObject(this,&ADWCharacter::ShowOrCloseBag);
		PC->OnStorageItem.BindLambda([this](FGameplayTag PassedTag)
		{
			PlayEndCharInteractAnim(PassedTag);
		}	
		);
	}
	FirstMeshCom = GetFirstPersonMeshComponent();
}


UAbilitySystemComponent* ADWCharacter::GetAbilitySystemComponent() const
{
	if (DwAbilitySystemComponent)
	{
		return DwAbilitySystemComponent;
	}
	return nullptr;
}


void ADWCharacter::InitInfo()
{
	//获取到playerstate中的asc复制到当前character的asc。
	if (ADWPlayerState* DWPlayerState = GetPlayerState<ADWPlayerState>())
	{
		DwAbilitySystemComponent = DWPlayerState->GetDWAbilitySystemComponent();
		DwAbilitySystemComponent->InitAbilityActorInfo(DWPlayerState,this);
		
		if (ADWPlayerController* PC = Cast<ADWPlayerController>(GetController()))
		{
			if (PC->GetHUD())
			{
				if (ADWHUD* HUD = Cast<ADWHUD>(PC->GetHUD()))
				{
					HUD->InitOverlay(PC,DWPlayerState);
				}
			}
		}
	}
	
}

void ADWCharacter::EyeLookTrace()//这个函数从现在开始只用来检测，不参与拾取逻辑。
{
	//在这里面通过射线检测
	FVector EyeLocation = FVector();
	FRotator EyeRotation = FRotator();
	GetActorEyesViewPoint(EyeLocation,EyeRotation);
	
	//计算视线前多少米,实现方向乘以最远距离
	FVector TraceEnd = EyeLocation + (EyeRotation.Vector() * 500.f);
	
	FHitResult HitResult;
	GetWorld()->LineTraceSingleByChannel(HitResult, EyeLocation, TraceEnd, ECollisionChannel::ECC_Visibility);
	if (HitResult.GetActor() != nullptr && Cast<ADWItem>(HitResult.GetActor()))//判断当前是不是检测到了东西，并且检测到的东西是不是可交互父类
	{
		CurrentFocusActor = HitResult.GetActor();//存储当前检测到的物体变量
		//这里面还需要连接到ui，用来提醒可以交互,通过广播
		OnTriggerCueWidget.Broadcast(true,CurrentFocusActor);
		if (LastFocusActor == CurrentFocusActor) return;//保证不会对一个物体重复高亮,这种情况一般表示当前每帧检测，视线还是在一个物体上面，或者根本没看物体
		if (CurrentFocusActor->Implements<UInteractableInterface>())
		{
			IInteractableInterface::Execute_OnFocus(CurrentFocusActor);
			if (LastFocusActor && LastFocusActor->Implements<UInteractableInterface>())
			{
				IInteractableInterface::Execute_OnUnFocus(LastFocusActor);//让前一个高亮解除

			}
		}
		LastFocusActor = CurrentFocusActor;//更新上一个看到的物体的值.而且这个条件保证当前只有当二者对象不一样的时候才
	}
	else
	{
		if (CurrentFocusActor && CurrentFocusActor->Implements<UInteractableInterface>())
		{
			IInteractableInterface::Execute_OnUnFocus(CurrentFocusActor);
		}
		CurrentFocusActor = nullptr;
		LastFocusActor = CurrentFocusActor;//此时要么没有检测到东西要么东西不是可交互的，在结尾更新这个
		OnTriggerCueWidget.Broadcast(false,CurrentFocusActor);
		
	}
}

bool ADWCharacter::IsSocketOccpied()
{
	TArray<AActor*> AttachedActors;
	GetAttachedActors(AttachedActors);
	for (auto& AttachActor :AttachedActors )
	{
		if(AttachActor->GetAttachParentSocketName() == FName("GripPoint"))
		{
			// CurrentItem = AttachActor;//更新
			return true;
		}
	}
	return false;
}

bool ADWCharacter::AddItem(const FItemBag& BagInfo)
{
	//这里播放收纳动画
	return BagComponent->AddItemtoBag(BagInfo);
}

AActor* ADWCharacter::GetCurrentAttachActor()
{//局限性，只能考虑在单手情况下， 双手情况下等做出了打火机，在在此基础上进行适配
	TArray<AActor*> AttachedActors;
	GetAttachedActors(AttachedActors);
	for (auto& AttachActor :AttachedActors )
	{
		if(AttachActor->GetAttachParentSocketName() == FName("GripPoint"))
		{
			return AttachActor;
		}
	}
	return nullptr;
}


void ADWCharacter::BegintoInteract()
{
	/*现在重新想，这个函数是当玩家按e后用来进行交互的第一层入口，这里面前置处理的是各种情况下比如手中有东西没有东西，我应该收纳还是直接
	 * 丢弃，但是现在动画进来了，出现问题了，不应该逻辑先行，而是动画先行，保证动画和逻辑衔接。这也就说明一件事，顺序反了。更合理的方法
	 * 应该是我不急于判断当前手中逻辑怎么走，而是先走对应的动画入口，然后被通知调用进入逻辑入口
	 * 当前情况应该重构为：
	 * 第一阶段：
	 * 进入该函数后，只有两种情况，一种当前的e是玩家随便乱按的，或者物体不可交互，这个时候直接退出函数，第二种情况，当前确实准心对准了可交互物体
	 * playendanim逻辑，在这个函数里面去处理是播放丢弃动画，收纳动画，还是不播动画，直接进入beginanim.
	 * 先不说进入到beginanim，当播放丢弃动画或者收纳动画后，应该在动画合适时机有一个通知，这个时候进逻辑，物品丢弃或者存入背包。
	 * 第二阶段：
	 * 进入到beginanim，在这里面处理交互的可拾取物体，还是单纯的交互物体，根据分类进入对应的逻辑分支，播放对应的动画，前者可拾取物体
	 * 有对应的拾取动画，这里需要动画通知来实现在某个合适的时间节点来拾取到。后者则只需要播放一个简单的交互动作，在动作末尾，有物体自己播放对应的交互动画
	 * 由于在第一阶段不可交互的情况被过滤了，所以不用考虑别的情况。当是简单的交互动作，也需要在动作末尾触发第三阶段。也就是说第三阶段入口是一致的，不会有多个
	 * 入口，具体情况在第三阶段函数内部进行分开
	 * 第三阶段:
	 * 这一阶段有两种情况，状态重置和切换蓝图动画重置，状态重置就是只需要设置为empty允许玩家下次e键交互
	 * 主要是第二种情况替换对应的动画蓝图，这里触发的情况只有一种情况，那么就是只有当是可拾取物体，拾取到了手上才需要进行动画蓝图切换，其他情况
	 * 都是单纯的播放一个伸手动画然后继续回到原来的动画蓝图。第三阶段触发情况只有拾取动画播放的末尾和物体到达手中的时机一致。
	 */
	
	//如果当前手中有东西，并且但是视线对上的是不可交互或者没有东西，这个时候应该考虑是对物体本身的操作而不是交互.
	if (InteractState != EInteractState::Empty)return;//防止当前在进行其他交互动作的时候，新的状态进来导致争抢
	if (!CurrentFocusActor || !Cast<ADWItem>(CurrentFocusActor))
	{
		if (GetCurrentAttachActor() && GetCurrentAttachActor()->Implements<UInteractableInterface>())
		{
			IInteractableInterface::Execute_ItemOwnAction(GetCurrentAttachActor());
		}
		InteractState = EInteractState::Empty;
		return;
	}
	PlayEndCharInteractAnim();//直接进入end逻辑，需要注意的是end逻辑这里，针对的是手中有的，而不是视线对着的
	
}

void ADWCharacter::PlayBeginCharInteractAnim(const FGameplayTag& PassedItemTag)
{//内部判断是播放动画还是切换动画接口
	//两种情况：实现所对可在手上或不可在手上,前面过滤了视线所对物体为空或者不是可交互物体，这里不用额外判断
	//其实这里逻辑可以在简单一点，因为处理的两种情况都是要播放动画，这里只需要单纯播放动画，不需要判断额外，至于是拿到手上还是只一个动作就只需要在
	//通知调用的函数中处理了
	//对于门或柜子这种交互物体，它们的动画链接层应该是没有实现的，然后在begin中，只需要播放一个简单交互动画就行,然后就继续走
	if(InteractState != EInteractState::Empty)return;
	InteractState = EInteractState::Equipping;
	if (PassedItemTag.IsValid())
	{
		//表示这里需要
		FCharInteractAnim AnimAsset = PlayerInterActAnimAsset->GetRelevantAnimAssetbyTag(PassedItemTag);
		if (AnimAsset.BeginInteractAnim )
		{
			PlayAnim(AnimAsset.BeginInteractAnim,1);
			return;
			//montage动画播放后，会自己触发下一阶段，然后将状态重置为empty
		}
		GEngine->AddOnScreenDebugMessage(1,2.f,FColor::Green,TEXT("PlayBeginCharInteractAnim Not Found"));
		EquippedTag = FGameplayTag();
		InteractState = EInteractState::Empty;

	}
	if (CurrentFocusActor && CurrentFocusActor->Implements<UInteractableInterface>())
	{
		FGameplayTag TypeTag = IInteractableInterface::Execute_GetTagFromItem(CurrentFocusActor);
		FCharInteractAnim AnimAsset = PlayerInterActAnimAsset->GetRelevantAnimAssetbyTag(TypeTag);
		if (AnimAsset.BeginInteractAnim )
		{
			if (PlayAnim(AnimAsset.BeginInteractAnim,1))
			{
				InteractItem = CurrentFocusActor;
			}
			//montage动画播放后，会自己触发下一阶段，然后将状态重置为empty
		}
		else
		{
			//这里还有种情况，如果当前物体没有角色交互动画，或者还没有安装，那么应该直接设置状态为空，
			//这种情况后期基本上也不会存在，不过保险
			UE_LOG(LogTemp, Warning, TEXT("PlayBeginCharInteractAnim Anim Not Found"));
			InteractState = EInteractState::Empty;
		}
	}
	else//当在拾取过程中突然移开，没有对准物体，那么就需要empty
	{
		InteractState = EInteractState::Empty;
	}
	
}

void ADWCharacter::PlayEndCharInteractAnim(const FGameplayTag& PassedItemTag)
{
	//对于像门或者柜子这里，在end中没有动画，直接跳到begin中对新的物体进行交互
	if(InteractState != EInteractState::Empty)return;//动画的播放必须要保证在当前是empty的情况下在进行
	EquippedTag = PassedItemTag;//whatever the tag is valid ,we need to pass it to euqippedtag.
	InteractState = EInteractState::Unequiping;
	
	if (!PlayerInterActAnimAsset)//当数据资产没有设置
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayerInterActAnimAsset is null"));
		InteractState = EInteractState::Empty;//状态要重置
		return;
	}
	if (!GetCurrentAttachActor())//手中是空的,直接设置状态为empty,不需要播放结束动画
	{//这里有一个边界情况，因为在上面我已经把currentitem存入后就将它销毁了，那么正常情况来看，这里的attachactor也是空的
		//但是事实上这并不是标准意义上的手中没有东西，而是我需要先收纳，手中才没有东西，也就是这种情况，我要先播放收纳动画，在销毁
		if (PassedItemTag.IsValid() && PassedItemTag == FDwGameplayTags::Get().Input_StorageItem)
		{
			InteractState = EInteractState::Empty;
			EquippedTag = FGameplayTag();
			return;
		}
		if (PassedItemTag.IsValid())//如果此时又刚好是装备逻辑，那么这里就需要调用删除逻辑，因为手里没有东西，是不会调用endtoswitch的
		{
			BagComponent->EquippedItem(PassedItemTag);
		}
		InteractState = EInteractState::Empty;
		//调用后面的begin
		PlayBeginCharInteractAnim(PassedItemTag);
		return;
	}
	
	
	//手中有东西的情况,播放动画，然后会等动画通知触发endtoswitchbegin
	FGameplayTag TypeTag = IInteractableInterface::Execute_GetTagFromItem(GetCurrentAttachActor());
	const FCharInteractAnim AnimAsset = PlayerInterActAnimAsset->GetRelevantAnimAssetbyTag(TypeTag);
	if (AnimAsset.EndInteractAnim )
	{
		PlayAnim(AnimAsset.EndInteractAnim,1);
		//播放对应的动画，丢弃或者收纳，在通知触发的函数中需要设置物体掉落或者消失根据不同的情况
	}
	else//处理边界情况，如果这个currentitem没有end动画，虽然这个情况基本在后期不会发生
	{
		InteractState = EInteractState::Empty;
		//调用后面的begin
		PlayBeginCharInteractAnim(PassedItemTag);
	}
}

USkeletalMeshComponent* ADWCharacter::GetFirstPersonMeshComponent()
{
	TArray<USkeletalMeshComponent*> Meshes;
	GetComponents<USkeletalMeshComponent>(Meshes);
	for (USkeletalMeshComponent* M : Meshes)
	{
		if (M != GetMesh() && M->GetFName() == TEXT("FirstPersonMesh"))
		{
			return M;
		}
	}
	ensureMsgf(FirstMeshCom, TEXT("没有找到 FirstPersonMesh 组件"));
	return nullptr;
}

bool ADWCharacter::PlayAnim(UAnimMontage* AnimMontage, float PlayRate)
{
	if (AnimMontage && FirstMeshCom)
	{
		if (FirstMeshCom->GetAnimInstance())
		{
			FirstMeshCom->GetAnimInstance()->Montage_Play(AnimMontage,PlayRate);
			UE_LOG(LogTemp, Warning, TEXT("PlayAnim plays successfully"));
			return true;
		}
	}
	UE_LOG(LogTemp, Warning, TEXT("PlayAnim plays failed"));
	return false;
}

void ADWCharacter::UpdateHeadBot(float DeltaTime)
{
	ADWPlayerController* PC = Cast<ADWPlayerController>(GetController());
	if (!PC || !PC->PlayerCameraManager || !WalkShakeClass)return;
	//保证walkshake没有被启动
	if (!WalkShake || WalkShake->IsFinished())
	{
		WalkShake = PC->PlayerCameraManager->StartCameraShake(WalkShakeClass,0.f);//这里直接创建新的camerashake
	}
	const float TargetScale = GetCharacterMovement()->IsMovingOnGround() ? FMath::Clamp(GetVelocity().Size2D() / 500,0.f,1.f) : 0.f;
	WalkShake->ShakeScale = FMath::FInterpTo(WalkShake->ShakeScale,TargetScale,DeltaTime,8.f);
}


void ADWCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	EyeLookTrace();
	UpdateHeadBot(DeltaTime);
}

void ADWCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

