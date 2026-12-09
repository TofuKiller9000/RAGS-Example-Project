// Fill out your copyright notice in the Description page of Project Settings.class RS_AUTOGENERATOR_API FSong

// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundWave.h"
#include "Engine/DataTable.h"
#include "FSong.generated.h"
/**
 *
 */
USTRUCT(BlueprintType)
struct RADIOAG_API FSong : public FTableRowBase
{
public:
	GENERATED_BODY()
	FSong();
	~FSong();

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Radio")
	FName SongName;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Radio")
	TSoftObjectPtr<class USoundWave> Song;


};
