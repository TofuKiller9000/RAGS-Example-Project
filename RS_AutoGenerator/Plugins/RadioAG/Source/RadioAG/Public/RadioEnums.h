// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "RadioEnums.generated.h"
/**
 * 
 */
class RADIOAG_API RadioEnums
{
public:
	RadioEnums();
	~RadioEnums();
};

UENUM(BlueprintType)
enum class EStationType : uint8
{
	FM UMETA(DisplayName = "FM Radio"),
	AM UMETA(DisplayName = "AM Radio"),
};

inline bool operator== (int32 a, EStationType b)
{
	return a == static_cast<uint32>(b);
}