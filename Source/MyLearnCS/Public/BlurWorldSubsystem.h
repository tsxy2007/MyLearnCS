#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BlurWorldSubsystem.generated.h"

class FBlurSceneViewExtension;

UCLASS()
class MYLEARNCS_API UBlurWorldSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void PostInitialize() override;
	virtual void Deinitialize() override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	TSharedPtr<FBlurSceneViewExtension, ESPMode::ThreadSafe> BlurSVE;
};
