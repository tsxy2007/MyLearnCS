// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GenericPlatform/GenericPlatformMisc.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "MyNGCSLibrary_AsyncExecution.generated.h"


struct FMyNGCSParameters
{
	int X;                      ///< X轴线程组数量（通常对应渲染目标的宽度）
	int Y;                      ///< Y轴线程组数量（通常对应渲染目标的高度）
	int Z;                      ///< Z轴线程组数量（通常为1，用于2D纹理）

	UTexture2D* InputTexture;
	FRenderTarget* OutputTexture;
	FUintVector2 g_TextureDim;
	float g_InvKernelSize;

	FMyNGCSParameters(int x, int y, int z)
		: X(x)
		, Y(y)
		, Z(z)
	{

	}
};

class MYLEARNCS_API FMNGCSInterface
{
public:

	/**
	 * 主调度函数 - 自动选择线程调度方式
	 * 根据当前线程自动选择在渲染线程直接执行或提交到渲染线程
	 * @param Params Compute Shader执行参数
	 */
	static void Dispatch(FMyNGCSParameters Params)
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
	 * 渲染线程执行函数 - 在渲染线程中执行Compute Shader
	 * @param RHICmdList 渲染命令列表，用于提交GPU命令
	 * @param Params Compute Shader执行参数
	 */
	static void DispatchRenderThread(
		FRHICommandListImmediate& RHICmdList,
		FMyNGCSParameters Params
	);

	static void DispatchGameThread(
		FMyNGCSParameters Params
	)
	{
		ENQUEUE_RENDER_COMMAND(MNGCSDrawCompletion)(
			[Params](FRHICommandListImmediate& RHICmdList)
			{
				DispatchRenderThread(RHICmdList, Params);
			});
	}
};

/**
 * 
 */
UCLASS()
class MYLEARNCS_API UMyNGCSLibrary_AsyncExecution : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()
	
public:
	virtual void Activate() override
	{
		FMyNGCSParameters Params(RT->SizeX, RT->SizeY, 1); // 示例线程组数量，实际使用时应根据需求设置
		Params.InputTexture = InputTexture;
		Params.OutputTexture = RT->GameThread_GetRenderTargetResource();
		Params.g_TextureDim = FUintVector2(RT->SizeX,RT->SizeY);
		Params.g_InvKernelSize = g_InvKernelSize;
		FMNGCSInterface::Dispatch(Params);
	}

	UFUNCTION(BlueprintCallable, meta = (BlueprintInternalUseOnly = "true", Category = "ComputeShader", WorldContext = "WorldContextObject"))
	static UMyNGCSLibrary_AsyncExecution* ExecuteNGRTComputeShader(
		UObject* WorldContextObject,
		UTextureRenderTarget2D* RT,
		UTexture2D* InputTexture,
		float InvKernelSize)
	{
		UMyNGCSLibrary_AsyncExecution* Action = NewObject<UMyNGCSLibrary_AsyncExecution>();
		Action->RT = RT;
		Action->InputTexture = InputTexture;
		Action->g_InvKernelSize = InvKernelSize;
		Action->RegisterWithGameInstance(WorldContextObject);

		return Action;
	}
public:
	UPROPERTY()
	TObjectPtr<UTexture2D> InputTexture;

	UPROPERTY()
	TObjectPtr<UTextureRenderTarget2D> RT;

	UPROPERTY()
	float g_InvKernelSize;
};
