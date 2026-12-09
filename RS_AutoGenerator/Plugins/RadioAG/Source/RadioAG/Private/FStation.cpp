// Fill out your copyright notice in the Description page of Project Settings.


#include "FStation.h"

FStation::FStation()
{
	Type = EStationType::AM;
	switch (Type)
	{
	case EStationType::FM:
		Frequency = 88.1;
		AccessRange = 0.1;
		break;
	case EStationType::AM:
		Frequency = 540;
		AccessRange = 1;
		break;
	default:
		Frequency = 0;
		AccessRange = 0;
		DisplayName = "Empty";
		break;
	}
}

FStation::~FStation()
{
}

void FStation::SortStation(TArray<FStation>& Array)
{
	Array.Sort([](const FStation& A, const FStation& B)
	{
		return A.Frequency < B.Frequency;
	});
	Array.Sort([](const FStation& A, const FStation& B)
	{
		return A.Frequency > B.Frequency;
	});
}
