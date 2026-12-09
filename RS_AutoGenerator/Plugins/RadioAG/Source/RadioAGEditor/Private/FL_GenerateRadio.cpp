// Fill out your copyright notice in the Description page of Project Settings.


#include "FL_GenerateRadio.h"


void UFL_GenerateRadio::BeginMakeStationsTask(EStationType Type, FString AssetName, FString PackagePath,
	UPARAM(meta = (RowType = "Station"))FDataTableRowHandle StationDataTable,
	bool bRandomizeStatic, FVector2D InitialLocation,
	TScriptInterface<IMetaSoundDocumentInterface> StaticClass, TScriptInterface<IMetaSoundDocumentInterface> StationClass, TMap<float, float> FrequenciesMap)
{
	TArray<FMetaSoundBuilderNodeOutputHandle> staticMonos; TArray<FMetaSoundBuilderNodeOutputHandle> stationMonos;
	TArray<FStation> FilteredStations = GetStationsFromDT(Type, StationDataTable, FrequenciesMap);
	FMetasoundNodeLayout Layout;
	UE_LOG(LogTemp, Log, TEXT("Num of Stations %d"), FilteredStations.Num());
	for (int i = 0; i != FilteredStations.Num(); i++)
	{
		UE_LOG(LogTemp, Warning, TEXT("i: %d Name: %s"), i, *FilteredStations[i].DisplayName.ToString());
	}
	EMetaSoundBuilderResult result1, result2;

	FMetaSoundBuilderNodeOutputHandle OnPlayOutput; FMetaSoundBuilderNodeInputHandle OnFinishedInput; UMetaSoundEditorSubsystem* BuilderSubsystem;
	UMetaSoundSourceBuilder* Builder = CreateBuilder(FName(AssetName), OnPlayOutput, OnFinishedInput, BuilderSubsystem);
	FMetaSoundNodeHandle onplay = Builder->FindGraphInputNode("UE.Source.OnPlay", result1);
	FMetaSoundNodeHandle onfin = Builder->FindGraphOutputNode("UE.Source.OneShot.OnFinished", result1);
	Builder->SetNodeLocation(onplay, Layout.GetNextPosition(), result1);
	Layout.NextColumn();

	CreateStations(Type, FilteredStations, OnPlayOutput, OnFinishedInput, stationMonos, staticMonos, StaticClass,
		StationClass, FrequenciesMap, bRandomizeStatic, InitialLocation, Builder, Layout);
	Layout.NextColumn();
	FMetaSoundNodeHandle Mono1, Mono2, Mono3; 
	CreateMonoMixer(Builder, stationMonos, Mono1, Layout);
	CreateMonoMixer(Builder, staticMonos, Mono2, Layout);

	FMetaSoundBuilderNodeOutputHandle Mono1Output = Builder->FindNodeOutputByName(Mono1, "Out", result1);
	FMetaSoundBuilderNodeOutputHandle Mono2Output = Builder->FindNodeOutputByName(Mono2, "Out", result2);
	TArray< FMetaSoundBuilderNodeOutputHandle> FinalMonos; 
	if (result1!= EMetaSoundBuilderResult::Failed && result2 != EMetaSoundBuilderResult::Failed)
	{
		Layout.NextColumn();
		FinalMonos.Add(Mono1Output); FinalMonos.Add(Mono2Output);
		CreateMonoMixer(Builder, FinalMonos, Mono3, Layout);
		FMetaSoundNodeHandle MonoFinalOutput =  Builder->FindGraphOutputNode("UE.OutputFormat.Mono.Audio:0", result1);
		Layout.NextColumn();
		Builder->SetNodeLocation(MonoFinalOutput, Layout.GetNextPosition(), result1);
		FMetaSoundBuilderNodeOutputHandle final = Builder->FindNodeOutputByName(Mono3, "Out", result1);
		Builder->ConnectNodeOutputToGraphOutput("UE.OutputFormat.Mono.Audio:0", final, result2);

		if (result1 == EMetaSoundBuilderResult::Succeeded && result2 == EMetaSoundBuilderResult::Succeeded)
		{
			UE_LOG(LogTemp, Log, TEXT("Success"));
		}
		
	}
	Layout.NextColumn();
	Builder->SetNodeLocation(onfin, Layout.GetNextPosition(), result1);
	//ClassName = Output.Audio
	//UE.OutputFormat.Mono.Audio:0
	BuildMetasoundRadioAsset(AssetName, PackagePath, Builder, BuilderSubsystem);
}

TArray<FStation> UFL_GenerateRadio::GetStationsFromDT(EStationType Type, FDataTableRowHandle StationDataTable, TMap<float, float>& FrequenciesMap)
{
	TArray<FStation> FilteredStations;
	TArray<FStation*> rows;

	if (!StationDataTable.DataTable) { UE_LOG(LogTemp, Error, TEXT("DataTable is NULL")); return FilteredStations; }
	UE_LOG(LogTemp, Warning, TEXT("Datatable is valid"));

	StationDataTable.DataTable->GetAllRows("", rows);

	for (const auto row : rows)
	{
		if (row->Type == Type)
		{
			FilteredStations.Add(*row);
			UE_LOG(LogTemp, Log, TEXT("Adding %s "), *row->DisplayName.ToString());
			FrequenciesMap.Add(row->Frequency, row->AccessRange);
		}
	}
	UE_LOG(LogTemp, Log, TEXT("Num of Stations %d"), FilteredStations.Num());

	return FilteredStations;
}

UMetaSoundSourceBuilder* UFL_GenerateRadio::CreateBuilder(FName BuilderName, FMetaSoundBuilderNodeOutputHandle& OnPlayOutput, FMetaSoundBuilderNodeInputHandle& OnFinishedInput, UMetaSoundEditorSubsystem*& Subsystem)
{
	UMetaSoundSourceBuilder* Builder; TArray<FMetaSoundBuilderNodeInputHandle> AudioOutInputs; EMetaSoundBuilderResult Result;
	UMetaSoundEditorSubsystem* BuilderSubsystem = GEditor->GetEditorSubsystem<UMetaSoundEditorSubsystem>();

	Builder = UMetaSoundBuilderSubsystem::GetChecked().CreateSourceBuilder(BuilderName, OnPlayOutput, OnFinishedInput, AudioOutInputs, Result);

	if (!Builder || Result == EMetaSoundBuilderResult::Failed) { UE_LOG(LogTemp, Error, TEXT("ERror: Failed to create MetaSoundSourceBuilder")); return nullptr; }
	UE_LOG(LogTemp, Warning, TEXT("Successfully created builder"));
	return Builder;
}

void UFL_GenerateRadio::CreateStations(EStationType Type, TArray<FStation> FilteredStations, FMetaSoundBuilderNodeOutputHandle OnPlay, FMetaSoundBuilderNodeInputHandle OnFinished, TArray<FMetaSoundBuilderNodeOutputHandle>& OutMonoStations,
	TArray<FMetaSoundBuilderNodeOutputHandle>& OutMonoStatics, TScriptInterface<IMetaSoundDocumentInterface> StaticClass, TScriptInterface<IMetaSoundDocumentInterface> StationClass, TMap<float, float> FrequenciesMap, bool RandomizeS, FVector2D& Location, UMetaSoundSourceBuilder* Builder, FMetasoundNodeLayout& Layout)
{

	FMetaSoundBuilderNodeOutputHandle DistanceNode = MakeDistanceNode(Type, Builder); 
	
	FMetaSoundNodeHandle ValueChangeHandle; EMetaSoundBuilderResult result;
	FMetaSoundNodeHandle distanceH = Builder->FindGraphInputNode("Distance", result);
	if (result != EMetaSoundBuilderResult::Failed) {
		Builder->SetNodeLocation(distanceH, Layout.GetNextPosition(), result);
	}
	Layout.NextColumn();
	FMetaSoundNodeHandle FinishHandle = Builder->FindGraphOutputNode((FName)"UE.Source.OneShot.OnFinished", result);

	FilteredStations.StableSort([](const FStation& A, const FStation& B) {
		return A.Frequency < B.Frequency;

	});

	SortStationFrequencies(Type, FrequenciesMap);
	TArray<float> Keys; TArray<float> Values; FrequenciesMap.GenerateKeyArray(Keys); FrequenciesMap.GenerateValueArray(Values);
	if (RandomizeS)
	{

		RandomizeStatic(ValueChangeHandle, DistanceNode, Location, Layout, Builder);
		UE_LOG(LogTemp, Log, TEXT("Randomized Static"));
	}
	int It = FrequenciesMap.Num();
	UE_LOG(LogTemp, Log, TEXT("Number of Stations: %d"), FilteredStations.Num());
	float min, max;
	max = (Type == EStationType::AM) ? 1600 : 108.1;
	min = (Type == EStationType::AM) ? 540 : 88.1;
	UE_LOG(LogTemp, Log, TEXT("Max: %f Min: %f"), max, min);
	for (int32 i = 0; i != It; ++i)
	{
		if (i == 0)
		{
			EMetaSoundBuilderResult r;
			FMetaSoundNodeHandle staticH = MakeStaticNode(StaticClass, min, min, (Keys[0] - Values[0]), Keys[0],
				Location, 0, 0, i, OnPlay, DistanceNode, ValueChangeHandle, Builder);
			Builder->SetNodeLocation(staticH, Layout.GetNextPosition(), result);
			FMetaSoundBuilderNodeOutputHandle monoOutput = Builder->FindNodeOutputByName(staticH, TEXT("UE.OutputFormat.Mono.Audio:0"), r);
			if (r != EMetaSoundBuilderResult::Failed)
			{
				OutMonoStatics.Add(monoOutput);
				UE_LOG(LogTemp, Log, TEXT("Success"));
			}
		}
		else
		{
			Location.X += 200; Location.Y += 75;
			EMetaSoundBuilderResult r;
			FMetaSoundNodeHandle staticH = MakeStaticNode(StaticClass, (Keys[i - 1] + Values[i - 1]), (Keys[i - 1] + Values[i - 1] + Values[i - 1]), (Keys[i] - Values[i]), Keys[i],
				Location, 0, 0, i, OnPlay, DistanceNode, ValueChangeHandle, Builder);
			Builder->SetNodeLocation(staticH, Layout.GetNextPosition(), result);
			FMetaSoundBuilderNodeOutputHandle monoOutput = Builder->FindNodeOutputByName(staticH, TEXT("UE.OutputFormat.Mono.Audio:0"), r);
			if (r != EMetaSoundBuilderResult::Failed)
			{
				OutMonoStatics.Add(monoOutput);
				UE_LOG(LogTemp, Log, TEXT("Success"));
			}
		}
		FMetaSoundNodeHandle GetNodeHandle;

		FMetaSoundNodeHandle stationH = MakeStationController(StationClass, FilteredStations[i].Songs,
			FMath::Clamp(Keys[i] - Values[i], min, max), FMath::Clamp(Keys[i], min, max),
			FMath::Clamp(Keys[i] + Values[i], min, max), FMath::Clamp(Keys[i] + Values[i] + Values[i], min, max),
			Location, 50, 100, i, OnPlay, OnFinished, DistanceNode, ValueChangeHandle, GetNodeHandle, Builder, Layout);
		Builder->SetNodeLocation(stationH, Layout.GetNextPosition(), result);
		FMetaSoundBuilderNodeOutputHandle mono = Builder->FindNodeOutputByName(stationH, TEXT("UE.OutputFormat.Mono.Audio:0"), result);
		if (result != EMetaSoundBuilderResult::Failed)
		{
			OutMonoStations.Add(mono);
		}
	}
	EMetaSoundBuilderResult r;
	FMetaSoundNodeHandle staticH = MakeStaticNode(StaticClass, (Keys[Keys.Num() - 1] + Values[Values.Num() - 1]), (Keys[Keys.Num() - 1] + Values[Values.Num() - 1] + Values[Values.Num() - 1]),
		max, max+1, Location, 0, 0, Keys.Num() - 1, OnPlay, DistanceNode, ValueChangeHandle, Builder);
	Builder->SetNodeLocation(staticH, Layout.GetNextPosition(), result);
	FMetaSoundBuilderNodeOutputHandle monoOutput = Builder->FindNodeOutputByName(staticH, TEXT("UE.OutputFormat.Mono.Audio:0"), r);
	if (r != EMetaSoundBuilderResult::Failed)
	{
		OutMonoStatics.Add(monoOutput);
		UE_LOG(LogTemp, Log, TEXT("Success"));
	}
	UE_LOG(LogTemp, Log, TEXT("Finished Making Stations"));
}

void UFL_GenerateRadio::RandomizeStatic(FMetaSoundNodeHandle& Handle, FMetaSoundBuilderNodeOutputHandle Distance, FVector2D& Location, FMetasoundNodeLayout& Layout, UMetaSoundSourceBuilder* Builder)
{
	EMetaSoundBuilderResult result; FVector2D loc = Location;
	FMetasoundFrontendClassName TriggerOnValueChange; TriggerOnValueChange.Namespace = TEXT("UE");
	TriggerOnValueChange.Name = TEXT("Trigger On Value Change"); TriggerOnValueChange.Variant = TEXT("Float");
	Handle = Builder->AddNodeByClassName(TriggerOnValueChange, result);
	
	if (result == EMetaSoundBuilderResult::Failed) { UE_LOG(LogTemp, Error, TEXT("ERROR: UNABLE TO RANDOMIZE STATIC")); return; }
	Builder->SetNodeLocation(Handle, Layout.GetNextPosition(), result);
	Layout.NextColumn();
	ConnectInput(Handle, Distance, (FName)"Value", Builder);
}

bool UFL_GenerateRadio::ConnectInput(FMetaSoundNodeHandle NodeA, FMetaSoundBuilderNodeOutputHandle NodeB, FName InputName, UMetaSoundSourceBuilder* Builder)
{
	FMetaSoundBuilderNodeInputHandle input;
	EMetaSoundBuilderResult results;

	input = Builder->FindNodeInputByName(NodeA, InputName, results);
	Builder->ConnectNodes(NodeB, input, results);
	if (results == EMetaSoundBuilderResult::Failed) { UE_LOG(LogTemp, Error, TEXT("ERROR: Unable to connect %s nodes"), *InputName.ToString()); return false; }

	return (results == EMetaSoundBuilderResult::Failed) ? false : true;
}

bool UFL_GenerateRadio::ConnectOutput(FMetaSoundNodeHandle NodeA, FMetaSoundBuilderNodeInputHandle NodeB, FName InputName, UMetaSoundSourceBuilder* Builder)
{
	FMetaSoundBuilderNodeOutputHandle output;
	EMetaSoundBuilderResult result;

	output = Builder->FindNodeOutputByName(NodeA, InputName, result);
	if (result == EMetaSoundBuilderResult::Failed) { UE_LOG(LogTemp, Error, TEXT("ERROR: Unable to connect %s nodes"), *InputName.ToString()); return false; }
	Builder->ConnectNodes(output, NodeB, result);
	return (result == EMetaSoundBuilderResult::Failed) ? false : true;
}

FMetaSoundBuilderNodeOutputHandle UFL_GenerateRadio::MakeDistanceNode(EStationType Type, UMetaSoundSourceBuilder* Builder)
{
	EMetaSoundBuilderResult result; FMetaSoundBuilderNodeOutputHandle Handle;
	float val = (Type == EStationType::AM) ? 1600 : 108.1;
	FMetasoundFrontendLiteral value; value.Set(val);
	Handle = Builder->AddGraphInputNode("Distance", "Float", value, result, false);
	if (result == EMetaSoundBuilderResult::Failed) {
		UE_LOG(LogTemp, Error, TEXT("ERROR: Unable to create Distance Node")); FMetaSoundBuilderNodeOutputHandle empty; return empty;
	}
	return Handle;
}

FMetaSoundNodeHandle UFL_GenerateRadio::MakeStaticNode(TScriptInterface<IMetaSoundDocumentInterface> Class, float FadeInStart, float FadeInEnd, float FadeOutStart, float FadeOutEnd, FVector2D& Location,
	float xOffset, float yOffset, int index, FMetaSoundBuilderNodeOutputHandle OnPlayOutput, FMetaSoundBuilderNodeOutputHandle DistanceNodeOutput, FMetaSoundNodeHandle OnValueChange, UMetaSoundSourceBuilder* Builder)
{
	FMetaSoundNodeHandle nodeH;; EMetaSoundBuilderResult resultA; EMetaSoundBuilderResult resultB;
	TArray<FName> FadeNames = { "FadeInStart", "FadeInEnd", "FadeOutStart", "FadeOutEnd" };
	nodeH = Builder->AddNode(Class, resultA);
	if (resultA == EMetaSoundBuilderResult::Failed) { UE_LOG(LogTemp, Error, TEXT("ERROR: Unable to create Radio Static Node")); return FMetaSoundNodeHandle(); }
	UE_LOG(LogTemp, Log, TEXT("Adding RadioNoiseNode_%d"), index);

	TArray<FMetasoundFrontendLiteral> value;
	TArray<float> fadeValues = { FadeInStart, FadeInEnd, FadeOutStart, FadeOutEnd };
	for (int i = 0; i != 4; i++)
	{
		FMetasoundFrontendLiteral val;
		val.Set(fadeValues[i]);
		value.Add(val);
		Builder->SetNodeInputDefault(Builder->FindNodeInputByName(nodeH, FadeNames[i], resultA), value[i], resultB);
		if (resultA == EMetaSoundBuilderResult::Failed || resultB == EMetaSoundBuilderResult::Failed)
		{
			UE_LOG(LogTemp, Error, TEXT("ERROR: Unable to set Input for %d"), &i);
		}
	}
	if (!ConnectInput(nodeH, DistanceNodeOutput, (FName)"Distance", Builder)) { UE_LOG(LogTemp, Error, TEXT("ERROR: Unable to Connect to Distance Node node")); }
	if (!ConnectInput(nodeH, OnPlayOutput, (FName)"UE.Source.OnPlay", Builder)) { UE_LOG(LogTemp, Error, TEXT("ERROR: Unable to Connect to OnPlay node")); }
	if (!ConnectInput(nodeH, (Builder->FindNodeOutputByName(OnValueChange, (FName)"Trigger", resultA)), (FName)"Randomize", Builder)) { UE_LOG(LogTemp, Error, TEXT("ERROR: Unable to Connect to Randomize")); }
	return nodeH;
}

FMetaSoundNodeHandle UFL_GenerateRadio::MakeStationController(TScriptInterface<IMetaSoundDocumentInterface> Class, TArray<TSoftObjectPtr<USoundWave>>& SoftStationSongs,
	float FadeInStart, float FadeInEnd, float FadeOutStart, float FadeOutEnd, FVector2D& Location,
	float xOffset, float yOffset, int index, FMetaSoundBuilderNodeOutputHandle OnPlayOutput, FMetaSoundBuilderNodeInputHandle OnFinished, FMetaSoundBuilderNodeOutputHandle DistanceNodeOutput, FMetaSoundNodeHandle GetArrayNode, FMetaSoundNodeHandle OnValueChange, UMetaSoundSourceBuilder* Builder, FMetasoundNodeLayout& Layout)
{
	FMetaSoundNodeHandle nodeH;  EMetaSoundBuilderResult resultA; EMetaSoundBuilderResult resultB;
	nodeH = Builder->AddNode(Class, resultA);
	if (resultA == EMetaSoundBuilderResult::Failed) { UE_LOG(LogTemp, Error, TEXT("ERROR: Unable to create Station Controller Node")); return FMetaSoundNodeHandle(); }
	TArray<FMetasoundFrontendLiteral> value;
	TArray<FName> FadeNames = { "FadeInStart", "FadeInEnd", "FadeOutStart", "FadeOutEnd" };
	TArray<float> fadeValues = { FadeInStart, FadeInEnd, FadeOutStart, FadeOutEnd };
	for (int i = 0; i != 4; i++)
	{
		FMetasoundFrontendLiteral val;
		val.Set(fadeValues[i]);
		value.Add(val);
		Builder->SetNodeInputDefault(Builder->FindNodeInputByName(nodeH, FadeNames[i], resultA), value[i], resultB);
		if (resultA == EMetaSoundBuilderResult::Failed || resultB == EMetaSoundBuilderResult::Failed)
		{
			UE_LOG(LogTemp, Error, TEXT("ERROR: Unable to set Input for %d"), &i);
		}
	}
	FString name;
	name = FString(TEXT("StationSongs_")) + FString::FromInt(index + 1);
	TArray<UObject*> WaveObjects;

	for (TSoftObjectPtr<USoundWave>& soft : SoftStationSongs)
	{
		if (USoundWave* Wave = soft.LoadSynchronous())
		{
			UE_LOG(LogTemp, Log, TEXT("Loaded Sound: %s"), *Wave->GetName());
			WaveObjects.Add(Wave);
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("Unable to load sound"));
		}
	}

	FMetasoundFrontendLiteral Songs; Songs.Set(WaveObjects);
	FMetaSoundBuilderNodeOutputHandle stationSongsOutputNode = Builder->AddGraphInputNode(FName(name), "WaveAsset:Array", Songs, resultA);
	FMetaSoundNodeHandle Songshandle = Builder->FindGraphInputNode(FName(name), resultB);

	if (!ConnectInput(nodeH, DistanceNodeOutput, (FName)"Distance", Builder)) { UE_LOG(LogTemp, Error, TEXT("ERROR: Unable to Connect to Distance Node node")); }
	if (!ConnectInput(nodeH, OnPlayOutput, "UE.Source.OnPlay", Builder)) { UE_LOG(LogTemp, Error, TEXT("ERROR: Unable to Connect to OnPlay node")); }
	if (!ConnectOutput(nodeH, OnFinished, "UE.Source.OneShot.OnFinished", Builder)) { UE_LOG(LogTemp, Error, TEXT("ERROR: Unable to Connect to Finish node")); }
	if (!ConnectInput(nodeH, stationSongsOutputNode, "Songs", Builder)) { UE_LOG(LogTemp, Error, TEXT("ERROR: Unable to Connect to Songs Input node")); }


	if (resultA == EMetaSoundBuilderResult::Failed) { UE_LOG(LogTemp, Error, TEXT("ERROR: Unable to create Enabled input node")); }
	if (resultB == EMetaSoundBuilderResult::Failed) { UE_LOG(LogTemp, Error, TEXT("ERROR: Unable to locate Enabled input node")); }
	Builder->SetNodeLocation(Songshandle, Layout.GetNextPosition(), resultA);
	return nodeH;
}

void UFL_GenerateRadio::SortStationFrequencies(EStationType Type, TMap<float, float>& FrequenciesMap)
{
	FrequenciesMap.KeySort([](float A, float B) {return A < B; });
	for (auto It = FrequenciesMap.CreateConstIterator(); It; ++It)
	{
		UE_LOG(LogTemp, Warning, TEXT("(%f, %f\")\n"), It.Key(), It.Value());
	}
}

void UFL_GenerateRadio::BuildMetasoundRadioAsset(FString AssetName, FString PackagePath, UMetaSoundSourceBuilder* Builder, UMetaSoundEditorSubsystem* BuilderSubsystem)
{
	EMetaSoundBuilderResult result;
	if (GEditor)
	{
		BuilderSubsystem->BuildToAsset(Builder, "Sarah Reen", AssetName, PackagePath, result);
		if (result == EMetaSoundBuilderResult::Succeeded)
		{
			UE_LOG(LogTemp, Warning, TEXT("Successfully created %s"), *AssetName);
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("Failed to create %s"), *AssetName);
		}
	}
}

void UFL_GenerateRadio::CreateMonoMixer(UMetaSoundSourceBuilder* Builder, TArray<FMetaSoundBuilderNodeOutputHandle> Monos, FMetaSoundNodeHandle& MonoHandle, FMetasoundNodeLayout& Layout)
{
	FMetasoundFrontendClassName MonoMixerNode; MonoMixerNode.Namespace = TEXT("AudioMixer");
	if (Monos.Num() <= 8)
	{
		EMetaSoundBuilderResult r;
		FString name = "Audio Mixer (Mono, " + FString::FromInt(Monos.Num());
		name.Append(")");
		MonoMixerNode.Name = FName(*name);
		MonoHandle = Builder->AddNodeByClassName(MonoMixerNode, r);
		Builder->SetNodeLocation(MonoHandle, Layout.GetNextPosition(), r);
		for (int i = 0; i < Monos.Num(); i++)
		{
			//for each station, we need to take the mono handle and hook it up to the output of the mixer
			// //a is right node, b is left node
			// //UE.OutputFormat.Mono.Audio:0
			//PinName = "In X" x == i
			FString pin = "In " + FString::FromInt(i);
			ConnectInput(MonoHandle, Monos[i], FName(*pin), Builder);
		}
	}
}
