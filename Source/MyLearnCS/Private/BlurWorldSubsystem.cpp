#include "BlurWorldSubsystem.h"
#include "BlurSceneViewExtension.h"
#include "SceneViewExtension.h"

DEFINE_LOG_CATEGORY_STATIC(LogBlurWorldSubsystem, Log, All);

void UBlurWorldSubsystem::PostInitialize()
{
	Super::PostInitialize();

	// BlurSVE = FSceneViewExtensions::NewExtension<FBlurSceneViewExtension>();
	UE_LOG(LogBlurWorldSubsystem, Display,
		TEXT("[Diag] UBlurWorldSubsystem::PostInitialize - BlurSVE created, IsValid=%d"),
		BlurSVE.IsValid());
}

void UBlurWorldSubsystem::Deinitialize()
{
	// BlurSVE.Reset();
	UE_LOG(LogBlurWorldSubsystem, Display,
		TEXT("[Diag] UBlurWorldSubsystem::Deinitialize - BlurSVE destroyed"));
	Super::Deinitialize();
}

bool UBlurWorldSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}
