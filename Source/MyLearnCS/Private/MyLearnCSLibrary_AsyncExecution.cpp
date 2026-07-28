// Fill out your copyright notice in the Description page of Project Settings.

/**
 * 本文件实现Compute Shader的核心调度逻辑
 * 包含：自定义全局Shader类定义、RDG渲染图构建、Compute Shader执行流程
 * 使用UE5的Render Dependency Graph(RDG)系统管理GPU资源依赖
 */

#include "MyLearnCSLibrary_AsyncExecution.h"

#include "GlobalShader.h"
#include "MaterialShader.h"
#include "ShaderParameterStruct.h"
#include "RenderGraphResources.h"
#include "RenderGraphUtils.h"
#include "RenderGraphBuilder.h"
#include "RenderTargetPool.h"

// Compute Shader线程组尺寸定义（每个线程组的线程数量）
#define NUM_THREADS_PER_GROUP_DIMENSION_X 32  ///< X方向每个线程组的线程数
#define NUM_THREADS_PER_GROUP_DIMENSION_Y 32  ///< Y方向每个线程组的线程数
#define NUM_THREADS_PER_GROUP_DIMENSION_Z 1   ///< Z方向每个线程组的线程数（2D纹理通常为1）

// 统计信息声明
DECLARE_STATS_GROUP(TEXT("MyLearnCS"), STATGROUP_MyLearnCS, STATCAT_Advanced);
DECLARE_CYCLE_STAT(TEXT("MyLearnCS Execute"), STAT_MyLearnCS_Execute, STATGROUP_MyLearnCS);

/**
 * 自定义全局Compute Shader类
 * 继承自FGlobalShader，实现Voronoi图案生成的GPU计算逻辑
 * 对应HLSL文件：/MyLearnCS/MyLearnCS.usf中的MainComputeShader函数
 */
class FMyLearnCS : public FGlobalShader
{ 
public:
	// 声明Shader类型为Global Compute Shader
	DECLARE_SHADER_TYPE(FMyLearnCS, Global);
	
	// 使用参数结构体宏，定义Shader参数绑定
	SHADER_USE_PARAMETER_STRUCT(FMyLearnCS, FGlobalShader);

	/**
	 * Compute Shader参数结构体
	 * 定义Shader绑定的所有资源参数，通过RDG系统传递
	 */
	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER_RDG_TEXTURE_UAV(RWTexture2D, RenderTarget)  ///< 输出纹理UAV（无序访问视图），用于写入计算结果
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, InputTexture)        ///< 输入纹理SRV（着色器资源视图），用于读取输入数据
		SHADER_PARAMETER(float, Seed)                                ///< 随机种子参数，控制Voronoi图案生成
	END_SHADER_PARAMETER_STRUCT()

public:
	/**
	 * 决定是否编译此Shader变体
	 * @param Parameters 编译参数
	 * @return 总是返回true，表示编译所有变体
	 */
	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return true;
	}

	/**
	 * 修改编译环境，预定义宏和编译设置
	 * 将C++中的线程组尺寸定义传递给HLSL代码
	 * @param Parameters 编译参数
	 * @param OutEnvironment 输出编译环境设置
	 */
	static inline void ModifyCompilationEnvironment(const FGlobalShaderPermutationParameters& Parameters, FShaderCompilerEnvironment& OutEnvironment)
	{
		// 调用基类设置
		FGlobalShader::ModifyCompilationEnvironment(Parameters, OutEnvironment);

		// 通过预处理器定义将线程组尺寸传递给HLSL代码
		// 这样在C++中修改尺寸时，HLSL代码也会自动使用新的定义
		OutEnvironment.SetDefine(TEXT("THREADGROUPSIZE_X"), NUM_THREADS_PER_GROUP_DIMENSION_X);
		OutEnvironment.SetDefine(TEXT("THREADGROUPSIZE_Y"), NUM_THREADS_PER_GROUP_DIMENSION_Y);
		OutEnvironment.SetDefine(TEXT("THREADGROUPSIZE_Z"), NUM_THREADS_PER_GROUP_DIMENSION_Z);
	}
};

IMPLEMENT_GLOBAL_SHADER(FMyLearnCS, "/MyLearnCS/MyLearnCS.usf", "MainComputeShader", SF_Compute);


/**
 * 渲染线程调度函数 - RDG渲染图构建与Compute Shader执行
 * 
 * 执行流程：
 * 1. 创建FRDGBuilder构建渲染依赖图
 * 2. 创建/注册RDG纹理资源（临时纹理和外部纹理）
 * 3. 分配Pass参数并绑定资源
 * 4. 添加Compute Shader执行Pass
 * 5. 添加结果复制Pass（临时纹理→外部RenderTarget）
 * 6. 执行渲染图
 * 
 * @param RHICmdList RHI命令列表，GPU命令提交队列
 * @param Params Compute Shader调度参数（包含输入纹理、输出目标、随机种子等）
 */
void FMyLearnCSInterface::DispatchRenderThread(FRHICommandListImmediate& RHICmdList, FMyLearnCSParameters Params)
{
	// Step 1: 创建RDG渲染图构建器
	// FRDGBuilder是UE5 RDG系统的核心类，负责管理渲染Pass的依赖关系和资源生命周期
	FRDGBuilder GraphBuilder(RHICmdList);

	{
		// 性能统计：记录此代码块的CPU耗时
		SCOPE_CYCLE_COUNTER(STAT_MyLearnCS_Execute);
		
		// GPU性能统计声明
		DECLARE_GPU_STAT(MyLearnCS);
		
		// RDG事件作用域：在RenderDoc/PIX中显示为命名的GPU事件
		RDG_EVENT_SCOPE(GraphBuilder, "MyLearnCS");
		
		// GPU统计作用域：绑定GPU统计信息收集
		RDG_GPU_STAT_SCOPE(GraphBuilder, MyLearnCS);

		// Step 2: 获取Compute Shader实例
		// FPermutationDomain用于处理Shader变体（不同配置组合）
		typename FMyLearnCS::FPermutationDomain PermutationVector;

		// 从全局ShaderMap获取对应特性等级的Compute Shader实例
		TShaderMapRef<FMyLearnCS> ComputeShader(GetGlobalShaderMap(GMaxRHIFeatureLevel), PermutationVector);

		// 检查Shader是否有效（已编译且可用）
		bool bIsShaderValid = ComputeShader.IsValid();

		if (bIsShaderValid)
		{
			// Step 3: 分配Pass参数结构
			// 在RDG堆上分配Shader参数结构，用于绑定UAV/SRV等资源
			FMyLearnCS::FParameters* PassParameters = GraphBuilder.AllocParameters<FMyLearnCS::FParameters>();

			// Step 4: 创建RDG临时纹理
			// 临时纹理用于Compute Shader中间计算结果
			// 参数说明：
			//   - 尺寸：与RenderTarget相同
			//   - 格式：PF_B8G8R8A8 (8bit RGBA)
			//   - ClearValue：白色清空值
			//   - Flags：可渲染目标、可Shader资源、可UAV访问
			FRDGTextureDesc Desc(FRDGTextureDesc::Create2D(
				Params.RenderTarget->GetSizeXY(), 
				PF_B8G8R8A8, 
				FClearValueBinding::White, 
				TexCreate_RenderTargetable | TexCreate_ShaderResource | TexCreate_UAV));
			
			// 创建临时纹理，名为"MyLearnCS_TempTexture"
			FRDGTextureRef TmpTexture = GraphBuilder.CreateTexture(Desc, TEXT("MyLearnCS_TempTexture"));

			// Step 5: 注册外部纹理（渲染目标）
			// 将引擎的FRenderTarget资源注册到RDG系统，使其可以被RDG Pass使用
			// RegisterExternalTexture用于引入外部创建的资源（如GameThread的RenderTarget）
			FRDGTextureRef TargetTexture = RegisterExternalTexture(
				GraphBuilder, 
				Params.RenderTarget->GetRenderTargetTexture(), 
				TEXT("MyLearnCS_RT"));

			// 为临时纹理创建UAV（无序访问视图），绑定到Pass参数
			PassParameters->RenderTarget = GraphBuilder.CreateUAV(TmpTexture);

			// Step 6: 注册输入纹理
			// 将UTexture2D资源转换为RDG纹理并注册
			FRHITexture* InputTexture = Params.InputTexture->GetResource()->GetTextureRHI();
			FRDGTextureRef RDGSourceTexture = RegisterExternalTexture(
				GraphBuilder, 
				InputTexture, 
				TEXT("MyLearnCS_InputTexture"));
			PassParameters->InputTexture = RDGSourceTexture;

			// Step 7: 设置其他Shader参数（随机种子）
			PassParameters->Seed = Params.Seed;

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
				RDG_EVENT_NAME("ExecuteExampleComputeShader"),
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
	// 所有Pass构建完成后，调用Execute()提交到GPU命令队列
	// RDG会自动处理资源依赖排序和内存管理
	GraphBuilder.Execute();
}
