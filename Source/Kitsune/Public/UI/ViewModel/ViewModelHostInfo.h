#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"

/**
 * Actor/Pawn 自身信息，用于给 ViewModel 判断是否能为此对象创建对应 Model
 */
struct KITSUNE_API FViewModelHostInfo
{
	static FViewModelHostInfo Build(const AActor* InHost);
	
	TWeakObjectPtr<const AActor> Host;
	
	bool bLocallyControlled = false;
	bool bPlayerControlled = false;
	bool bHasAuthority = false;
	bool bHasASC = false;
	
	ENetMode NetMode = NM_MAX;
};
