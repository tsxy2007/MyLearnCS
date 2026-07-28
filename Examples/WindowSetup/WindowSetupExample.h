/**
 * UE5 窗口大小与位置设置示例
 * 
 * 本文件展示多种在UE5中设置窗口大小和位置的方法：
 * 1. 命令行参数启动
 * 2. GameInstance初始化时设置
 * 3. PlayerController中动态调整
 * 4. 运行时控制台命令
 * 5. 配置文件设置
 * 
 * 适用场景：
 * - 打包后的.exe程序启动参数控制
 * - 开发时编辑器窗口设置
 * - 多显示器环境窗口定位
 * - 固定分辨率应用程序
 */

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Engine/Engine.h"
#include "WindowSetupExample.generated.h"

//==============================================================================
// 窗口设置命令行参数常量
//==============================================================================

/**
 * 窗口设置相关的命令行参数常量
 * 在启动.exe时使用这些参数控制窗口行为
 */
namespace WindowLaunchArgs
{
	/** 窗口宽度参数：-WinWidth=1920 */
	static const FString WinWidth = TEXT("WinWidth");
	
	/** 窗口高度参数：-WinHeight=1080 */
	static const FString WinHeight = TEXT("WinHeight");
	
	/** 窗口X坐标参数：-WinX=100 */
	static const FString WinX = TEXT("WinX");
	
	/** 窗口Y坐标参数：-WinY=100 */
	static const FString WinY = TEXT("WinY");
	
	/** 窗口模式参数：-WindowMode=Windowed/Fullscreen/Borderless */
	static const FString WindowMode = TEXT("WindowMode");
	
	/** 窗口置顶参数：-AlwaysOnTop */
	static const FString AlwaysOnTop = TEXT("AlwaysOnTop");
	
	/** 无边框窗口参数：-Borderless */
	static const FString Borderless = TEXT("Borderless");
	
	/** 分辨率参数：-ResX=1920 -ResY=1080 */
	static const FString ResX = TEXT("ResX");
	static const FString ResY = TEXT("ResY");
}

//==============================================================================
// 窗口设置工具类
//==============================================================================

/**
 * 窗口设置工具类
 * 提供静态方法用于设置和获取窗口属性
 */
class MYLEARNCS_API FWindowSetupUtils
{
public:
	/**
	 * 从命令行参数解析窗口设置
	 * 示例：MyGame.exe -WinWidth=1920 -WinHeight=1080 -WinX=100 -WinY=100 -WindowMode=Windowed
	 * 
	 * @param OutWidth 输出窗口宽度
	 * @param OutHeight 输出窗口高度
	 * @param OutPosX 输出窗口X坐标
	 * @param OutPosY 输出窗口Y坐标
	 * @param OutWindowMode 输出窗口模式（0=窗口化, 1=全屏, 2=无边框窗口）
	 * @return 是否成功解析到有效参数
	 */
	static bool ParseWindowArgsFromCommandLine(
		int32& OutWidth,
		int32& OutHeight,
		int32& OutPosX,
		int32& OutPosY,
		int32& OutWindowMode);

	/**
	 * 设置游戏窗口大小和位置
	 * 
	 * @param Width 窗口宽度（像素）
	 * @param Height 窗口高度（像素）
	 * @param PosX 窗口左上角X坐标（屏幕坐标）
	 * @param PosY 窗口左上角Y坐标（屏幕坐标）
	 * @param bImmediate 是否立即生效（否则下一帧生效）
	 */
	static void SetWindowSizeAndPosition(
		int32 Width,
		int32 Height,
		int32 PosX,
		int32 PosY,
		bool bImmediate = true);

	/**
	 * 设置窗口模式
	 * 
	 * @param WindowMode 窗口模式：
	 *   EWindowMode::Windowed - 窗口化
	 *   EWindowMode::Fullscreen - 全屏
	 *   EWindowMode::WindowedFullscreen - 无边框窗口
	 */
	static void SetWindowMode(EWindowMode::Type WindowMode);

	/**
	 * 获取主显示器分辨率
	 * 
	 * @param OutWidth 输出宽度
	 * @param OutHeight 输出高度
	 */
	static void GetPrimaryMonitorResolution(int32& OutWidth, int32& OutHeight);

	/**
	 * 将窗口居中到指定显示器
	 * 
	 * @param MonitorIndex 显示器索引（0=主显示器）
	 */
	static void CenterWindowToMonitor(int32 MonitorIndex = 0);

	/**
	 * 设置窗口置顶状态
	 * 
	 * @param bAlwaysOnTop 是否始终置顶
	 */
	static void SetWindowAlwaysOnTop(bool bAlwaysOnTop);

	/**
	 * 检查是否以独立游戏模式运行（非编辑器）
	 */
	static bool IsRunningStandaloneGame();

	/**
	 * 应用默认窗口设置（根据项目配置）
	 */
	static void ApplyDefaultWindowSettings();
};

//==============================================================================
// 自定义GameInstance示例
//==============================================================================

/**
 * 自定义GameInstance类
 * 在游戏初始化时设置窗口属性
 */
UCLASS()
class MYLEARNCS_API UMyWindowGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	/**
	 * 初始化GameInstance
	 * 在此处设置窗口属性，因为此时引擎已初始化但窗口尚未显示
	 */
	virtual void Init() override;

	/**
	 * 开始游戏（所有关卡加载完成）
	 */
	virtual void StartGameInstance() override;

protected:
	/**
	 * 应用窗口设置
	 * 1. 首先尝试从命令行参数读取
	 * 2. 如果没有则使用配置文件
	 * 3. 最后使用默认值
	 */
	void ApplyWindowSettings();

	/**
	 * 保存窗口设置到配置文件
	 * 用于记住用户上次的窗口位置
	 */
	void SaveWindowSettingsToConfig();

	/**
	 * 从配置文件加载窗口设置
	 */
	bool LoadWindowSettingsFromConfig(
		int32& OutWidth,
		int32& OutHeight,
		int32& OutPosX,
		int32& OutPosY,
		int32& OutWindowMode);

private:
	/** 窗口宽度 */
	int32 WindowWidth;
	
	/** 窗口高度 */
	int32 WindowHeight;
	
	/** 窗口X坐标 */
	int32 WindowPosX;
	
	/** 窗口Y坐标 */
	int32 WindowPosY;
	
	/** 窗口模式 */
	int32 WindowMode;
	
	/** 是否已应用窗口设置 */
	bool bWindowSettingsApplied;
};

//==============================================================================
// 自定义PlayerController示例
//==============================================================================

/**
 * 自定义PlayerController类
 * 在玩家控制器初始化后设置窗口属性，支持运行时调整
 */
UCLASS()
class MYLEARNCS_API AMyWindowPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AMyWindowPlayerController();

	/**
	 * PlayerController初始化完成
	 */
	virtual void BeginPlay() override;

	/**
	 * 设置窗口大小和位置（蓝图可调用）
	 * 
	 * @param Width 宽度
	 * @param Height 高度
	 * @param PosX X坐标
	 * @param PosY Y坐标
	 */
	UFUNCTION(BlueprintCallable, Category = "Window Settings")
	void SetGameWindow(int32 Width, int32 Height, int32 PosX, int32 PosY);

	/**
	 * 设置窗口模式（蓝图可调用）
	 * 
	 * @param Mode 模式：0=窗口化, 1=全屏, 2=无边框窗口
	 */
	UFUNCTION(BlueprintCallable, Category = "Window Settings")
	void SetWindowMode(int32 Mode);

	/**
	 * 切换全屏/窗口化（蓝图可调用）
	 */
	UFUNCTION(BlueprintCallable, Category = "Window Settings")
	void ToggleFullscreen();

	/**
	 * 将窗口移动到下一个显示器（蓝图可调用）
	 */
	UFUNCTION(BlueprintCallable, Category = "Window Settings")
	void MoveToNextMonitor();

	/**
	 * 重置窗口到默认位置和大小（蓝图可调用）
	 */
	UFUNCTION(BlueprintCallable, Category = "Window Settings")
	void ResetWindowToDefault();

private:
	/** 当前显示器索引 */
	int32 CurrentMonitorIndex;
	
	/** 默认窗口设置 */
	int32 DefaultWidth;
	int32 DefaultHeight;
	int32 DefaultPosX;
	int32 DefaultPosY;
};

//==============================================================================
// 控制台命令示例
//==============================================================================

/**
 * 窗口设置控制台命令
 * 在游戏中按~键打开控制台，输入以下命令：
 * 
 * 示例命令：
 *   Window.SetSize 1920 1080
 *   Window.SetPosition 100 100
 *   Window.SetMode 0
 *   Window.Center
 *   Window.ToggleFullscreen
 *   Window.AlwaysOnTop 1
 */
class MYLEARNCS_API FWindowConsoleCommands
{
public:
	/**
	 * 注册所有窗口相关的控制台命令
	 */
	static void RegisterCommands();

	/**
	 * 注销所有窗口相关的控制台命令
	 */
	static void UnregisterCommands();

private:
	/** 设置窗口大小命令：Window.SetSize <宽度> <高度> */
	static void ExecuteSetSize(const TArray<FString>& Args);

	/** 设置窗口位置命令：Window.SetPosition <X> <Y> */
	static void ExecuteSetPosition(const TArray<FString>& Args);

	/** 设置窗口模式命令：Window.SetMode <0=窗口化|1=全屏|2=无边框> */
	static void ExecuteSetMode(const TArray<FString>& Args);

	/** 居中窗口命令：Window.Center */
	static void ExecuteCenter(const TArray<FString>& Args);

	/** 切换全屏命令：Window.ToggleFullscreen */
	static void ExecuteToggleFullscreen(const TArray<FString>& Args);

	/** 置顶窗口命令：Window.AlwaysOnTop <0|1> */
	static void ExecuteAlwaysOnTop(const TArray<FString>& Args);

	/** 获取窗口信息命令：Window.Info */
	static void ExecuteGetInfo(const TArray<FString>& Args);
};

//==============================================================================
// 配置文件示例
//==============================================================================

/**
 * 窗口设置配置文件结构
 * 用于保存和加载窗口设置
 */
USTRUCT(BlueprintType)
struct MYLEARNCS_API FWindowSettingsConfig
{
	GENERATED_BODY()

public:
	FWindowSettingsConfig()
		: Width(1280)
		, Height(720)
		, PosX(100)
		, PosY(100)
		, WindowMode(0)
		, bRememberPosition(true)
		, bAlwaysOnTop(false)
	{}

	/** 窗口宽度 */
	UPROPERTY(Config)
	int32 Width;

	/** 窗口高度 */
	UPROPERTY(Config)
	int32 Height;

	/** 窗口X坐标 */
	UPROPERTY(Config)
	int32 PosX;

	/** 窗口Y坐标 */
	UPROPERTY(Config)
	int32 PosY;

	/** 窗口模式：0=窗口化, 1=全屏, 2=无边框窗口 */
	UPROPERTY(Config)
	int32 WindowMode;

	/** 是否记住窗口位置 */
	UPROPERTY(Config)
	bool bRememberPosition;

	/** 是否窗口置顶 */
	UPROPERTY(Config)
	bool bAlwaysOnTop;

	/**
	 * 保存配置到文件
	 * 
	 * @param Filename 文件名（默认：WindowSettings.ini）
	 * @return 是否保存成功
	 */
	bool SaveToFile(const FString& Filename = TEXT("WindowSettings.ini"));

	/**
	 * 从文件加载配置
	 * 
	 * @param Filename 文件名（默认：WindowSettings.ini）
	 * @return 是否加载成功
	 */
	bool LoadFromFile(const FString& Filename = TEXT("WindowSettings.ini"));

	/**
	 * 验证配置是否有效
	 * 
	 * @param OutError 错误信息
	 * @return 是否有效
	 */
	bool Validate(FString& OutError) const;
};

//==============================================================================
// 使用示例代码
//==============================================================================

/**
 * 使用示例：
 * 
 * 1. 通过命令行参数启动：
 *    MyGame.exe -WinWidth=1920 -WinHeight=1080 -WinX=100 -WinY=100 -WindowMode=1
 * 
 * 2. 在GameInstance中自动应用：
 *    // 在Project Settings → Maps & Modes → Game Instance Class
 *    // 设置为 UMyWindowGameInstance
 * 
 * 3. 在蓝图中调用：
 *    // 获取PlayerController，调用SetGameWindow函数
 * 
 * 4. 使用控制台命令：
 *    // 按~键打开控制台
 *    Window.SetSize 1920 1080
 *    Window.Center
 * 
 * 5. 配置文件位置：
 *    // Saved/Config/Windows/WindowSettings.ini
 *    [WindowSettings]
 *    Width=1920
 *    Height=1080
 *    PosX=100
 *    PosY=100
 *    WindowMode=0
 *    bRememberPosition=true
 *    bAlwaysOnTop=false
 */