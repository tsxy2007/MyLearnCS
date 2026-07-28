/**
 * UE5 窗口大小与位置设置示例 - 实现文件
 * 
 * 本文件实现窗口设置的各种方法，包含：
 * 1. 命令行参数解析
 * 2. 窗口属性设置API
 * 3. GameInstance集成
 * 4. PlayerController控制
 * 5. 控制台命令实现
 */

#include "WindowSetupExample.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "HAL/PlatformApplicationMisc.h"

//==============================================================================
// FWindowSetupUtils 实现
//==============================================================================

bool FWindowSetupUtils::ParseWindowArgsFromCommandLine(
	int32& OutWidth,
	int32& OutHeight,
	int32& OutPosX,
	int32& OutPosY,
	int32& OutWindowMode)
{
	bool bHasArgs = false;
	
	// 解析宽度参数：-WinWidth=1920
	FString WidthStr;
	if (FParse::Value(FCommandLine::Get(), *WindowLaunchArgs::WinWidth, WidthStr))
	{
		OutWidth = FCString::Atoi(*WidthStr);
		bHasArgs = true;
	}
	
	// 解析高度参数：-WinHeight=1080
	FString HeightStr;
	if (FParse::Value(FCommandLine::Get(), *WindowLaunchArgs::WinHeight, HeightStr))
	{
		OutHeight = FCString::Atoi(*HeightStr);
		bHasArgs = true;
	}
	
	// 解析X坐标参数：-WinX=100
	FString PosXStr;
	if (FParse::Value(FCommandLine::Get(), *WindowLaunchArgs::WinX, PosXStr))
	{
		OutPosX = FCString::Atoi(*PosXStr);
		bHasArgs = true;
	}
	
	// 解析Y坐标参数：-WinY=100
	FString PosYStr;
	if (FParse::Value(FCommandLine::Get(), *WindowLaunchArgs::WinY, PosYStr))
	{
		OutPosY = FCString::Atoi(*PosYStr);
		bHasArgs = true;
	}
	
	// 解析窗口模式参数：-WindowMode=Windowed/Fullscreen/Borderless
	FString WindowModeStr;
	if (FParse::Value(FCommandLine::Get(), *WindowLaunchArgs::WindowMode, WindowModeStr))
	{
		if (WindowModeStr.Equals(TEXT("Fullscreen"), ESearchCase::IgnoreCase))
		{
			OutWindowMode = 1; // 全屏
		}
		else if (WindowModeStr.Equals(TEXT("Borderless"), ESearchCase::IgnoreCase) || 
				 WindowModeStr.Equals(TEXT("WindowedFullscreen"), ESearchCase::IgnoreCase))
		{
			OutWindowMode = 2; // 无边框窗口
		}
		else
		{
			OutWindowMode = 0; // 窗口化
		}
		bHasArgs = true;
	}
	
	// 解析分辨率参数（备用）：-ResX=1920 -ResY=1080
	if (!bHasArgs)
	{
		FString ResXStr, ResYStr;
		if (FParse::Value(FCommandLine::Get(), *WindowLaunchArgs::ResX, ResXStr) &&
			FParse::Value(FCommandLine::Get(), *WindowLaunchArgs::ResY, ResYStr))
		{
			OutWidth = FCString::Atoi(*ResXStr);
			OutHeight = FCString::Atoi(*ResYStr);
			bHasArgs = true;
		}
	}
	
	return bHasArgs;
}

void FWindowSetupUtils::SetWindowSizeAndPosition(
	int32 Width,
	int32 Height,
	int32 PosX,
	int32 PosY,
	bool bImmediate)
{
	if (!GEngine || !GEngine->GameViewport)
	{
		UE_LOG(LogTemp, Warning, TEXT("无法设置窗口：GameViewport未初始化"));
		return;
	}
	
	// 获取游戏窗口
	TSharedPtr<SWindow> GameWindow = GEngine->GameViewport->GetWindow();
	if (!GameWindow.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("无法设置窗口：游戏窗口无效"));
		return;
	}
	
	// 设置窗口大小
	GameWindow->Resize(FVector2D(Width, Height));
	
	// 设置窗口位置
	GameWindow->MoveWindowTo(FVector2D(PosX, PosY));
	
	// 如果需要立即生效，强制刷新窗口
	if (bImmediate)
	{
		GameWindow->SlatePrepass();
	}
	
	UE_LOG(LogTemp, Log, TEXT("窗口设置：大小(%dx%d)，位置(%d,%d)"), Width, Height, PosX, PosY);
}

void FWindowSetupUtils::SetWindowMode(EWindowMode::Type WindowMode)
{
	if (!GEngine)
	{
		UE_LOG(LogTemp, Warning, TEXT("无法设置窗口模式：GEngine未初始化"));
		return;
	}
	
	// 请求窗口模式切换
	if (GEngine->GameViewport)
	{
		GEngine->GameViewport->HandleToggleFullscreenCommand();
		
		// 如果是无边框窗口模式，需要额外设置
		if (WindowMode == EWindowMode::WindowedFullscreen)
		{
			TSharedPtr<SWindow> GameWindow = GEngine->GameViewport->GetWindow();
			if (GameWindow.IsValid())
			{
				GameWindow->SetWindowMode(EWindowMode::WindowedFullscreen);
			}
		}
	}
	
	UE_LOG(LogTemp, Log, TEXT("窗口模式设置：%d"), (int32)WindowMode);
}

void FWindowSetupUtils::GetPrimaryMonitorResolution(int32& OutWidth, int32& OutHeight)
{
	// 获取主显示器工作区大小（不包括任务栏）
	FDisplayMetrics DisplayMetrics;
	FDisplayMetrics::GetDisplayMetrics(DisplayMetrics);
	
	OutWidth = DisplayMetrics.PrimaryDisplayWorkAreaRect.Right - DisplayMetrics.PrimaryDisplayWorkAreaRect.Left;
	OutHeight = DisplayMetrics.PrimaryDisplayWorkAreaRect.Bottom - DisplayMetrics.PrimaryDisplayWorkAreaRect.Top;
	
	UE_LOG(LogTemp, Verbose, TEXT("主显示器分辨率：%dx%d（工作区）"), OutWidth, OutHeight);
}

void FWindowSetupUtils::CenterWindowToMonitor(int32 MonitorIndex)
{
	if (!GEngine || !GEngine->GameViewport)
	{
		return;
	}
	
	TSharedPtr<SWindow> GameWindow = GEngine->GameViewport->GetWindow();
	if (!GameWindow.IsValid())
	{
		return;
	}
	
	// 获取显示器信息
	FDisplayMetrics DisplayMetrics;
	FDisplayMetrics::GetDisplayMetrics(DisplayMetrics);
	
	if (MonitorIndex >= 0 && MonitorIndex < DisplayMetrics.MonitorInfo.Num())
	{
		// 获取指定显示器的工作区
		const FMonitorInfo& MonitorInfo = DisplayMetrics.MonitorInfo[MonitorIndex];
		FSlateRect WorkArea = MonitorInfo.WorkArea;
		
		// 获取窗口当前大小
		FVector2D WindowSize = GameWindow->GetSizeInScreen();
		
		// 计算居中位置
		int32 CenterX = WorkArea.Left + (WorkArea.Right - WorkArea.Left - WindowSize.X) / 2;
		int32 CenterY = WorkArea.Top + (WorkArea.Bottom - WorkArea.Top - WindowSize.Y) / 2;
		
		// 设置窗口位置
		GameWindow->MoveWindowTo(FVector2D(CenterX, CenterY));
		
		UE_LOG(LogTemp, Log, TEXT("窗口已居中到显示器 %d：位置(%d,%d)"), MonitorIndex, CenterX, CenterY);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("显示器索引无效：%d，显示器总数：%d"), 
			MonitorIndex, DisplayMetrics.MonitorInfo.Num());
	}
}

void FWindowSetupUtils::SetWindowAlwaysOnTop(bool bAlwaysOnTop)
{
	if (!GEngine || !GEngine->GameViewport)
	{
		return;
	}
	
	TSharedPtr<SWindow> GameWindow = GEngine->GameViewport->GetWindow();
	if (GameWindow.IsValid())
	{
		GameWindow->SetIsTopmostWindow(bAlwaysOnTop);
		UE_LOG(LogTemp, Log, TEXT("窗口置顶设置：%s"), bAlwaysOnTop ? TEXT("是") : TEXT("否"));
	}
}

bool FWindowSetupUtils::IsRunningStandaloneGame()
{
#if WITH_EDITOR
	// 在编辑器中运行
	return false;
#else
	// 独立游戏
	return true;
#endif
}

void FWindowSetupUtils::ApplyDefaultWindowSettings()
{
	// 默认窗口大小：1280x720
	int32 DefaultWidth = 1280;
	int32 DefaultHeight = 720;
	
	// 默认位置：屏幕居中
	int32 PrimaryWidth, PrimaryHeight;
	GetPrimaryMonitorResolution(PrimaryWidth, PrimaryHeight);
	
	int32 DefaultPosX = PrimaryWidth / 2 - DefaultWidth / 2;
	int32 DefaultPosY = PrimaryHeight / 2 - DefaultHeight / 2;
	
	// 应用默认设置
	SetWindowSizeAndPosition(DefaultWidth, DefaultHeight, DefaultPosX, DefaultPosY);
	
	UE_LOG(LogTemp, Log, TEXT("应用默认窗口设置：%dx%d @ (%d,%d)"), 
		DefaultWidth, DefaultHeight, DefaultPosX, DefaultPosY);
}

//==============================================================================
// UMyWindowGameInstance 实现
//==============================================================================

void UMyWindowGameInstance::Init()
{
	Super::Init();
	
	// 初始化变量
	WindowWidth = 1280;
	WindowHeight = 720;
	WindowPosX = 100;
	WindowPosY = 100;
	WindowMode = 0;
	bWindowSettingsApplied = false;
	
	// 应用窗口设置
	ApplyWindowSettings();
}

void UMyWindowGameInstance::StartGameInstance()
{
	Super::StartGameInstance();
	
	// 游戏开始后，确保窗口设置已应用
	if (!bWindowSettingsApplied)
	{
		ApplyWindowSettings();
	}
	
	// 保存窗口设置（如果配置要求记住）
	SaveWindowSettingsToConfig();
}

void UMyWindowGameInstance::ApplyWindowSettings()
{
	// 标记已应用
	bWindowSettingsApplied = true;
	
	// 步骤1：尝试从命令行参数读取
	bool bFromCommandLine = FWindowSetupUtils::ParseWindowArgsFromCommandLine(
		WindowWidth, WindowHeight, WindowPosX, WindowPosY, WindowMode);
	
	// 步骤2：如果没有命令行参数，尝试从配置文件读取
	if (!bFromCommandLine)
	{
		bFromCommandLine = LoadWindowSettingsFromConfig(
			WindowWidth, WindowHeight, WindowPosX, WindowPosY, WindowMode);
	}
	
	// 步骤3：如果都没有，使用默认值
	if (!bFromCommandLine)
	{
		// 使用默认值，窗口居中
		int32 PrimaryWidth, PrimaryHeight;
		FWindowSetupUtils::GetPrimaryMonitorResolution(PrimaryWidth, PrimaryHeight);
		
		WindowWidth = 1280;
		WindowHeight = 720;
		WindowPosX = PrimaryWidth / 2 - WindowWidth / 2;
		WindowPosY = PrimaryHeight / 2 - WindowHeight / 2;
		WindowMode = 0;
	}
	
	// 应用窗口大小和位置
	FWindowSetupUtils::SetWindowSizeAndPosition(WindowWidth, WindowHeight, WindowPosX, WindowPosY);
	
	// 应用窗口模式
	switch (WindowMode)
	{
	case 1:
		FWindowSetupUtils::SetWindowMode(EWindowMode::Fullscreen);
		break;
	case 2:
		FWindowSetupUtils::SetWindowMode(EWindowMode::WindowedFullscreen);
		break;
	default:
		FWindowSetupUtils::SetWindowMode(EWindowMode::Windowed);
		break;
	}
	
	// 检查是否要求窗口置顶
	FString AlwaysOnTopValue;
	if (FParse::Value(FCommandLine::Get(), *WindowLaunchArgs::AlwaysOnTop, AlwaysOnTopValue))
	{
		bool bAlwaysOnTop = AlwaysOnTopValue.Equals(TEXT("1"), ESearchCase::IgnoreCase) ||
						   AlwaysOnTopValue.Equals(TEXT("true"), ESearchCase::IgnoreCase);
		FWindowSetupUtils::SetWindowAlwaysOnTop(bAlwaysOnTop);
	}
	
	UE_LOG(LogTemp, Log, TEXT("GameInstance应用窗口设置：%dx%d @ (%d,%d), 模式=%d"), 
		WindowWidth, WindowHeight, WindowPosX, WindowPosY, WindowMode);
}

void UMyWindowGameInstance::SaveWindowSettingsToConfig()
{
	// 检查是否要记住窗口位置
	bool bRememberPosition = true; // 默认记住
	
	// 可以从配置文件读取这个设置
	GConfig->GetBool(TEXT("WindowSettings"), TEXT("bRememberPosition"), bRememberPosition, GGameIni);
	
	if (!bRememberPosition)
	{
		return;
	}
	
	// 获取当前窗口位置和大小
	if (GEngine && GEngine->GameViewport)
	{
		TSharedPtr<SWindow> GameWindow = GEngine->GameViewport->GetWindow();
		if (GameWindow.IsValid())
		{
			FVector2D WindowPosition = GameWindow->GetPositionInScreen();
			FVector2D WindowSize = GameWindow->GetSizeInScreen();
			
			// 保存到配置文件
			GConfig->SetInt(TEXT("WindowSettings"), TEXT("Width"), WindowSize.X, GGameIni);
			GConfig->SetInt(TEXT("WindowSettings"), TEXT("Height"), WindowSize.Y, GGameIni);
			GConfig->SetInt(TEXT("WindowSettings"), TEXT("PosX"), WindowPosition.X, GGameIni);
			GConfig->SetInt(TEXT("WindowSettings"), TEXT("PosY"), WindowPosition.Y, GGameIni);
			
			// 保存窗口模式
			EWindowMode::Type CurrentMode = GameWindow->GetWindowMode();
			GConfig->SetInt(TEXT("WindowSettings"), TEXT("WindowMode"), (int32)CurrentMode, GGameIni);
			
			// 强制保存配置
			GConfig->Flush(false, GGameIni);
			
			UE_LOG(LogTemp, Verbose, TEXT("保存窗口设置到配置文件"));
		}
	}
}

bool UMyWindowGameInstance::LoadWindowSettingsFromConfig(
	int32& OutWidth,
	int32& OutHeight,
	int32& OutPosX,
	int32& OutPosY,
	int32& OutWindowMode)
{
	// 检查是否启用记住窗口位置
	bool bRememberPosition = true;
	if (!GConfig->GetBool(TEXT("WindowSettings"), TEXT("bRememberPosition"), bRememberPosition, GGameIni))
	{
		// 如果没有这个设置，默认启用
		bRememberPosition = true;
	}
	
	if (!bRememberPosition)
	{
		return false;
	}
	
	// 从配置文件读取窗口设置
	bool bHasConfig = true;
	
	bHasConfig &= GConfig->GetInt(TEXT("WindowSettings"), TEXT("Width"), OutWidth, GGameIni);
	bHasConfig &= GConfig->GetInt(TEXT("WindowSettings"), TEXT("Height"), OutHeight, GGameIni);
	bHasConfig &= GConfig->GetInt(TEXT("WindowSettings"), TEXT("PosX"), OutPosX, GGameIni);
	bHasConfig &= GConfig->GetInt(TEXT("WindowSettings"), TEXT("PosY"), OutPosY, GGameIni);
	bHasConfig &= GConfig->GetInt(TEXT("WindowSettings"), TEXT("WindowMode"), OutWindowMode, GGameIni);
	
	// 验证设置的有效性
	if (bHasConfig)
	{
		// 检查是否在屏幕范围内（至少部分可见）
		FDisplayMetrics DisplayMetrics;
		FDisplayMetrics::GetDisplayMetrics(DisplayMetrics);
		
		bool bIsValid = true;
		
		// 检查宽度和高度是否合理
		if (OutWidth < 100 || OutWidth > 10000 || OutHeight < 100 || OutHeight > 10000)
		{
			bIsValid = false;
			UE_LOG(LogTemp, Warning, TEXT("配置的窗口大小无效：%dx%d"), OutWidth, OutHeight);
		}
		
		// 检查位置是否至少在一个显示器上可见
		bool bPositionVisible = false;
		for (const FMonitorInfo& MonitorInfo : DisplayMetrics.MonitorInfo)
		{
			FSlateRect WorkArea = MonitorInfo.WorkArea;
			if (OutPosX < WorkArea.Right && OutPosX + OutWidth > WorkArea.Left &&
				OutPosY < WorkArea.Bottom && OutPosY + OutHeight > WorkArea.Top)
			{
				bPositionVisible = true;
				break;
			}
		}
		
		if (!bPositionVisible)
		{
			UE_LOG(LogTemp, Warning, TEXT("配置的窗口位置不可见：(%d,%d)"), OutPosX, OutPosY);
			// 位置不可见时，我们仍然使用这个配置，但会在应用时调整
		}
		
		return bIsValid;
	}
	
	return false;
}

//==============================================================================
// AMyWindowPlayerController 实现
//==============================================================================

AMyWindowPlayerController::AMyWindowPlayerController()
	: CurrentMonitorIndex(0)
	, DefaultWidth(1280)
	, DefaultHeight(720)
	, DefaultPosX(100)
	, DefaultPosY(100)
{
}

void AMyWindowPlayerController::BeginPlay()
{
	Super::BeginPlay();
	
	// 保存当前窗口设置作为默认值
	if (GEngine && GEngine->GameViewport)
	{
		TSharedPtr<SWindow> GameWindow = GEngine->GameViewport->GetWindow();
		if (GameWindow.IsValid())
		{
			FVector2D WindowPosition = GameWindow->GetPositionInScreen();
			FVector2D WindowSize = GameWindow->GetSizeInScreen();
			
			DefaultWidth = WindowSize.X;
			DefaultHeight = WindowSize.Y;
			DefaultPosX = WindowPosition.X;
			DefaultPosY = WindowPosition.Y;
		}
	}
	
	// 注册控制台命令（如果需要在PlayerController中处理）
	// FWindowConsoleCommands::RegisterCommands();
}

void AMyWindowPlayerController::SetGameWindow(int32 Width, int32 Height, int32 PosX, int32 PosY)
{
	// 验证输入参数
	if (Width <= 0 || Height <= 0)
	{
		UE_LOG(LogTemp, Error, TEXT("无效的窗口大小：%dx%d"), Width, Height);
		return;
	}
	
	// 设置窗口
	FWindowSetupUtils::SetWindowSizeAndPosition(Width, Height, PosX, PosY);
	
	// 客户端RPC：通知服务器窗口设置（如果是多人游戏）
	if (HasAuthority())
	{
		// 服务器直接处理
		UE_LOG(LogTemp, Log, TEXT("服务器设置窗口：%dx%d @ (%d,%d)"), Width, Height, PosX, PosY);
	}
	else
	{
		// 客户端调用服务器RPC
		// ServerSetWindow(Width, Height, PosX, PosY);
	}
}

void AMyWindowPlayerController::SetWindowMode(int32 Mode)
{
	EWindowMode::Type WindowMode;
	
	switch (Mode)
	{
	case 1:
		WindowMode = EWindowMode::Fullscreen;
		break;
	case 2:
		WindowMode = EWindowMode::WindowedFullscreen;
		break;
	case 0:
	default:
		WindowMode = EWindowMode::Windowed;
		break;
	}
	
	FWindowSetupUtils::SetWindowMode(WindowMode);
}

void AMyWindowPlayerController::ToggleFullscreen()
{
	if (!GEngine || !GEngine->GameViewport)
	{
		return;
	}
	
	TSharedPtr<SWindow> GameWindow = GEngine->GameViewport->GetWindow();
	if (GameWindow.IsValid())
	{
		EWindowMode::Type CurrentMode = GameWindow->GetWindowMode();
		
		if (CurrentMode == EWindowMode::Windowed || CurrentMode == EWindowMode::WindowedFullscreen)
		{
			// 切换到全屏
			FWindowSetupUtils::SetWindowMode(EWindowMode::Fullscreen);
			UE_LOG(LogTemp, Log, TEXT("切换到全屏模式"));
		}
		else
		{
			// 切换到窗口化
			FWindowSetupUtils::SetWindowMode(EWindowMode::Windowed);
			UE_LOG(LogTemp, Log, TEXT("切换到窗口化模式"));
		}
	}
}

void AMyWindowPlayerController::MoveToNextMonitor()
{
	if (!GEngine || !GEngine->GameViewport)
	{
		return;
	}
	
	// 获取显示器信息
	FDisplayMetrics DisplayMetrics;
	FDisplayMetrics::GetDisplayMetrics(DisplayMetrics);
	
	if (DisplayMetrics.MonitorInfo.Num() <= 1)
	{
		UE_LOG(LogTemp, Warning, TEXT("只有一个显示器，无法移动到下一个"));
		return;
	}
	
	// 更新显示器索引
	CurrentMonitorIndex = (CurrentMonitorIndex + 1) % DisplayMetrics.MonitorInfo.Num();
	
	// 居中到新显示器
	FWindowSetupUtils::CenterWindowToMonitor(CurrentMonitorIndex);
	
	UE_LOG(LogTemp, Log, TEXT("窗口移动到显示器 %d"), CurrentMonitorIndex);
}

void AMyWindowPlayerController::ResetWindowToDefault()
{
	SetGameWindow(DefaultWidth, DefaultHeight, DefaultPosX, DefaultPosY);
	FWindowSetupUtils::SetWindowMode(EWindowMode::Windowed);
	
	UE_LOG(LogTemp, Log, TEXT("窗口重置为默认设置：%dx%d @ (%d,%d)"), 
		DefaultWidth, DefaultHeight, DefaultPosX, DefaultPosY);
}

//==============================================================================
// FWindowConsoleCommands 实现
//==============================================================================

// 控制台命令变量
static FAutoConsoleCommand WindowSetSizeCommand(
	TEXT("Window.SetSize"),
	TEXT("设置窗口大小，用法：Window.SetSize <宽度> <高度>"),
	FConsoleCommandWithArgsDelegate::CreateStatic(&FWindowConsoleCommands::ExecuteSetSize)
);

static FAutoConsoleCommand WindowSetPositionCommand(
	TEXT("Window.SetPosition"),
	TEXT("设置窗口位置，用法：Window.SetPosition <X> <Y>"),
	FConsoleCommandWithArgsDelegate::CreateStatic(&FWindowConsoleCommands::ExecuteSetPosition)
);

static FAutoConsoleCommand WindowSetModeCommand(
	TEXT("Window.SetMode"),
	TEXT("设置窗口模式，用法：Window.SetMode <0=窗口化|1=全屏|2=无边框>"),
	FConsoleCommandWithArgsDelegate::CreateStatic(&FWindowConsoleCommands::ExecuteSetMode)
);

static FAutoConsoleCommand WindowCenterCommand(
	TEXT("Window.Center"),
	TEXT("将窗口居中到当前显示器"),
	FConsoleCommandWithArgsDelegate::CreateStatic(&FWindowConsoleCommands::ExecuteCenter)
);

static FAutoConsoleCommand WindowToggleFullscreenCommand(
	TEXT("Window.ToggleFullscreen"),
	TEXT("切换全屏/窗口化"),
	FConsoleCommandWithArgsDelegate::CreateStatic(&FWindowConsoleCommands::ExecuteToggleFullscreen)
);

static FAutoConsoleCommand WindowAlwaysOnTopCommand(
	TEXT("Window.AlwaysOnTop"),
	TEXT("设置窗口置顶，用法：Window.AlwaysOnTop <0|1>"),
	FConsoleCommandWithArgsDelegate::CreateStatic(&FWindowConsoleCommands::ExecuteAlwaysOnTop)
);

static FAutoConsoleCommand WindowInfoCommand(
	TEXT("Window.Info"),
	TEXT("显示当前窗口信息"),
	FConsoleCommandWithArgsDelegate::CreateStatic(&FWindowConsoleCommands::ExecuteGetInfo)
);

void FWindowConsoleCommands::RegisterCommands()
{
	// 控制台命令已通过静态变量自动注册
	UE_LOG(LogTemp, Log, TEXT("窗口控制台命令已注册"));
}

void FWindowConsoleCommands::UnregisterCommands()
{
	// 注意：静态的FAutoConsoleCommand对象无法直接注销
	// 通常不需要手动注销，它们会在程序退出时自动清理
	UE_LOG(LogTemp, Log, TEXT("窗口控制台命令注销"));
}

void FWindowConsoleCommands::ExecuteSetSize(const TArray<FString>& Args)
{
	if (Args.Num() != 2)
	{
		UE_LOG(LogTemp, Error, TEXT("用法：Window.SetSize <宽度> <高度>"));
		return;
	}
	
	int32 Width = FCString::Atoi(*Args[0]);
	int32 Height = FCString::Atoi(*Args[1]);
	
	if (Width <= 0 || Height <= 0)
	{
		UE_LOG(LogTemp, Error, TEXT("无效的窗口大小：%dx%d"), Width, Height);
		return;
	}
	
	// 获取当前窗口位置
	if (GEngine && GEngine->GameViewport)
	{
		TSharedPtr<SWindow> GameWindow = GEngine->GameViewport->GetWindow();
		if (GameWindow.IsValid())
		{
			FVector2D CurrentPosition = GameWindow->GetPositionInScreen();
			FWindowSetupUtils::SetWindowSizeAndPosition(Width, Height, CurrentPosition.X, CurrentPosition.Y);
			
			UE_LOG(LogTemp, Display, TEXT("窗口大小设置为：%dx%d"), Width, Height);
		}
	}
}

void FWindowConsoleCommands::ExecuteSetPosition(const TArray<FString>& Args)
{
	if (Args.Num() != 2)
	{
		UE_LOG(LogTemp, Error, TEXT("用法：Window.SetPosition <X> <Y>"));
		return;
	}
	
	int32 PosX = FCString::Atoi(*Args[0]);
	int32 PosY = FCString::Atoi(*Args[1]);
	
	// 获取当前窗口大小
	if (GEngine && GEngine->GameViewport)
	{
		TSharedPtr<SWindow> GameWindow = GEngine->GameViewport->GetWindow();
		if (GameWindow.IsValid())
		{
			FVector2D CurrentSize = GameWindow->GetSizeInScreen();
			FWindowSetupUtils::SetWindowSizeAndPosition(CurrentSize.X, CurrentSize.Y, PosX, PosY);
			
			UE_LOG(LogTemp, Display, TEXT("窗口位置设置为：(%d,%d)"), PosX, PosY);
		}
	}
}

void FWindowConsoleCommands::ExecuteSetMode(const TArray<FString>& Args)
{
	if (Args.Num() != 1)
	{
		UE_LOG(LogTemp, Error, TEXT("用法：Window.SetMode <0=窗口化|1=全屏|2=无边框>"));
		return;
	}
	
	int32 Mode = FCString::Atoi(*Args[0]);
	
	switch (Mode)
	{
	case 0:
		FWindowSetupUtils::SetWindowMode(EWindowMode::Windowed);
		UE_LOG(LogTemp, Display, TEXT("窗口模式：窗口化"));
		break;
	case 1:
		FWindowSetupUtils::SetWindowMode(EWindowMode::Fullscreen);
		UE_LOG(LogTemp, Display, TEXT("窗口模式：全屏"));
		break;
	case 2:
		FWindowSetupUtils::SetWindowMode(EWindowMode::WindowedFullscreen);
		UE_LOG(LogTemp, Display, TEXT("窗口模式：无边框窗口"));
		break;
	default:
		UE_LOG(LogTemp, Error, TEXT("无效的窗口模式：%d，有效值：0,1,2"), Mode);
		break;
	}
}

void FWindowConsoleCommands::ExecuteCenter(const TArray<FString>& Args)
{
	FWindowSetupUtils::CenterWindowToMonitor(0);
	UE_LOG(LogTemp, Display, TEXT("窗口已居中"));
}

void FWindowConsoleCommands::ExecuteToggleFullscreen(const TArray<FString>& Args)
{
	if (!GEngine || !GEngine->GameViewport)
	{
		return;
	}
	
	TSharedPtr<SWindow> GameWindow = GEngine->GameViewport->GetWindow();
	if (GameWindow.IsValid())
	{
		EWindowMode::Type CurrentMode = GameWindow->GetWindowMode();
		
		if (CurrentMode == EWindowMode::Windowed || CurrentMode == EWindowMode::WindowedFullscreen)
		{
			FWindowSetupUtils::SetWindowMode(EWindowMode::Fullscreen);
			UE_LOG(LogTemp, Display, TEXT("切换到全屏模式"));
		}
		else
		{
			FWindowSetupUtils::SetWindowMode(EWindowMode::Windowed);
			UE_LOG(LogTemp, Display, TEXT("切换到窗口化模式"));
		}
	}
}

void FWindowConsoleCommands::ExecuteAlwaysOnTop(const TArray<FString>& Args)
{
	if (Args.Num() != 1)
	{
		UE_LOG(LogTemp, Error, TEXT("用法：Window.AlwaysOnTop <0|1>"));
		return;
	}
	
	int32 Value = FCString::Atoi(*Args[0]);
	bool bAlwaysOnTop = (Value != 0);
	
	FWindowSetupUtils::SetWindowAlwaysOnTop(bAlwaysOnTop);
	UE_LOG(LogTemp, Display, TEXT("窗口置顶：%s"), bAlwaysOnTop ? TEXT("是") : TEXT("否"));
}

void FWindowConsoleCommands::ExecuteGetInfo(const TArray<FString>& Args)
{
	if (!GEngine || !GEngine->GameViewport)
	{
		UE_LOG(LogTemp, Display, TEXT("无法获取窗口信息：GameViewport未初始化"));
		return;
	}
	
	TSharedPtr<SWindow> GameWindow = GEngine->GameViewport->GetWindow();
	if (!GameWindow.IsValid())
	{
		UE_LOG(LogTemp, Display, TEXT("无法获取窗口信息：游戏窗口无效"));
		return;
	}
	
	FVector2D WindowPosition = GameWindow->GetPositionInScreen();
	FVector2D WindowSize = GameWindow->GetSizeInScreen();
	EWindowMode::Type WindowMode = GameWindow->GetWindowMode();
	
	FString ModeString;
	switch (WindowMode)
	{
	case EWindowMode::Windowed:
		ModeString = TEXT("窗口化");
		break;
	case EWindowMode::Fullscreen:
		ModeString = TEXT("全屏");
		break;
	case EWindowMode::WindowedFullscreen:
		ModeString = TEXT("无边框窗口");
		break;
	default:
		ModeString = TEXT("未知");
		break;
	}
	
	// 获取显示器信息
	FDisplayMetrics DisplayMetrics;
	FDisplayMetrics::GetDisplayMetrics(DisplayMetrics);
	
	UE_LOG(LogTemp, Display, TEXT("=== 窗口信息 ==="));
	UE_LOG(LogTemp, Display, TEXT("大小：%.0fx%.0f"), WindowSize.X, WindowSize.Y);
	UE_LOG(LogTemp, Display, TEXT("位置：(%.0f, %.0f)"), WindowPosition.X, WindowPosition.Y);
	UE_LOG(LogTemp, Display, TEXT("模式：%s"), *ModeString);
	UE_LOG(LogTemp, Display, TEXT("显示器数量：%d"), DisplayMetrics.MonitorInfo.Num());
	
	for (int32 i = 0; i < DisplayMetrics.MonitorInfo.Num(); i++)
	{
		const FMonitorInfo& MonitorInfo = DisplayMetrics.MonitorInfo[i];
		FSlateRect WorkArea = MonitorInfo.WorkArea;
		UE_LOG(LogTemp, Display, TEXT("  显示器 %d：%dx%d @ (%.0f, %.0f)"), 
			i, 
			MonitorInfo.NativeWidth, MonitorInfo.NativeHeight,
			MonitorInfo.DisplayRect.Left, MonitorInfo.DisplayRect.Top);
	}
}

//==============================================================================
// FWindowSettingsConfig 实现
//==============================================================================

bool FWindowSettingsConfig::SaveToFile(const FString& Filename)
{
	FString ConfigPath = FPaths::ProjectSavedDir() / TEXT("Config") / TEXT("Windows") / Filename;
	
	// 确保目录存在
	FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*FPaths::GetPath(ConfigPath));
	
	// 创建配置存档
	FArchive* ConfigFile = IFileManager::Get().CreateFileWriter(*ConfigPath);
	if (!ConfigFile)
	{
		UE_LOG(LogTemp, Error, TEXT("无法创建配置文件：%s"), *ConfigPath);
		return false;
	}
	
	// 写入配置
	FString ConfigContent = FString::Printf(
		TEXT("[WindowSettings]\n")
		TEXT("Width=%d\n")
		TEXT("Height=%d\n")
		TEXT("PosX=%d\n")
		TEXT("PosY=%d\n")
		TEXT("WindowMode=%d\n")
		TEXT("bRememberPosition=%s\n")
		TEXT("bAlwaysOnTop=%s\n"),
		Width, Height, PosX, PosY, WindowMode,
		bRememberPosition ? TEXT("true") : TEXT("false"),
		bAlwaysOnTop ? TEXT("true") : TEXT("false")
	);
	
	ConfigFile->Serialize(TCHAR_TO_ANSI(*ConfigContent), ConfigContent.Len());
	ConfigFile->Close();
	delete ConfigFile;
	
	UE_LOG(LogTemp, Log, TEXT("窗口设置已保存到：%s"), *ConfigPath);
	return true;
}

bool FWindowSettingsConfig::LoadFromFile(const FString& Filename)
{
	FString ConfigPath = FPaths::ProjectSavedDir() / TEXT("Config") / TEXT("Windows") / Filename;
	
	if (!FPlatformFileManager::Get().GetPlatformFile().FileExists(*ConfigPath))
	{
		UE_LOG(LogTemp, Warning, TEXT("配置文件不存在：%s"), *ConfigPath);
		return false;
	}
	
	// 使用UE的配置系统加载
	FConfigFile ConfigFile;
	ConfigFile.Read(ConfigPath);
	
	if (!ConfigFile.Contains(TEXT("WindowSettings")))
	{
		UE_LOG(LogTemp, Error, TEXT("配置文件中没有WindowSettings节"));
		return false;
	}
	
	const FConfigSection* Section = ConfigFile.Find(TEXT("WindowSettings"));
	if (!Section)
	{
		return false;
	}
	
	// 读取值
	FString Value;
	
	if (Section->Find(TEXT("Width")) && (*Section)[TEXT("Width")].GetValue(Value))
		Width = FCString::Atoi(*Value);
	
	if (Section->Find(TEXT("Height")) && (*Section)[TEXT("Height")].GetValue(Value))
		Height = FCString::Atoi(*Value);
	
	if (Section->Find(TEXT("PosX")) && (*Section)[TEXT("PosX")].GetValue(Value))
		PosX = FCString::Atoi(*Value);
	
	if (Section->Find(TEXT("PosY")) && (*Section)[TEXT("PosY")].GetValue(Value))
		PosY = FCString::Atoi(*Value);
	
	if (Section->Find(TEXT("WindowMode")) && (*Section)[TEXT("WindowMode")].GetValue(Value))
		WindowMode = FCString::Atoi(*Value);
	
	if (Section->Find(TEXT("bRememberPosition")) && (*Section)[TEXT("bRememberPosition")].GetValue(Value))
		bRememberPosition = Value.Equals(TEXT("true"), ESearchCase::IgnoreCase);
	
	if (Section->Find(TEXT("bAlwaysOnTop")) && (*Section)[TEXT("bAlwaysOnTop")].GetValue(Value))
		bAlwaysOnTop = Value.Equals(TEXT("true"), ESearchCase::IgnoreCase);
	
	UE_LOG(LogTemp, Log, TEXT("窗口设置已从 %s 加载"), *ConfigPath);
	return true;
}

bool FWindowSettingsConfig::Validate(FString& OutError) const
{
	// 验证窗口大小
	if (Width < 100 || Width > 10000)
	{
		OutError = FString::Printf(TEXT("窗口宽度 %d 无效，应在100-10000之间"), Width);
		return false;
	}
	
	if (Height < 100 || Height > 10000)
	{
		OutError = FString::Printf(TEXT("窗口高度 %d 无效，应在100-10000之间"), Height);
		return false;
	}
	
	// 验证窗口模式
	if (WindowMode < 0 || WindowMode > 2)
	{
		OutError = FString::Printf(TEXT("窗口模式 %d 无效，应为0、1或2"), WindowMode);
		return false;
	}
	
	// 验证位置（粗略检查）
	if (PosX < -10000 || PosX > 10000 || PosY < -10000 || PosY > 10000)
	{
		OutError = FString::Printf(TEXT("窗口位置 (%d,%d) 超出合理范围"), PosX, PosY);
		return false;
	}
	
	return true;
}

//==============================================================================
// 使用说明和示例
//==============================================================================

/**
 * 使用示例：
 * 
 * 1. 命令行启动示例：
 *    MyGame.exe -WinWidth=1920 -WinHeight=1080 -WinX=100 -WinY=100 -WindowMode=0 -AlwaysOnTop
 * 
 * 2. 在GameInstance中集成：
 *    // 在Project Settings → Maps & Modes → Game Instance Class
 *    // 设置为 UMyWindowGameInstance
 * 
 * 3. 在PlayerController中使用：
 *    AMyWindowPlayerController* PC = Cast<AMyWindowPlayerController>(GetPlayerController());
 *    if (PC)
 *    {
 *        PC->SetGameWindow(1920, 1080, 100, 100);
 *        PC->SetWindowMode(2); // 无边框窗口
 *    }
 * 
 * 4. 控制台命令：
 *    Window.SetSize 1920 1080
 *    Window.Center
 *    Window.Info
 * 
 * 5. 配置文件：
 *    FWindowSettingsConfig Config;
 *    Config.Width = 1920;
 *    Config.Height = 1080;
 *    Config.SaveToFile();
 * 
 * 注意事项：
 * - 窗口设置通常在GameInstance的Init()函数中应用
 * - 打包后的.exe可以使用命令行参数控制窗口
 * - 编辑器模式下窗口设置可能受限
 * - 多显示器环境下需注意坐标系统
 */