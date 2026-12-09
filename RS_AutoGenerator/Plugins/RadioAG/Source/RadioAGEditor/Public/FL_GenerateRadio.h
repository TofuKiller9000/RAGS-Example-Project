// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "RadioEnums.h"
#include "Misc/EnumClassFlags.h"
#include "FStation.h"
#include "Components/AudioComponent.h"
#include "MetasoundBuilderSubsystem.h"
#include "MetasoundBuilderBase.h"
#include "MetasoundFrontendDocument.h"
#include "MetasoundEditorSubsystem.h"
#include "Sound/SoundWave.h"
#include "MetasoundSource.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "FL_GenerateRadio.generated.h"

/**
 * class RADIOAGEDITOR_API FL_GenerateRadio
 */
struct FMetasoundNodeLayout
{
	FVector2D Origin = FVector2D(0.0f, 0.0f);
	float HorizontalSpace = 350.0f;
	float VerticalSpace = 225.0f;
	int CurrentColumn = 0; int CurrentRow = 0;

	FVector2D GetNextPosition()
	{
		FVector2D Position(Origin.X + CurrentColumn * HorizontalSpace, Origin.Y + CurrentRow * VerticalSpace);

		++CurrentRow;
		return Position;
	}
	void NextColumn()
	{
		++CurrentColumn;
		CurrentRow = 0;
	}

};
UCLASS()
class RADIOAGEDITOR_API UFL_GenerateRadio : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()


public:

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Radio")
	static void BeginMakeStationsTask(EStationType Type, FString AssetName, FString PackagePath, UPARAM(meta = (RowType = "Station"))FDataTableRowHandle StationDataTable,
		bool bRandomizeStatic, FVector2D InitialLocation, TScriptInterface<IMetaSoundDocumentInterface> StaticClass,
		TScriptInterface<IMetaSoundDocumentInterface> StationClass, TMap<float, float> FrequenciesMap);

	static TArray<FStation> GetStationsFromDT(EStationType Type, FDataTableRowHandle StationDataTable, TMap<float, float>& FrequenciesMap);

	static UMetaSoundSourceBuilder* CreateBuilder(FName BuilderName, FMetaSoundBuilderNodeOutputHandle& OnPlayOutput, FMetaSoundBuilderNodeInputHandle& OnFinishedInput, UMetaSoundEditorSubsystem*& Subsystem);

	static void CreateStations(EStationType Type, TArray<FStation> FilteredStations, FMetaSoundBuilderNodeOutputHandle OnPlay, FMetaSoundBuilderNodeInputHandle OnFinished, TArray<FMetaSoundBuilderNodeOutputHandle>& OutMonoStations,
		TArray<FMetaSoundBuilderNodeOutputHandle>& OutMonoStatics, TScriptInterface<IMetaSoundDocumentInterface> StaticClass, TScriptInterface<IMetaSoundDocumentInterface> StationClass, TMap<float, float> FrequenciesMap, bool RandomizeS, FVector2D& Location, UMetaSoundSourceBuilder* Builder, FMetasoundNodeLayout& Layout);

	static void RandomizeStatic(FMetaSoundNodeHandle& Handle, FMetaSoundBuilderNodeOutputHandle Distance, FVector2D& Location, FMetasoundNodeLayout& Layout, UMetaSoundSourceBuilder* Builder);

	static bool ConnectInput(FMetaSoundNodeHandle NodeA, FMetaSoundBuilderNodeOutputHandle NodeB, FName InputName, UMetaSoundSourceBuilder* Builder);
	static bool ConnectOutput(FMetaSoundNodeHandle NodeA, FMetaSoundBuilderNodeInputHandle NodeB, FName InputName, UMetaSoundSourceBuilder* Builder);

	static FMetaSoundBuilderNodeOutputHandle MakeDistanceNode(EStationType Type, UMetaSoundSourceBuilder* Builder);

	static FMetaSoundNodeHandle MakeStaticNode(TScriptInterface<IMetaSoundDocumentInterface> Class, float FadeInStart, float FadeInEnd, float FadeOutStart, float FadeOutEnd, FVector2D& Location,
		float xOffset, float yOffset, int index, FMetaSoundBuilderNodeOutputHandle OnPlayOutput, FMetaSoundBuilderNodeOutputHandle DistanceNodeOutput, FMetaSoundNodeHandle OnValueChange, UMetaSoundSourceBuilder* Builder);

	static FMetaSoundNodeHandle MakeStationController(TScriptInterface<IMetaSoundDocumentInterface> Class, TArray<TSoftObjectPtr<USoundWave>>& SoftStationSongs,
		float FadeInStart, float FadeInEnd, float FadeOutStart, float FadeOutEnd, FVector2D& Location,
		float xOffset, float yOffset, int index, FMetaSoundBuilderNodeOutputHandle OnPlayOutput, FMetaSoundBuilderNodeInputHandle OnFinished, FMetaSoundBuilderNodeOutputHandle DistanceNodeOutput, FMetaSoundNodeHandle GetArrayNode, FMetaSoundNodeHandle OnValueChange, UMetaSoundSourceBuilder* Builder, FMetasoundNodeLayout& Layout);

	static void SortStationFrequencies(EStationType Type, TMap<float, float>& FrequenciesMap);

	static void BuildMetasoundRadioAsset(FString AssetName, FString PackagePath, UMetaSoundSourceBuilder* Builder, UMetaSoundEditorSubsystem* BuilderSubsystem);

	static void CreateMonoMixer(UMetaSoundSourceBuilder* Builder, TArray<FMetaSoundBuilderNodeOutputHandle> Monos, FMetaSoundNodeHandle& MonoHandle, FMetasoundNodeLayout& Layout);
};

