// Tian Handong


#include "DWGameplayTags.h"

#include "GameplayTagsManager.h"


void FDwGameplayTags::InitializeGameplayTags()
{
	//在这里添加新标签
	GameplayTags.Item_Type_Canbinet = UGameplayTagsManager::Get().AddNativeGameplayTag(FName("Item.Type.Canbinet"),FString(TEXT("a container")));
	GameplayTags.Item_Type_Banana = UGameplayTagsManager::Get().AddNativeGameplayTag(FName("Item.Type.Banana"),FString(TEXT("Banana")));
	GameplayTags.Item_Type_Flashlight = UGameplayTagsManager::Get().AddNativeGameplayTag(FName("Item.Type.Flashlight"),FString(TEXT("Flashlight")));
	GameplayTags.Item_Type_Door = UGameplayTagsManager::Get().AddNativeGameplayTag(FName("Item.Type.Door"),FString(TEXT("Door")));
	GameplayTags.Item_Type_Envelope = UGameplayTagsManager::Get().AddNativeGameplayTag(FName("Item.Type.Envelope"),FString(TEXT("Envelope")));
	
	//Input
	GameplayTags.Input_StorageItem = UGameplayTagsManager::Get().AddNativeGameplayTag(FName("Input.StorageItem"),FString(TEXT("StorageItem")));
}

FDwGameplayTags FDwGameplayTags::GameplayTags;//实例声明