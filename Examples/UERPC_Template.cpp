/**
 * UE5 RPC通用模板参数示例 - 实现文件
 * 
 * 本文件展示如何实现通用RPC参数系统的具体逻辑。
 * 包含RPC函数的具体实现、参数处理和网络同步逻辑。
 */

#include "UERPC_Template.h"
#include "Engine/Engine.h"
#include "Net/UnrealNetwork.h"

//==============================================================================
// AGenericRPCActor 实现
//==============================================================================

AGenericRPCActor::AGenericRPCActor()
{
	// 启用网络复制
	bReplicates = true;
	bAlwaysRelevant = true;  // 确保所有客户端都能接收到
	
	// 初始化变量
	RPCCallCount = 0;
	
	// 设置网络更新频率（优化网络带宽）
	NetUpdateFrequency = 10.0f;  // 每秒更新10次
	NetCullDistanceSquared = 1000000.0f;  // 100米内更新
}

//==============================================================================
// RPC函数实现
//==============================================================================

void AGenericRPCActor::ServerGenericRPC_Implementation(const FGenericRPCParam& Param, int32 CallerID)
{
	// 服务器端处理逻辑
	
	// 1. 验证参数有效性（已在_Validate中验证）
	UE_LOG(LogTemp, Log, TEXT("[Server] Received RPC from CallerID: %d"), CallerID);
	
	// 2. 处理参数
	ProcessGenericParam(Param, TEXT("Server"));
	
	// 3. 更新状态
	LastReceivedParam = Param;
	RPCCallCount++;
	
	// 4. 根据参数类型执行不同逻辑
	switch (Param.GetType())
	{
	case ERPCDatumType::Int32:
		{
			int32 Value;
			if (Param.GetInt(Value))
			{
				UE_LOG(LogTemp, Log, TEXT("[Server] Processing Int: %d"), Value);
				// 示例：根据整数值调整游戏状态
				// GameState->AdjustScore(Value);
			}
		}
		break;
		
	case ERPCDatumType::String:
		{
			FString Message;
			if (Param.GetString(Message))
			{
				UE_LOG(LogTemp, Log, TEXT("[Server] Processing String: %s"), *Message);
				// 示例：广播消息给所有客户端
				MulticastGenericRPC(FGenericRPCParam::MakeString(
					FString::Printf(TEXT("Server Echo: %s"), *Message)));
			}
		}
		break;
		
	case ERPCDatumType::Vector:
		{
			FVector Location;
			if (Param.GetVector(Location))
			{
				UE_LOG(LogTemp, Log, TEXT("[Server] Processing Vector: %s"), *Location.ToString());
				// 示例：验证位置合法性
				// if (IsValidLocation(Location)) { ... }
			}
		}
		break;
		
	default:
		UE_LOG(LogTemp, Warning, TEXT("[Server] Unhandled parameter type: %d"), (int32)Param.GetType());
		break;
	}
	
	// 5. 强制网络更新（如果需要）
	ForceNetUpdate();
}

bool AGenericRPCActor::ServerGenericRPC_Validate(const FGenericRPCParam& Param, int32 CallerID)
{
	// 参数验证逻辑（防止客户端作弊）
	
	// 1. 基本验证：参数不能为空
	if (Param.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("[Validation] Rejected: Empty parameter"));
		return false;
	}
	
	// 2. 根据CallerID验证权限
	// if (!IsValidCaller(CallerID)) return false;
	
	// 3. 根据参数类型进行特定验证
	switch (Param.GetType())
	{
	case ERPCDatumType::Int32:
		{
			int32 Value;
			Param.GetInt(Value);
			// 示例：验证整数范围
			if (Value < 0 || Value > 1000)
			{
				UE_LOG(LogTemp, Warning, TEXT("[Validation] Rejected: Int out of range: %d"), Value);
				return false;
			}
		}
		break;
		
	case ERPCDatumType::Vector:
		{
			FVector Location;
			Param.GetVector(Location);
			// 示例：验证位置是否在游戏边界内
			if (Location.Size() > 10000.0f)
			{
				UE_LOG(LogTemp, Warning, TEXT("[Validation] Rejected: Vector too large: %s"), *Location.ToString());
				return false;
			}
		}
		break;
		
	case ERPCDatumType::String:
		{
			FString Message;
			Param.GetString(Message);
			// 示例：验证字符串长度
			if (Message.Len() > 100)
			{
				UE_LOG(LogTemp, Warning, TEXT("[Validation] Rejected: String too long: %d chars"), Message.Len());
				return false;
			}
			
			// 示例：过滤非法字符
			if (Message.Contains(TEXT("作弊")) || Message.Contains(TEXT("hack")))
			{
				UE_LOG(LogTemp, Warning, TEXT("[Validation] Rejected: String contains forbidden words"));
				return false;
			}
		}
		break;
		
	default:
		// 其他类型默认通过验证
		break;
	}
	
	// 4. 频率限制验证（防止刷RPC）
	static TMap<int32, double> LastCallTime;
	double CurrentTime = GetWorld()->GetTimeSeconds();
	double& LastTime = LastCallTime.FindOrAdd(CallerID);
	
	if (CurrentTime - LastTime < 0.1f)  // 最小间隔0.1秒
	{
		UE_LOG(LogTemp, Warning, TEXT("[Validation] Rejected: RPC call too frequent"));
		return false;
	}
	
	LastTime = CurrentTime;
	
	// 所有验证通过
	return true;
}

void AGenericRPCActor::ClientGenericRPC_Implementation(const FGenericRPCParam& Param)
{
	// 客户端接收逻辑（只在此客户端执行）
	
	UE_LOG(LogTemp, Log, TEXT("[Client] Received RPC (Client-specific)"));
	
	// 处理参数
	ProcessGenericParam(Param, TEXT("Client"));
	
	// 更新本地状态
	LastReceivedParam = Param;
	
	// 示例：显示UI提示
	if (Param.GetType() == ERPCDatumType::String)
	{
		FString Message;
		if (Param.GetString(Message))
		{
			// 显示到屏幕
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(
					-1,  // 使用唯一ID
					5.0f,  // 显示5秒
					FColor::Green,
					FString::Printf(TEXT("Client Message: %s"), *Message)
				);
			}
		}
	}
}

void AGenericRPCActor::MulticastGenericRPC_Implementation(const FGenericRPCParam& Param)
{
	// 多播逻辑（在所有客户端执行）
	
	// 注意：服务器也会执行此函数（如果也在监听）
	bool bIsServer = HasAuthority();
	FString Context = bIsServer ? TEXT("Server(Multicast)") : TEXT("Client(Multicast)");
	
	UE_LOG(LogTemp, Log, TEXT("[%s] Received Multicast RPC"), *Context);
	
	// 处理参数
	ProcessGenericParam(Param, Context);
	
	// 更新状态（只在客户端更新）
	if (!bIsServer)
	{
		LastReceivedParam = Param;
	}
	
	// 示例：播放音效或视觉效果
	switch (Param.GetType())
	{
	case ERPCDatumType::Int32:
		// 根据整数值播放不同音效
		// PlaySoundBasedOnValue(Value);
		break;
		
	case ERPCDatumType::Vector:
		// 在指定位置生成特效
		{
			FVector Location;
			if (Param.GetVector(Location))
			{
				// SpawnEffectAtLocation(Location);
			}
		}
		break;
		
	default:
		break;
	}
}

//==============================================================================
// 参数处理函数实现
//==============================================================================

void AGenericRPCActor::ProcessGenericParam(const FGenericRPCParam& Param, const FString& Context)
{
	// 统一的参数处理逻辑
	
	UE_LOG(LogTemp, Log, TEXT("[%s] Processing parameter: %s"), 
		*Context, *Param.ToString());
	
	// 根据类型执行不同处理
	switch (Param.GetType())
	{
	case ERPCDatumType::Int32:
		{
			int32 Value;
			if (Param.GetInt(Value))
			{
				// 示例：整数处理逻辑
				UE_LOG(LogTemp, Verbose, TEXT("[%s] Integer value: %d"), *Context, Value);
			}
		}
		break;
		
	case ERPCDatumType::Float:
		{
			float Value;
			if (Param.GetFloat(Value))
			{
				// 示例：浮点数处理逻辑
				UE_LOG(LogTemp, Verbose, TEXT("[%s] Float value: %f"), *Context, Value);
			}
		}
		break;
		
	case ERPCDatumType::String:
		{
			FString Value;
			if (Param.GetString(Value))
			{
				// 示例：字符串处理逻辑
				UE_LOG(LogTemp, Verbose, TEXT("[%s] String value: %s"), *Context, *Value);
			}
		}
		break;
		
	case ERPCDatumType::Vector:
		{
			FVector Value;
			if (Param.GetVector(Value))
			{
				// 示例：向量处理逻辑
				UE_LOG(LogTemp, Verbose, TEXT("[%s] Vector value: %s"), *Context, *Value.ToString());
			}
		}
		break;
		
	case ERPCDatumType::Bool:
		{
			bool Value;
			if (Param.GetBool(Value))
			{
				// 示例：布尔值处理逻辑
				UE_LOG(LogTemp, Verbose, TEXT("[%s] Bool value: %s"), 
					*Context, Value ? TEXT("true") : TEXT("false"));
			}
		}
		break;
		
	default:
		UE_LOG(LogTemp, Warning, TEXT("[%s] Unknown parameter type: %d"), 
			*Context, (int32)Param.GetType());
		break;
	}
}

//==============================================================================
// 网络复制配置
//==============================================================================

void AGenericRPCActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	// 设置变量的网络复制规则
	
	// LastReceivedParam: 复制给所有客户端
	DOREPLIFETIME(AGenericRPCActor, LastReceivedParam);
	
	// RPCCallCount: 复制给所有客户端（条件复制示例）
	DOREPLIFETIME_CONDITION(AGenericRPCActor, RPCCallCount, COND_SimulatedOnly);
}

//==============================================================================
// 辅助函数实现
//==============================================================================

// 注意：FGenericRPCHelper的静态函数已在头文件中实现（内联）

//==============================================================================
// 使用示例和最佳实践
//==============================================================================

/**
 * 实际使用示例：
 * 
 * 1. 在GameMode中发送全局消息：
 *
 * void AMyGameMode::StartGame()
 * {
 *     // 找到所有GenericRPCActor实例
 *     for (TActorIterator<AGenericRPCActor> It(GetWorld()); It; ++It)
 *     {
 *         AGenericRPCActor* Actor = *It;
 *         if (Actor && Actor->HasAuthority())
 *         {
 *             // 发送开始游戏消息
 *             Actor->MulticastGenericRPC(
 *                 FGenericRPCParam::MakeString(TEXT("Game Started!"))
 *             );
 *         }
 *     }
 * }
 *
 * 2. 玩家发送位置更新：
 *
 * void AMyPlayerController::SendPositionUpdate()
 * {
 *     AGenericRPCActor* RpcActor = GetRpcActor();
 *     if (RpcActor && !RpcActor->HasAuthority())
 *     {
 *         // 客户端发送位置给服务器
 *         FGenericRPCParam Param = FGenericRPCParam::MakeVector(
 *             GetPawn()->GetActorLocation()
 *         );
 *         RpcActor->ServerGenericRPC(Param, GetPlayerID());
 *     }
 * }
 *
 * 3. 服务器验证并广播：
 *
 * void AGenericRPCActor::ServerGenericRPC_Implementation(...)
 * {
 *     // ... 处理逻辑 ...
 *     
 *     // 验证通过后广播给其他玩家
 *     if (Param.GetType() == ERPCDatumType::Vector)
 *     {
 *         FVector Location;
 *         Param.GetVector(Location);
 *         
 *         // 创建简化版本的位置信息（减少网络带宽）
 *         FGenericRPCParam BroadcastParam = FGenericRPCParam::MakeVector(
 *             FVector(
 *                 FMath::GridSnap(Location.X, 100.0f),  // 100单位网格对齐
 *                 FMath::GridSnap(Location.Y, 100.0f),
 *                 Location.Z
 *             )
 *         );
 *         
 *         // 广播给所有客户端（除了发送者）
 *         MulticastGenericRPC(BroadcastParam);
 *     }
 * }
 *
 * 性能优化提示：
 * 1. 使用条件复制减少网络流量
 * 2. 对Vector等类型进行量化压缩
 * 3. 实现频率限制防止RPC滥用
 * 4. 使用Reliable RPC时注意带宽消耗
 */