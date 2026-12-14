// Tian Handong

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include"DwGameplayTags.h"
#include "DWBagComponent.generated.h"


USTRUCT(Blueprintable)
struct FItemBag
{
	GENERATED_BODY()
public:
	FItemBag() : ItemName(NAME_None) , ItemPhoto(nullptr){}
	FItemBag(const FName& Name, UTexture2D* Photo, const FName& Description, const FGameplayTag& ItemTag) : ItemName(Name), ItemPhoto(Photo), Description(Description), ItemTag(ItemTag){}
	
	UPROPERTY(BlueprintReadOnly)
	FName ItemName = FName("");
	
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UTexture2D> ItemPhoto = nullptr;
	
	UPROPERTY(BlueprintReadOnly)
	FName Description = FName();
	
	UPROPERTY(BlueprintReadOnly)
	FGameplayTag ItemTag = FGameplayTag();//用来标识当前背包中的物体
	
};

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class DRINKWATER_API UDWBagComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UDWBagComponent();
	
	bool AddItemtoBag(const FItemBag& ItemBagInfo);
	
	bool DeleteItemFromBag(const FGameplayTag& ItemTag);


protected:
	virtual void BeginPlay() override;
	
	UPROPERTY(BlueprintReadOnly)
	TArray<FItemBag> Bag;
	
	UPROPERTY(EditAnywhere)
	float MaxVolumn = 6;//默认为6个插槽.

public:	
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

		
};
