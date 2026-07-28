#pragma once

#include "GlobalShader.h"
#include "ShaderParameterStruct.h"
#include "RenderGraphResources.h"
#include "DataDrivenShaderPlatformInfo.h"

/**
 * 分离式高斯模糊 Compute Shader 基类。
 * 子类只负责挂载到不同的 .usf 入口；参数结构与编译环境由基类统一管理。
 */
class FGaussianBlurCS : public FGlobalShader
{
public:
    // 继承父类的构造函数，使派生类的 SHADER_USE_PARAMETER_STRUCT
    // 展开生成的 `Derived(Initializer) : Base(Initializer) {}` 能编译通过。
    using FGlobalShader::FGlobalShader;

    BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
        SHADER_PARAMETER_RDG_TEXTURE_SRV(Texture2D, InputTexture)
        SHADER_PARAMETER_RDG_TEXTURE_UAV(RWTexture2D<float4>, OutputTexture)
        SHADER_PARAMETER(FUintVector2, TextureSize)
    END_SHADER_PARAMETER_STRUCT()

    static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
    {
        return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5);
    }

    static void ModifyCompilationEnvironment(
        const FGlobalShaderPermutationParameters& Parameters,
        FShaderCompilerEnvironment& OutEnvironment)
    {
        FGlobalShader::ModifyCompilationEnvironment(Parameters, OutEnvironment);
        OutEnvironment.SetDefine(TEXT("THREADGROUP_SIZE_X"), 8);
        OutEnvironment.SetDefine(TEXT("THREADGROUP_SIZE_Y"), 8);
        OutEnvironment.SetDefine(TEXT("BLUR_RADIUS"), 8);          // 1D 内核 17 抽样
        OutEnvironment.SetDefine(TEXT("BLUR_SIGMA"),  4.0f);       // σ = 4，肉眼明显
    }
};

class FGaussianBlurHorizCS : public FGaussianBlurCS
{
public:
    DECLARE_GLOBAL_SHADER(FGaussianBlurHorizCS);
    SHADER_USE_PARAMETER_STRUCT(FGaussianBlurHorizCS, FGaussianBlurCS);
};

class FGaussianBlurVertCS : public FGaussianBlurCS
{
public:
    DECLARE_GLOBAL_SHADER(FGaussianBlurVertCS);
    SHADER_USE_PARAMETER_STRUCT(FGaussianBlurVertCS, FGaussianBlurCS);
};
