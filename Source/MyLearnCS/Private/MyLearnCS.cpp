// Copyright Epic Games, Inc. All Rights Reserved.

#include "MyLearnCS.h"
#include "Interfaces/IPluginManager.h"
#include "BlurSceneViewExtension.h"

#define LOCTEXT_NAMESPACE "FMyLearnCSModule"

void FMyLearnCSModule::StartupModule()
{
	const FString ShaderDirectory = FPaths::Combine(
		IPluginManager::Get().FindPlugin(TEXT("MyLearnCS"))->GetBaseDir(),
		TEXT("Shaders/Private"));
	AddShaderSourceDirectoryMapping("/MyLearnCS", ShaderDirectory);

	FCoreDelegates::OnPostEngineInit.AddRaw(this, &FMyLearnCSModule::OnPostEngineInit);                                                                          
    FCoreDelegates::OnEnginePreExit.AddRaw(this, &FMyLearnCSModule::OnEnginePreExit);                                                                            
}

void FMyLearnCSModule::ShutdownModule()
{
	FCoreDelegates::OnEnginePreExit.RemoveAll(this);
	FCoreDelegates::OnPostEngineInit.RemoveAll(this); 
}

 void FMyLearnCSModule::OnPostEngineInit()                                                                                                                      
{
    BlurSVE = FSceneViewExtensions::NewExtension<FBlurSceneViewExtension>();
    UE_LOG(LogTemp, Display, TEXT("[Diag] StartupModule: BlurSVE created, IsValid=%d"), BlurSVE.IsValid());
}
                                                                                                                                                                    
void FMyLearnCSModule::OnEnginePreExit()
{
	BlurSVE.Reset();
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FMyLearnCSModule, MyLearnCS)
