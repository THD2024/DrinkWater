// Tian Handong

#pragma once

#include "CoreMinimal.h"
#include "Item/DWItem.h"
#include "DWPickupItem.generated.h"

/**
 * 
 */
UCLASS()
class DRINKWATER_API ADWPickupItem : public ADWItem
{//可拾取
	GENERATED_BODY()

public:
	ADWPickupItem();
	
	virtual void OnInterAct_Implementation(const AActor* OverlapActor,const ACharacter* OwnerPlayer) override;
	
	virtual void SetItemPhysic_Implementation(bool CanPhysical) override;
	
	UFUNCTION(BlueprintImplementableEvent)
	void PlayPickUpSound();
	
protected:
	UPROPERTY(EditDefaultsOnly,BlueprintReadWrite)
	TObjectPtr<USoundBase> PickUpSound;//这个是拾取音效，因为刚好对于可拾取物体
};
