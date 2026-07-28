// Fill out your copyright notice in the Description page of Project Settings.


#include "MyNGCSLibrary_AsyncExecution.h"

#include "GlobalShader.h"
#include "MaterialShader.h"
#include "ShaderParameterStruct.h"
#include "RenderGraphResources.h"
#include "RenderGraphUtils.h"
#include "RenderGraphBuilder.h"
#include "RenderTargetPool.h"

// Compute Shader线程组尺寸定义（每个线程组的线程数量）
#define NUM_GROUP_SIZE_X 16  ///< X方向每个线程组的线程数
#define NUM_GROUP_SIZE_Y 16  ///< Y方向每个线程组的线程数
#define NUM_RADIUS 1   ///< Z方向每个线程组的线程数（2D纹理通常为1）



// 统计信息声明
DECLARE_STATS_GROUP(TEXT("NeighborhoodBlurCS"), STATGROUP_NeighborhoodBlurCS, STATCAT_Advanced);
DECLARE_CYCLE_STAT(TEXT("NeighborhoodBlurCS Execute"), STAT_NeighborhoodBlurCS_Execute, STATGROUP_NeighborhoodBlurCS);


class FNeighborhoodBlurCS : public FGlobalShader
{
public:
	// 声明Shader类型为Global Compute Shader
	DECLARE_SHADER_TYPE(FNeighborhoodBlurCS, Global);
	SHADER_USE_PARAMETER_STRUCT(FNeighborhoodBlurCS, FGlobalShader);

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, InputTexture)
		SHADER_PARAMETER_RDG_TEXTURE_UAV(RWTexture2D, OutputTexture)
		SHADER_PARAMETER(FUintVector2, g_TextureDim)
		SHADER_PARAMETER(float, g_InvKernelSize)
	END_SHADER_PARAMETER_STRUCT()
public:
	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return true;
	}

	static inline void ModifyCompilationEnvironment(const FGlobalShaderPermutationParameters& Parameters, FShaderCompilerEnvironment& Environment)
	{
		FGlobalShader::ModifyCompilationEnvironment(Parameters, Environment);
		Environment.SetDefine(TEXT("GROUP_SIZE_X"), NUM_GROUP_SIZE_X);
		Environment.SetDefine(TEXT("GROUP_SIZE_Y"), NUM_GROUP_SIZE_Y);
		Environment.SetDefine(TEXT("RADIUS"), NUM_RADIUS);
	}
};
IMPLEMENT_GLOBAL_SHADER(FNeighborhoodBlurCS, "/MyLearnCS/MyNeighborhoodBlur.usf", "MainCS", SF_Compute);


void FMNGCSInterface::DispatchRenderThread(FRHICommandListImmediate& RHICmdList,FMyNGCSParameters Params)
{
	// Step 1: 创建RDG渲染图构建器
	FRDGBuilder GraphBuilder(RHICmdList);

	{
		// 性能统计：记录此代码块的CPU耗时
		SCOPE_CYCLE_COUNTER(STAT_NeighborhoodBlurCS_Execute);

		// GPU性能统计声明
		DECLARE_GPU_STAT(NeighborhoodBlurCS);

		RDG_EVENT_SCOPE(GraphBuilder, "NeighborhoodBlurCS");

		// GPU统计作用域：绑定GPU统计信息收集
		RDG_GPU_STAT_SCOPE(GraphBuilder, NeighborhoodBlurCS);


		// Step 2: 获取Compute Shader实例
		// FPermutationDomain用于处理Shader变体（不同配置组合）
		typename FNeighborhoodBlurCS::FPermutationDomain PermutationVector;

		// 从全局ShaderMap获取对应特性等级的Compute Shader实例
		TShaderMapRef<FNeighborhoodBlurCS> ComputeShader(GetGlobalShaderMap(GMaxRHIFeatureLevel), PermutationVector);
	
		// 检查Shader是否有效（已编译且可用）
		bool bIsShaderValid = ComputeShader.IsValid();

		if (bIsShaderValid)
		{
			// Step 3: 分配Pass参数结构
			// 在RDG堆上分配Shader参数结构，用于绑定UAV/SRV等资源
			FNeighborhoodBlurCS::FParameters* PassParameters = GraphBuilder.AllocParameters<FNeighborhoodBlurCS::FParameters>();

			// Step 4: 创建RDG临时纹理
			// 临时纹理用于Compute Shader中间计算结果
			// 参数说明：
			//   - 尺寸：与RenderTarget相同
			//   - 格式：PF_B8G8R8A8 (8bit RGBA)
			//   - ClearValue：白色清空值
			//   - Flags：可渲染目标、可Shader资源、可UAV访问
			FRDGTextureDesc Desc(FRDGTextureDesc::Create2D(
				Params.OutputTexture->GetSizeXY(),
				PF_B8G8R8A8,
				FClearValueBinding::White,
				TexCreate_RenderTargetable | TexCreate_ShaderResource | TexCreate_UAV));
			
			// 创建临时纹理，名为"NeighborhoodBlurCS_TempTeture"
			FRDGTextureRef TmpTexture = GraphBuilder.CreateTexture(Desc, TEXT("NeighborhoodBlurCS_TempTeture"));

			// Step 5: 注册外部纹理（渲染目标）
			// 将引擎的FRenderTarget资源注册到RDG系统，使其可以被RDG Pass使用
			// RegisterExternalTexture用于引入外部创建的资源（如GameThread的RenderTarget）
			FRDGTextureRef TargetTexture = RegisterExternalTexture(
				GraphBuilder,
				Params.OutputTexture->GetRenderTargetTexture(),
				TEXT("NeighborhoodBlurCS_RT"));

			// 为临时纹理创建UAV（无序访问视图），绑定到Pass参数
			PassParameters->OutputTexture = GraphBuilder.CreateUAV(TmpTexture);

			// Step 6: 注册输入纹理// 获取视口
			FViewport* Viewport = GEngine->GameViewport->Viewport;
			FRHITexture* ViewportTexture = Viewport->GetRenderTargetTexture();

			// 将UTexture2D资源转换为RDG纹理并注册


			FRHITexture* InputTexture = Params.InputTexture->GetResource()->GetTextureRHI();
			FRDGTextureRef RDGSourceTexture = RegisterExternalTexture(
				GraphBuilder,
				InputTexture,
				TEXT("NeighborhoodBlurCS_InputTexture"));
			PassParameters->InputTexture = RDGSourceTexture;

			// Step 7: 设置其他Shader参数（随机种子）
			PassParameters->g_InvKernelSize = Params.g_InvKernelSize;

			// Step 8: 计算线程组数量
			// 根据渲染目标尺寸和线程组尺寸计算需要分发的线程组数量
			// kGolden2DGroupSize是UE推荐的2D计算最优线程组尺寸
			auto GroupCount = FComputeShaderUtils::GetGroupCount(
				FIntVector(Params.X, Params.Y, Params.Z),
				FComputeShaderUtils::kGolden2DGroupSize);

			// Step 9: 添加Compute Shader执行Pass
			// AddPass参数说明：
			//   - RDG_EVENT_NAME: RenderDoc事件名称
			//   - PassParameters: Shader参数
			//   - ERDGPassFlags::AsyncCompute: 异步计算Pass标志，允许与其他Pass并发执行
			//   - Lambda: Compute Shader执行回调
			GraphBuilder.AddPass(
				RDG_EVENT_NAME("ExecuteNeighborhoodBlurCS"),
				PassParameters,
				ERDGPassFlags::AsyncCompute,
				[&PassParameters, ComputeShader, GroupCount](FRHIComputeCommandList& RHICmdList)
				{
					// 调用FComputeShaderUtils::Dispatch执行Compute Shader
					FComputeShaderUtils::Dispatch(RHICmdList, ComputeShader, *PassParameters, GroupCount);
				});

			// Step 10: 添加结果复制Pass
			// 将临时纹理（Compute Shader输出）复制到外部RenderTarget
			// 注意：只有格式匹配时才能复制
			if (TargetTexture->Desc.Format == PF_B8G8R8A8)
			{
				// 使用AddCopyTexturePass添加纹理复制Pass
				// 参数：源纹理、目标纹理、复制信息
				AddCopyTexturePass(GraphBuilder, TmpTexture, TargetTexture, FRHICopyTextureInfo());
			}
			else
			{
#if WITH_EDITOR
				// 格式不匹配时，在编辑器中显示错误消息
				GEngine->AddOnScreenDebugMessage(
					(uint64)42145125184,
					6.f,
					FColor::Red,
					FString(TEXT("The provided render target has an incompatible format (Please change the RT format to: RGBA8).")));
#endif
			}
		}
		else
		{
#if WITH_EDITOR
			// Shader无效时，在编辑器中显示错误消息
			GEngine->AddOnScreenDebugMessage(
				(uint64)42145125184,
				6.f,
				FColor::Red,
				FString(TEXT("The compute shader has a problem.")));
#endif
			// 安全退出：避免在Shader无效时崩溃
		}
	}

	// Step 11: 执行渲染图
	// // 所有Pass构建完成后，调用Execute()提交到GPU命令队列
	// // RDG会自动处理资源依赖排序和内存管理
	GraphBuilder.Execute();
}
