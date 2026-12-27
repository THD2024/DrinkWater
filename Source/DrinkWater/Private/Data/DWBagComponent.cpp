// Tian Handong


#include "Data/DWBagComponent.h"



UDWBagComponent::UDWBagComponent()
{
	
	PrimaryComponentTick.bCanEverTick = true;


}

bool UDWBagComponent::AddItemtoBag(const FItemBag& ItemBagInfo)
{
	if (Bag.Num() < 6 && !IsContaining(ItemBagInfo.ItemTag))//背包里面不能存重复的东西
	{
		Bag.Add(ItemBagInfo);
		GEngine->AddOnScreenDebugMessage(1,1.f,FColor::Red,FString(TEXT("已存入")));
		return true;
	}
	GEngine->AddOnScreenDebugMessage(1,1.f,FColor::Red,FString(TEXT("背包已满，无法存入")));
	return false;
}

bool UDWBagComponent::DeleteItemFromBag( const FGameplayTag& ItemTag)//办法就是在参数中添加一个bool变量作为装备和丢弃的开关.
{
	const int32 Index = Bag.IndexOfByPredicate([&ItemTag](const FItemBag& ItemBag){return ItemTag == ItemBag.ItemTag;});
	if (Index != INDEX_NONE)
	{
		DropItem(ItemTag);
		Bag.RemoveAtSwap(Index);
		OnBagUpdated.Broadcast();//只有当删除成功的时候才触发，没删除成功，那么说明背包没有变化
		return true;
	}
	return false;
}

void UDWBagComponent::DropItem(const FGameplayTag& ItemTag)
{
	for (const FItemBag& ItemBag : Bag)
	{
		if (ItemTag == ItemBag.ItemTag)
		{
			if (!ItemBag.ItemClass)return;
	
			FVector SpawnLocation = GetOwner()->GetActorLocation();
			FRotator SpawnRotation = GetOwner()->GetActorRotation();
			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	
			ADWItem* Item = GetWorld()->SpawnActor<ADWItem>(ItemBag.ItemClass, SpawnLocation, SpawnRotation,SpawnParams);
			Item->SetPhysicalSimulation(true);
			Item->GetCollisionSphere()->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
			Item->GetCollisionSphere()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			
		}
	}
	
}

bool UDWBagComponent::EquippedItem(const FGameplayTag& ItemTag)
{
	const int32 Index = Bag.IndexOfByPredicate([&ItemTag](const FItemBag& ItemBag){return ItemTag == ItemBag.ItemTag;});
	if (Index != INDEX_NONE)
	{
		Bag.RemoveAtSwap(Index);
		OnBagUpdated.Broadcast();//只有当删除成功的时候才触发，没删除成功，那么说明背包没有变化
		return true;
	}
	return false;
}

bool UDWBagComponent::IsContaining(const FGameplayTag& ItemTag) const
{
	for (auto& ItemBag : Bag)
	{
		if (ItemTag == ItemBag.ItemTag)
		{
			return true;
		}
	}
	return false;
}


void UDWBagComponent::BeginPlay()
{
	Super::BeginPlay();

}



void UDWBagComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);


}

