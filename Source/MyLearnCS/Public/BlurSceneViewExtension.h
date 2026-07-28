#pragma once

#include "CoreMinimal.h"
#include "SceneViewExtension.h"

struct FScreenPassTexture;
struct FPostProcessMaterialInputs;
class FSceneViewFamily;

/**
 * 高斯模糊 SceneViewExtension：在后处理 Tonemap 之后，通过 RDG
 * 调度两个 Compute Shader 实现分离式高斯模糊，效果覆盖玩家视口。
 */
class MYLEARNCS_API FBlurSceneViewExtension : public FSceneViewExtensionBase
{
public:
    FBlurSceneViewExtension(const FAutoRegister& AutoRegister);
    virtual ~FBlurSceneViewExtension() = default;

    virtual void SetupViewFamily(FSceneViewFamily& InViewFamily) override {}
    virtual void SetupView(FSceneViewFamily& InViewFamily, FSceneView& InView) override {}
    virtual void BeginRenderViewFamily(FSceneViewFamily& InViewFamily) override {}
    virtual void SubscribeToPostProcessingPass(
        EPostProcessingPass Pass,
        FAfterPassCallbackDelegateArray& InOutPassCallbacks,
        bool bIsPassEnabled) override;
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >=5
    virtual void SubscribeToPostProcessingPass(EPostProcessingPass Pass, const FSceneView& InView, FPostProcessingPassDelegateArray& InOutPassCallbacks, bool bIsPassEnabled) override;
#endif
    virtual void PrePostProcessPass_RenderThread(
        FRDGBuilder& GraphBuilder,
        const FSceneView& View,
        const FPostProcessingInputs& Inputs) override;

private:
    FScreenPassTexture AfterTonemap_RT(
        FRDGBuilder& GraphBuilder,
        const FSceneView& View,
        const FPostProcessMaterialInputs& Inputs);

    FScreenPassTexture AddBlurPass(
        FRDGBuilder& GraphBuilder,
        const FSceneView& View,
        const FPostProcessMaterialInputs& Inputs);
};
