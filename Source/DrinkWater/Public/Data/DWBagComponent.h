// Tian Handong

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include"DWGameplayTags.h"
#include"Item/DWItem.h"
#include "DWBagComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FItemBagUpdateDelegate);

USTRUCT(Blueprintable)
struct FItemBag
{
	GENERATED_BODY()
public:
	FItemBag() : ItemName(NAME_None) , ItemPhoto(nullptr){}
	FItemBag(const FName& Name, UTexture2D* Photo, const FName& Description, const FGameplayTag& ItemTag, const TSubclassOf<ADWItem> ItemClass) : ItemName(Name), ItemPhoto(Photo), Description(Description), ItemTag(ItemTag), ItemClass(ItemClass){}
	
	UPROPERTY(BlueprintReadOnly)
	FName ItemName = FName("");
	
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UTexture2D> ItemPhoto = nullptr;
	
	UPROPERTY(BlueprintReadOnly)
	FName Description = FName();
	
	UPROPERTY(BlueprintReadOnly)
	FGameplayTag ItemTag = FGameplayTag();//用来标识当前背包中的物体
	
	UPROPERTY(BlueprintReadOnly)
	TSubclassOf<ADWItem> ItemClass = TSubclassOf<ADWItem>();
	
	
};

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class DRINKWATER_API UDWBagComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UDWBagComponent();
	
	bool AddItemtoBag(const FItemBag& ItemBagInfo);
	
	UFUNCTION(BlueprintCallable)
	bool DeleteItemFromBag(const FGameplayTag& ItemTag);
	
	void DropItem(const FGameplayTag& ItemTag);
	
	bool EquippedItem(const FGameplayTag& ItemTag);

	bool IsContaining(const FGameplayTag& ItemTag) const;
	
	UPROPERTY(BlueprintAssignable)
	FItemBagUpdateDelegate OnBagUpdated;//背包中信息更新的时候，在当前只有一种情况，就是从背包里面把东西删除去。

protected:
	virtual void BeginPlay() override;
	
	UPROPERTY(BlueprintReadOnly)
	TArray<FItemBag> Bag;
	
	UPROPERTY(EditAnywhere)
	float MaxVolumn = 6;//默认为6个插槽.
	
	

public:	
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

		
};
