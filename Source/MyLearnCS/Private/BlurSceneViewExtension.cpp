#include "BlurSceneViewExtension.h"
#include "GaussianBlurShader.h"

#include "PostProcess/PostProcessMaterialInputs.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"
#include "GlobalShader.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogBlurSVE, Log, All);

static TAutoConsoleVariable<bool> CVarBlurEnable(
	TEXT("r.Blur.Enable"),
	false,
	TEXT("Enable/disable the Gaussian blur post-process effect.\n")
	TEXT("0: Disabled (default)\n")
	TEXT("1: Enabled"),
	ECVF_RenderThreadSafe);

FBlurSceneViewExtension::FBlurSceneViewExtension(const FAutoRegister& AutoRegister)
    : FSceneViewExtensionBase(AutoRegister)
{
    UE_LOG(LogBlurSVE, Display, TEXT("[Diag] FBlurSceneViewExtension constructed"));
}

void FBlurSceneViewExtension::SubscribeToPostProcessingPass(
    EPostProcessingPass Pass,
    FAfterPassCallbackDelegateArray& InOutPassCallbacks,
    bool bIsPassEnabled)
{
    UE_LOG(LogBlurSVE, Verbose, TEXT("[Diag] Subscribe Pass=%d Enabled=%d"), (int32)Pass, bIsPassEnabled ? 1 : 0);

    if (!bIsPassEnabled) return;
    if (Pass != EPostProcessingPass::Tonemap) return;

    UE_LOG(LogBlurSVE, Display, TEXT("[Diag] Subscribed to Tonemap AfterPass"));

    InOutPassCallbacks.Add(FAfterPassCallbackDelegate::CreateRaw(
        this, &FBlurSceneViewExtension::AfterTonemap_RT));
}
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >=5
void FBlurSceneViewExtension::SubscribeToPostProcessingPass(EPostProcessingPass Pass, const FSceneView& InView, FPostProcessingPassDelegateArray& InOutPassCallbacks, bool bIsPassEnabled)
{
    UE_LOG(LogBlurSVE, Verbose, TEXT("[Diag] Subscribe Pass=%d Enabled=%d"), (int32)Pass, bIsPassEnabled ? 1 : 0);

    if (!bIsPassEnabled) return;
    if (Pass != EPostProcessingPass::Tonemap) return;

    UE_LOG(LogBlurSVE, Display, TEXT("[Diag] Subscribed to Tonemap AfterPass"));

    InOutPassCallbacks.Add(FAfterPassCallbackDelegate::CreateRaw(
        this, &FBlurSceneViewExtension::AfterTonemap_RT));
}
#endif

void FBlurSceneViewExtension::PrePostProcessPass_RenderThread(
    FRDGBuilder& GraphBuilder,
    const FSceneView& View,
    const FPostProcessingInputs& Inputs)
{
    FSceneViewExtensionBase::PrePostProcessPass_RenderThread(GraphBuilder, View, Inputs);
}

FScreenPassTexture FBlurSceneViewExtension::AfterTonemap_RT(
    FRDGBuilder& GraphBuilder,
    const FSceneView& View,
    const FPostProcessMaterialInputs& Inputs)
{
    static int32 LogOnce = 0;
    if (LogOnce++ < 3)
    {
        UE_LOG(LogBlurSVE, Display, TEXT("[Diag] AfterTonemap_RT fired (call #%d)"), LogOnce);
    }
    return AddBlurPass(GraphBuilder, View, Inputs);
}

/**
 * 分离式高斯模糊的 RDG 图构建：
 *   SceneColor (SRV) ──► [Horiz CS] ──► Tmp (UAV/SRV by RDG) ──► [Vert CS] ──► Output (UAV)
 *
 * 关键点：Tonemap 是后处理链的最后一个 Pass，引擎通过 AcceptOverrideIfLastPass
 * 将 ViewFamily 的最终输出目标（即 BackBuffer）注入到 OverrideOutput。
 * 若不写入 OverrideOutput，最终显示为黑色——因为引擎用的是 BackBuffer 而非回调返回值。
 */
FScreenPassTexture FBlurSceneViewExtension::AddBlurPass(
    FRDGBuilder& GraphBuilder,
    const FSceneView& View,
    const FPostProcessMaterialInputs& Inputs)
{
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION <= 4
    const FScreenPassTexture SceneColor = Inputs.GetInput(EPostProcessMaterialInput::SceneColor);
#else
    const FScreenPassTexture SceneColor = FScreenPassTexture::CopyFromSlice(GraphBuilder, Inputs.GetInput(EPostProcessMaterialInput::SceneColor));
#endif
    check(SceneColor.IsValid());

    // 当 CVar 关闭时，直接透传原始画面，不做模糊
    if (!CVarBlurEnable.GetValueOnRenderThread())
    {
        if (Inputs.OverrideOutput.IsValid())
        {
            AddDrawTexturePass(GraphBuilder, View, SceneColor, Inputs.OverrideOutput);
        }
        return SceneColor;
    }

    const FIntPoint Extent = SceneColor.Texture->Desc.Extent;

    const FRDGTextureDesc Desc = FRDGTextureDesc::Create2D(
        Extent,
        SceneColor.Texture->Desc.Format,
        FClearValueBinding::Black,
        TexCreate_ShaderResource | TexCreate_UAV);

    FRDGTextureRef Tmp    = GraphBuilder.CreateTexture(Desc, TEXT("Blur.Tmp"));
    FRDGTextureRef Output = GraphBuilder.CreateTexture(Desc, TEXT("Blur.Output"));

    const FGlobalShaderMap* GlobalShaderMap = GetGlobalShaderMap(View.GetFeatureLevel());

    // ---- Horizontal pass: SceneColor -> Tmp ----
    {
        TShaderMapRef<FGaussianBlurHorizCS> ComputeShader(GlobalShaderMap);
        FGaussianBlurHorizCS::FParameters* PassParameters =
            GraphBuilder.AllocParameters<FGaussianBlurHorizCS::FParameters>();
        PassParameters->InputTexture  = GraphBuilder.CreateSRV(FRDGTextureSRVDesc(SceneColor.Texture));
        PassParameters->OutputTexture = GraphBuilder.CreateUAV(FRDGTextureUAVDesc(Tmp));
        PassParameters->TextureSize   = FUintVector2((uint32)Extent.X, (uint32)Extent.Y);

        FComputeShaderUtils::AddPass(
            GraphBuilder,
            RDG_EVENT_NAME("GaussianBlur.Horiz"),
            ComputeShader,
            PassParameters,
            FComputeShaderUtils::GetGroupCount(Extent, FIntPoint(8, 8)));
    }

    // ---- Vertical pass: Tmp -> Output ----
    {
        TShaderMapRef<FGaussianBlurVertCS> ComputeShader(GlobalShaderMap);
        FGaussianBlurVertCS::FParameters* PassParameters =
            GraphBuilder.AllocParameters<FGaussianBlurVertCS::FParameters>();
        PassParameters->InputTexture  = GraphBuilder.CreateSRV(FRDGTextureSRVDesc(Tmp));
        PassParameters->OutputTexture = GraphBuilder.CreateUAV(FRDGTextureUAVDesc(Output));
        PassParameters->TextureSize   = FUintVector2((uint32)Extent.X, (uint32)Extent.Y);

        FComputeShaderUtils::AddPass(
            GraphBuilder,
            RDG_EVENT_NAME("GaussianBlur.Vert"),
            ComputeShader,
            PassParameters,
            FComputeShaderUtils::GetGroupCount(Extent, FIntPoint(8, 8)));
    }

    // Tonemap 是最后一个 Pass，其 AfterPass 的 OverrideOutput 即 BackBuffer。
    // 必须把模糊结果写入 OverrideOutput，否则 BackBuffer 保持 Clear 的黑色。
    if (Inputs.OverrideOutput.IsValid())
    {
        AddDrawTexturePass(GraphBuilder, View,
            FScreenPassTexture(Output, SceneColor.ViewRect),
            Inputs.OverrideOutput);
    }

    return FScreenPassTexture(Output, SceneColor.ViewRect);
}
