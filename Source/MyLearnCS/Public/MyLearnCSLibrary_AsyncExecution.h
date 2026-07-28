// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "GenericPlatform/GenericPlatformMisc.h"
#include "Engine/TextureRenderTarget2D.h"
//#include "Rendering/RenderTargetInterface.h"
#include "MyLearnCSLibrary_AsyncExecution.generated.h"

/**
 * 本项目是一个UE5插件，通过Compute Shader实现Voronoi图案生成
 * 主要功能：将输入纹理转换为Voronoi噪声图案输出到RenderTarget
 * 核心组件：异步Compute Shader调度系统 + RDG(Render Dependency Graph)渲染图
 */

/**
 * Compute Shader调度参数结构体
 * 包含执行Compute Shader所需的所有输入参数
 */
struct FMyLearnCSParameters
{
	int X;                      ///< X轴线程组数量（通常对应渲染目标的宽度）
	int Y;                      ///< Y轴线程组数量（通常对应渲染目标的高度）
	int Z;                      ///< Z轴线程组数量（通常为1，用于2D纹理）

	UTexture2D* InputTexture;   ///< 输入纹理，Compute Shader将读取此纹理数据
	float Seed;                 ///< 随机种子，用于生成不同的Voronoi图案

	FRenderTarget* RenderTarget; ///< 渲染目标资源，Compute Shader输出将写入此目标

	/**
	 * 构造函数
	 * @param x X轴线程组数量
	 * @param y Y轴线程组数量
	 * @param z Z轴线程组数量
	 */
	FMyLearnCSParameters(int x, int y, int z)
		: X(x)
		, Y(y)
		, Z(z)
	{
	}
};

/**
 * Compute Shader调度接口类
 * 负责处理线程安全的Compute Shader调度，自动判断当前线程环境
 * 如果当前在渲染线程则直接执行，否则通过ENQUEUE_RENDER_COMMAND提交到渲染线程
 */
class MYLEARNCS_API FMyLearnCSInterface
{
public:
	/**
	 * 主调度函数 - 自动选择线程调度方式
	 * 根据当前线程自动选择在渲染线程直接执行或提交到渲染线程
	 * @param Params Compute Shader执行参数
	 */
	static void Dispatch(FMyLearnCSParameters Params)
	{
		if (IsInRenderingThread())
		{
			// 当前已在渲染线程，直接执行
			DispatchRenderThread(GetImmediateCommandList_ForRenderCommand(), Params);
		}
		else
		{
			// 当前在游戏线程，提交到渲染线程执行
			DispatchGameThread(Params);
		}
	}

	/**
	 * 渲染线程执行函数 - 实际的Compute Shader调度实现
	 * 在渲染线程中执行，构建RDG图并调度Compute Shader
	 * @param RHICmdList RHI命令列表，用于提交GPU命令
	 * @param Params Compute Shader执行参数
	 */
	static void DispatchRenderThread(
		FRHICommandListImmediate& RHICmdList,
		FMyLearnCSParameters Params
	);

	/**
	 * 游戏线程调度函数 - 将任务提交到渲染线程
	 * 通过ENQUEUE_RENDER_COMMAND将任务从游戏线程提交到渲染线程
	 * @param Params Compute Shader执行参数
	 */
	static void DispatchGameThread(
		FMyLearnCSParameters Params
	)
	{
		ENQUEUE_RENDER_COMMAND(SceneDrawCompletion)(
			[Params](FRHICommandListImmediate& RHICmdList)
			{
				DispatchRenderThread(RHICmdList, Params);
			});
	}
};

/**
 * 蓝图异步Compute Shader执行节点
 * 提供蓝图接口，允许在蓝图中调用Compute Shader生成Voronoi图案
 * 继承自UBlueprintAsyncActionBase，支持异步执行
 */
UCLASS()
class MYLEARNCS_API UMyLearnCSLibrary_AsyncExecution : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()
public:
	/**
	 * 异步节点激活函数 - 当蓝图节点执行时调用
	 * 设置Compute Shader参数并启动调度
	 */
	virtual void Activate() override
	{
		//InputTexture->SetForceMipLevelsToBeResident(30.0f);
		//InputTexture->WaitForStreaming();

		// 创建调度参数结构体并设置随机种子
		FMyLearnCSParameters Params(RT->SizeX, RT->SizeY, 1);
		Params.RenderTarget = RT->GameThread_GetRenderTargetResource();
		Params.Seed = Seed;
		Params.InputTexture = InputTexture;

		// 调度Compute Shader并等待完成
		FMyLearnCSInterface::Dispatch(Params);
	}
	
	/**
	 * 蓝图可调用函数 - 执行Material RT Compute Shader
	 * 在蓝图中创建异步节点，触发Compute Shader执行
	 * 
	 * @param WorldContextObject 世界上下文对象，用于获取游戏实例
	 * @param RT 渲染目标，Compute Shader输出将写入此目标
	 * @param InputTexture 输入纹理，Compute Shader读取此纹理数据
	 * @param Seed 随机种子，控制生成的Voronoi图案
	 * @return 异步执行节点对象
	 */
	UFUNCTION(BlueprintCallable, meta = (BlueprintInternalUseOnly = "true", Category = "ComputeShader", WorldContext = "WorldContextObject"))
	static UMyLearnCSLibrary_AsyncExecution* ExecuteMaterialRTComputeShader(
		UObject* WorldContextObject, 
		UTextureRenderTarget2D* RT, 
		UTexture2D* InputTexture, 
		float Seed) 
	{
		UMyLearnCSLibrary_AsyncExecution* Action = NewObject<UMyLearnCSLibrary_AsyncExecution>();
		Action->RT = RT;
		Action->InputTexture = InputTexture;
		Action->Seed = Seed;
		Action->RegisterWithGameInstance(WorldContextObject);

		return Action;
	}
	
public:
	UPROPERTY()
	TObjectPtr<UTextureRenderTarget2D> RT;    ///< 渲染目标，Compute Shader输出目标

	UPROPERTY()
	TObjectPtr<UTexture2D> InputTexture;      ///< 输入纹理，Compute Shader读取源

	UPROPERTY()
	float Seed;                    ///< 随机种子，控制图案生成
};
