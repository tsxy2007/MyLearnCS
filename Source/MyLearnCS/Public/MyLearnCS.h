// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Modules/ModuleManager.h"

class FBlurSceneViewExtension;
class FMyLearnCSModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:                                                                                                                                                       
      void OnPostEngineInit();                                                                                                                                     
      void OnEnginePreExit();
private:
	TSharedPtr<FBlurSceneViewExtension, ESPMode::ThreadSafe> BlurSVE;
};
