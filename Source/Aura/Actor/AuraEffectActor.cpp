#include "AuraEffectActor.h"

// Engine
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"

AAuraEffectActor::AAuraEffectActor()
{
	PrimaryActorTick.bCanEverTick = false;
	
	SetRootComponent(CreateDefaultSubobject<USceneComponent>("RootComponent"));
}

void AAuraEffectActor::BeginPlay()
{
	Super::BeginPlay();
}

void AAuraEffectActor::ApplyGameplayEffect(AActor* TargetActor, TSubclassOf<UGameplayEffect> GameplayEffect)
{
	UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor);
	if (TargetASC == nullptr) return;
	
	check(GameplayEffect);
	
	FGameplayEffectContextHandle EffectContextHandle = TargetASC->MakeEffectContext();
	EffectContextHandle.AddSourceObject(this);
	FGameplayEffectSpecHandle EffectSpecHandle = TargetASC->MakeOutgoingSpec(GameplayEffect, 1.f, EffectContextHandle);
	const FActiveGameplayEffectHandle EffectHandle = TargetASC->ApplyGameplayEffectSpecToTarget(*EffectSpecHandle.Data.Get(), TargetASC);

	// 游戏效果持续策略处于无限状态，且 Actor 无限效果移除策略处于结束重叠时移除，缓存到 Map 中
	const bool bIsInfinite = EffectSpecHandle.Data.Get()->Def->DurationPolicy == EGameplayEffectDurationType::Infinite;
	if (bIsInfinite && InfiniteEffectRemovalPolicy == EEffectRemovalPolicy::RemoveOnEndOverlap)
	{
		ActiveGameplayEffectHandleMap.Add(EffectHandle, TargetASC);
	}
}

void AAuraEffectActor::BeginOverlap(AActor* TargetActor)
{
	// 即时效果在开始重叠时应用
	if (InstantEffectApplicationPolicy == EEffectApplicationPolicy::ApplyOnBeginOverlap)
	{
		ApplyGameplayEffect(TargetActor, InstantGameplayEffectClass);
	}

	// 持续时间效果在开始重叠时应用
	if (DurationEffectApplicationPolicy == EEffectApplicationPolicy::ApplyOnBeginOverlap)
	{
		ApplyGameplayEffect(TargetActor, DurationGameplayEffectClass);
	}

	// 无限效果在开始重叠时应用
	if (InfiniteEffectApplicationPolicy == EEffectApplicationPolicy::ApplyOnBeginOverlap)
	{
		ApplyGameplayEffect(TargetActor, InfiniteGameplayEffectClass);
	}
}

void AAuraEffectActor::EndOverlap(AActor* TargetActor)
{
	// 即时效果在结束重叠时应用
	if (InstantEffectApplicationPolicy == EEffectApplicationPolicy::ApplyOnEndOverlap)
	{
		ApplyGameplayEffect(TargetActor, InstantGameplayEffectClass);
	}

	// 持续时间效果在结束重叠时应用
	if (DurationEffectApplicationPolicy == EEffectApplicationPolicy::ApplyOnEndOverlap)
	{
		ApplyGameplayEffect(TargetActor, DurationGameplayEffectClass);
	}

	// 无限效果在结束重叠时应用
	if (InfiniteEffectApplicationPolicy == EEffectApplicationPolicy::ApplyOnEndOverlap)
	{
		ApplyGameplayEffect(TargetActor, InfiniteGameplayEffectClass);
	}

	// 处理结束重叠时移除激活的游戏效果
	if (InfiniteEffectRemovalPolicy == EEffectRemovalPolicy::RemoveOnEndOverlap)
	{
		UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor);

		TArray<FActiveGameplayEffectHandle> ActiveGameplayEffectHandleArray;

		for (const TPair<FActiveGameplayEffectHandle, TObjectPtr<UAbilitySystemComponent>>& Pair : ActiveGameplayEffectHandleMap)
		{
			if (Pair.Value == TargetASC)
			{
				TargetASC->RemoveActiveGameplayEffect(Pair.Key, 1);
				ActiveGameplayEffectHandleArray.Add(Pair.Key);
			}
		}

		for (const FActiveGameplayEffectHandle& EffectHandle : ActiveGameplayEffectHandleArray)
		{
			ActiveGameplayEffectHandleMap.FindAndRemoveChecked(EffectHandle);
		}

		ActiveGameplayEffectHandleArray.Empty();
	}
}