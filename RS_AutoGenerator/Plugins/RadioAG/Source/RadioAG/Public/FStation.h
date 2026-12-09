// Fill out your copyright notice in the Description page of Project Settings.class RS_AUTOGENERATOR_API FStation

// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Misc/EnumClassFlags.h"
#include "FSong.h"
#include "RadioEnums.h"
#include "Sound/SoundWave.h"
#include "Engine/DataTable.h"
#include "FStation.generated.h"
/**
 *
 */
USTRUCT(BlueprintType)
struct RADIOAG_API FStation : public FTableRowBase
{


public:
	GENERATED_BODY()
	FStation();
	~FStation();

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Radio")
	FName DisplayName;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Radio")
	EStationType Type;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Radio")
	TArray<TSoftObjectPtr<class USoundWave>>  Songs;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Radio")
	float Frequency;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Radio")
	float AccessRange;

	void SortStation(TArray<FStation>& Array);

	FORCEINLINE bool operator<(const FStation& other) const
	{
		return Frequency < other.Frequency;
	}
};
