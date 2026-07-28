/**
 * UE5 RPC通用模板参数示例
 * 
 * 说明：
 * 本文件演示如何在UE5中创建通用的RPC（远程过程调用）参数传递系统。
 * 由于UE5的UFUNCTION宏不支持模板函数，我们需要使用USTRUCT来创建通用的参数容器。
 * 
 * 核心思想：
 * 1. 创建包含多种数据类型支持的USTRUCT
 * 2. 使用枚举标识存储的数据类型
 * 3. 通过类型安全的getter/setter访问数据
 * 4. 在网络复制的Actor中使用这些结构体
 * 
 * 应用场景：
 * - 需要传递不同类型参数的RPC调用
 * - 减少多个相似RPC函数的重复定义
 * - 动态参数类型的网络通信
 */

#pragma once

#include "CoreMinimal.h"
#include "UERPC_Template.generated.h"

//==============================================================================
// 数据类型枚举
//==============================================================================

/**
 * 支持的RPC参数类型枚举
 * 用于标识GenericRPCParam中存储的数据类型
 */
UENUM(BlueprintType)
enum class ERPCDatumType : uint8
{
	None        UMETA(DisplayName = "无"),
	Int32       UMETA(DisplayName = "整数"),
	Float       UMETA(DisplayName = "浮点数"),
	String      UMETA(DisplayName = "字符串"),
	Vector      UMETA(DisplayName = "向量"),
	Bool        UMETA(DisplayName = "布尔值"),
	// 可根据需要扩展其他类型
};

//==============================================================================
// 通用RPC参数结构体
//==============================================================================

/**
 * 通用RPC参数结构体
 * 支持多种数据类型的网络传输
 * 
 * 设计要点：
 * 1. 使用枚举标识当前存储的数据类型
 * 2. 为每种类型提供独立的存储字段
 * 3. 提供类型安全的访问接口
 * 4. 支持蓝图和C++使用
 */
USTRUCT(BlueprintType)
struct MYLEARNCS_API FGenericRPCParam
{
	GENERATED_BODY()

public:
	/** 默认构造函数 */
	FGenericRPCParam()
		: Type(ERPCDatumType::None)
		, IntValue(0)
		, FloatValue(0.0f)
		, BoolValue(false)
	{}

	//==========================================================================
	// 便捷构造函数（按类型）
	//==========================================================================

	/** 整数参数构造函数 */
	static FGenericRPCParam MakeInt(int32 Value)
	{
		FGenericRPCParam Param;
		Param.SetInt(Value);
		return Param;
	}

	/** 浮点数参数构造函数 */
	static FGenericRPCParam MakeFloat(float Value)
	{
		FGenericRPCParam Param;
		Param.SetFloat(Value);
		return Param;
	}

	/** 字符串参数构造函数 */
	static FGenericRPCParam MakeString(const FString& Value)
	{
		FGenericRPCParam Param;
		Param.SetString(Value);
		return Param;
	}

	/** 向量参数构造函数 */
	static FGenericRPCParam MakeVector(const FVector& Value)
	{
		FGenericRPCParam Param;
		Param.SetVector(Value);
		return Param;
	}

	/** 布尔值参数构造函数 */
	static FGenericRPCParam MakeBool(bool Value)
	{
		FGenericRPCParam Param;
		Param.SetBool(Value);
		return Param;
	}

	//==========================================================================
	// Setter方法（设置参数值）
	//==========================================================================

	/** 设置整数参数 */
	void SetInt(int32 Value)
	{
		Type = ERPCDatumType::Int32;
		IntValue = Value;
	}

	/** 设置浮点数参数 */
	void SetFloat(float Value)
	{
		Type = ERPCDatumType::Float;
		FloatValue = Value;
	}

	/** 设置字符串参数 */
	void SetString(const FString& Value)
	{
		Type = ERPCDatumType::String;
		StringValue = Value;
	}

	/** 设置向量参数 */
	void SetVector(const FVector& Value)
	{
		Type = ERPCDatumType::Vector;
		VectorValue = Value;
	}

	/** 设置布尔值参数 */
	void SetBool(bool Value)
	{
		Type = ERPCDatumType::Bool;
		BoolValue = Value;
	}

	//==========================================================================
	// Getter方法（获取参数值）
	//==========================================================================

	/** 获取整数参数（带类型检查） */
	bool GetInt(int32& OutValue) const
	{
		if (Type == ERPCDatumType::Int32)
		{
			OutValue = IntValue;
			return true;
		}
		return false;
	}

	/** 获取浮点数参数（带类型检查） */
	bool GetFloat(float& OutValue) const
	{
		if (Type == ERPCDatumType::Float)
		{
			OutValue = FloatValue;
			return true;
		}
		return false;
	}

	/** 获取字符串参数（带类型检查） */
	bool GetString(FString& OutValue) const
	{
		if (Type == ERPCDatumType::String)
		{
			OutValue = StringValue;
			return true;
		}
		return false;
	}

	/** 获取向量参数（带类型检查） */
	bool GetVector(FVector& OutValue) const
	{
		if (Type == ERPCDatumType::Vector)
		{
			OutValue = VectorValue;
			return true;
		}
		return false;
	}

	/** 获取布尔值参数（带类型检查） */
	bool GetBool(bool& OutValue) const
	{
		if (Type == ERPCDatumType::Bool)
		{
			OutValue = BoolValue;
			return true;
		}
		return false;
	}

	//==========================================================================
	// 查询方法
	//==========================================================================

	/** 获取参数类型 */
	ERPCDatumType GetType() const { return Type; }

	/** 检查是否为空参数 */
	bool IsNone() const { return Type == ERPCDatumType::None; }

	/** 获取字符串表示（用于调试） */
	FString ToString() const
	{
		switch (Type)
		{
		case ERPCDatumType::Int32:
			return FString::Printf(TEXT("Int: %d"), IntValue);
		case ERPCDatumType::Float:
			return FString::Printf(TEXT("Float: %f"), FloatValue);
		case ERPCDatumType::String:
			return FString::Printf(TEXT("String: %s"), *StringValue);
		case ERPCDatumType::Vector:
			return FString::Printf(TEXT("Vector: %s"), *VectorValue.ToString());
		case ERPCDatumType::Bool:
			return FString::Printf(TEXT("Bool: %s"), BoolValue ? TEXT("true") : TEXT("false"));
		default:
			return TEXT("None");
		}
	}

	//==========================================================================
	// 网络序列化（重要！确保客户端-服务器数据一致）
	//==========================================================================

	/** 网络序列化函数 */
	bool NetSerialize(FArchive& Ar, class UPackageMap* Map, bool& bOutSuccess)
	{
		// 序列化类型枚举
		Ar << Type;

		// 根据类型序列化对应数据
		switch (Type)
		{
		case ERPCDatumType::Int32:
			Ar << IntValue;
			break;
		case ERPCDatumType::Float:
			Ar << FloatValue;
			break;
		case ERPCDatumType::String:
			Ar << StringValue;
			break;
		case ERPCDatumType::Vector:
			Ar << VectorValue;
			break;
		case ERPCDatumType::Bool:
			Ar << BoolValue;
			break;
		default:
			// 无数据
			break;
		}

		bOutSuccess = true;
		return true;
	}

	// 声明为网络可序列化
	template<class T>
	friend T& operator<<(T& Ar, FGenericRPCParam& Param)
	{
		bool bSuccess = false;
		Param.NetSerialize(Ar, nullptr, bSuccess);
		return Ar;
	}

public:
	/** 当前存储的数据类型 */
	UPROPERTY()
	ERPCDatumType Type;

	/** 整数值存储 */
	UPROPERTY()
	int32 IntValue;

	/** 浮点数值存储 */
	UPROPERTY()
	float FloatValue;

	/** 字符串值存储 */
	UPROPERTY()
	FString StringValue;

	/** 向量值存储 */
	UPROPERTY()
	FVector VectorValue;

	/** 布尔值存储 */
	UPROPERTY()
	bool BoolValue;
};

// 模板特化，使FGenericRPCParam支持网络序列化
template<>
struct TStructOpsTypeTraits<FGenericRPCParam> : public TStructOpsTypeTraitsBase2<FGenericRPCParam>
{
	enum
	{
		WithNetSerializer = true,  // 启用网络序列化
	};
};

//==============================================================================
// 通用RPC函数示例
//==============================================================================

/**
 * 示例Actor：演示如何使用通用RPC参数
 * 
 * 使用场景：
 * 1. 客户端调用ServerRPC，传递通用参数
 * 2. 服务器处理参数并广播给所有客户端
 * 3. 客户端根据参数类型执行不同逻辑
 */
UCLASS()
class MYLEARNCS_API AGenericRPCActor : public AActor
{
	GENERATED_BODY()

public:
	AGenericRPCActor();

	//==========================================================================
	// RPC函数声明
	//==========================================================================

	/**
	 * 服务器RPC：客户端调用，在服务器执行
	 * 
	 * 参数说明：
	 * @param Param 通用参数，可包含任意支持的类型
	 * @param CallerID 调用者标识（可选）
	 * 
	 * 网络标志：
	 * - Server: 只在服务器执行
	 * - Reliable: 可靠传输（保证到达）
	 * - WithValidation: 包含参数验证
	 */
	UFUNCTION(Server, Reliable, WithValidation)
	void ServerGenericRPC(const FGenericRPCParam& Param, int32 CallerID = 0);

	/**
	 * 客户端RPC：服务器调用，在特定客户端执行
	 */
	UFUNCTION(Client, Reliable)
	void ClientGenericRPC(const FGenericRPCParam& Param);

	/**
	 * 多播RPC：服务器调用，在所有客户端执行
	 */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastGenericRPC(const FGenericRPCParam& Param);

protected:
	//==========================================================================
	// RPC函数实现（实际执行逻辑）
	//==========================================================================

	/** ServerGenericRPC的实际实现 */
	void ServerGenericRPC_Implementation(const FGenericRPCParam& Param, int32 CallerID);

	/** ServerGenericRPC的参数验证 */
	bool ServerGenericRPC_Validate(const FGenericRPCParam& Param, int32 CallerID);

	/** ClientGenericRPC的实际实现 */
	void ClientGenericRPC_Implementation(const FGenericRPCParam& Param);

	/** MulticastGenericRPC的实际实现 */
	void MulticastGenericRPC_Implementation(const FGenericRPCParam& Param);

	//==========================================================================
	// 参数处理函数
	//==========================================================================

	/** 处理通用参数（根据类型执行不同逻辑） */
	void ProcessGenericParam(const FGenericRPCParam& Param, const FString& Context);

private:
	/** 上次接收到的参数（用于演示） */
	UPROPERTY(Replicated)
	FGenericRPCParam LastReceivedParam;

	/** 调用计数器 */
	UPROPERTY(Replicated)
	int32 RPCCallCount;
};

//==============================================================================
// 通用RPC辅助函数
//==============================================================================

/**
 * 通用RPC辅助类
 * 提供创建和处理通用RPC参数的便捷方法
 */
class MYLEARNCS_API FGenericRPCHelper
{
public:
	/**
	 * 发送整数参数到服务器
	 * @param Actor 发送者Actor（必须有网络权限）
	 * @param Value 整数值
	 */
	static void SendIntToServer(AActor* Actor, int32 Value)
	{
		if (Actor && Actor->HasAuthority())
		{
			// 服务器直接处理
			if (auto* RPCActor = Cast<AGenericRPCActor>(Actor))
			{
				RPCActor->ServerGenericRPC(FGenericRPCParam::MakeInt(Value));
			}
		}
		else if (Actor)
		{
			// 客户端调用服务器RPC
			if (auto* RPCActor = Cast<AGenericRPCActor>(Actor))
			{
				RPCActor->ServerGenericRPC(FGenericRPCParam::MakeInt(Value));
			}
		}
	}

	/**
	 * 发送字符串参数到所有客户端
	 * @param Actor 发送者Actor（必须有网络权限）
	 * @param Message 字符串消息
	 */
	static void SendStringToAllClients(AActor* Actor, const FString& Message)
	{
		if (Actor && Actor->HasAuthority())
		{
			if (auto* RPCActor = Cast<AGenericRPCActor>(Actor))
			{
				RPCActor->MulticastGenericRPC(FGenericRPCParam::MakeString(Message));
			}
		}
	}

	// ... 可根据需要添加更多辅助函数
};

//==============================================================================
// 使用示例代码（通常在.cpp文件中实现）
//==============================================================================

/**
 * 使用示例伪代码：
 *
 * // 1. 客户端调用服务器RPC
 * AGenericRPCActor* MyActor = GetMyActor();
 * if (MyActor && !MyActor->HasAuthority())
 * {
 *     // 客户端发送位置信息
 *     FGenericRPCParam Param = FGenericRPCParam::MakeVector(GetPlayerLocation());
 *     MyActor->ServerGenericRPC(Param, PlayerID);
 * }
 *
 * // 2. 服务器广播消息给所有客户端
 * if (MyActor && MyActor->HasAuthority())
 * {
 *     FGenericRPCParam Param = FGenericRPCParam::MakeString(TEXT("Game Started!"));
 *     MyActor->MulticastGenericRPC(Param);
 * }
 *
 * // 3. 处理接收到的参数
 * void AGenericRPCActor::ProcessGenericParam(const FGenericRPCParam& Param, const FString& Context)
 * {
 *     switch (Param.GetType())
 *     {
 *     case ERPCDatumType::Vector:
 *         FVector Location;
 *         if (Param.GetVector(Location))
 *         {
 *             UE_LOG(LogTemp, Log, TEXT("%s: Received location %s"), *Context, *Location.ToString());
 *         }
 *         break;
 *     case ERPCDatumType::String:
 *         FString Message;
 *         if (Param.GetString(Message))
 *         {
 *             UE_LOG(LogTemp, Log, TEXT("%s: Received message: %s"), *Context, *Message);
 *         }
 *         break;
 *     // ... 处理其他类型
 *     }
 * }
 */