# UE5 窗口大小与位置设置指南

本示例展示了在UE5中设置窗口大小和位置的多种方法，适用于打包后的.exe程序启动时设置窗口属性。

## 快速开始

### 方法1：命令行参数（最简单）
```
MyGame.exe -WinWidth=1920 -WinHeight=1080 -WinX=100 -WinY=100 -WindowMode=0
```

**可用参数：**
- `-WinWidth=<宽度>` - 窗口宽度（像素）
- `-WinHeight=<高度>` - 窗口高度（像素）
- `-WinX=<X坐标>` - 窗口左上角X坐标
- `-WinY=<Y坐标>` - 窗口左上角Y坐标
- `-WindowMode=<模式>` - 窗口模式：`Windowed`（窗口化）、`Fullscreen`（全屏）、`Borderless`（无边框窗口）
- `-AlwaysOnTop` - 窗口置顶
- `-ResX=<宽度> -ResY=<高度>` - 备用分辨率参数

### 方法2：集成到GameInstance（推荐）
1. 将 `UMyWindowGameInstance` 类复制到你的项目
2. 在项目设置中指定GameInstance类：
   - **Edit → Project Settings → Maps & Modes → Game Instance Class**
   - 选择你的 `UMyWindowGameInstance` 派生类

### 方法3：使用PlayerController动态控制
```cpp
// 在蓝图中调用：
// 1. 获取PlayerController
// 2. 调用 SetGameWindow(1920, 1080, 100, 100)
// 3. 调用 SetWindowMode(0) // 0=窗口化, 1=全屏, 2=无边框
```

## 文件说明

### 核心文件
- **WindowSetupExample.h** - 所有类和函数的声明
- **WindowSetupExample.cpp** - 所有类和函数的实现

### 主要组件

#### 1. FWindowSetupUtils（工具类）
```cpp
// 设置窗口大小和位置
FWindowSetupUtils::SetWindowSizeAndPosition(1920, 1080, 100, 100);

// 设置窗口模式
FWindowSetupUtils::SetWindowMode(EWindowMode::Fullscreen);

// 窗口居中
FWindowSetupUtils::CenterWindowToMonitor(0);
```

#### 2. UMyWindowGameInstance（自动应用设置）
- 在 `Init()` 中读取命令行参数和配置文件
- 在 `StartGameInstance()` 中保存设置
- 支持记住窗口位置

#### 3. AMyWindowPlayerController（运行时控制）
- 提供蓝图可调用函数
- 支持窗口移动、大小调整、模式切换

#### 4. 控制台命令
在游戏中按 `~` 键打开控制台，输入以下命令：
```
Window.SetSize 1920 1080      # 设置窗口大小
Window.SetPosition 100 100    # 设置窗口位置
Window.SetMode 0              # 设置窗口模式 (0=窗口化,1=全屏,2=无边框)
Window.Center                 # 窗口居中
Window.ToggleFullscreen       # 切换全屏/窗口化
Window.AlwaysOnTop 1          # 窗口置顶
Window.Info                   # 显示窗口信息
```

#### 5. 配置文件支持
```cpp
FWindowSettingsConfig Config;
Config.Width = 1920;
Config.Height = 1080;
Config.SaveToFile("MyWindowSettings.ini");
```

## 集成步骤

### 步骤1：复制文件到项目
1. 将 `WindowSetupExample.h` 和 `WindowSetupExample.cpp` 复制到你的项目源目录
2. 确保包含正确的模块依赖（见下一步）

### 步骤2：修改Build.cs文件
在你的模块的 `.Build.cs` 文件中添加依赖：
```csharp
// 添加Slate和SlateCore模块依赖
PrivateDependencyModuleNames.AddRange(new string[]
{
    "Slate",
    "SlateCore",
    "ApplicationCore"
});
```

### 步骤3：配置GameInstance（可选）
1. 创建继承自 `UMyWindowGameInstance` 的类
2. 在项目设置中指定该类为GameInstance

### 步骤4：配置PlayerController（可选）
1. 创建继承自 `AMyWindowPlayerController` 的类
2. 在GameMode中指定该类为PlayerController类

## 高级用法

### 多显示器支持
```cpp
// 获取显示器数量
FDisplayMetrics DisplayMetrics;
FDisplayMetrics::GetDisplayMetrics(DisplayMetrics);
int32 MonitorCount = DisplayMetrics.MonitorInfo.Num();

// 将窗口移动到第二个显示器
FWindowSetupUtils::CenterWindowToMonitor(1);
```

### 窗口边界检查
```cpp
// 确保窗口至少部分可见
bool IsWindowVisibleOnAnyMonitor(int32 PosX, int32 PosY, int32 Width, int32 Height)
{
    FDisplayMetrics DisplayMetrics;
    FDisplayMetrics::GetDisplayMetrics(DisplayMetrics);
    
    for (const FMonitorInfo& MonitorInfo : DisplayMetrics.MonitorInfo)
    {
        FSlateRect WorkArea = MonitorInfo.WorkArea;
        if (PosX < WorkArea.Right && PosX + Width > WorkArea.Left &&
            PosY < WorkArea.Bottom && PosY + Height > WorkArea.Top)
        {
            return true;
        }
    }
    return false;
}
```

### 分辨率缩放适配
```cpp
// 根据DPI缩放调整窗口大小
float GetDPIScaleFactor()
{
    if (GEngine && GEngine->GameViewport)
    {
        TSharedPtr<SWindow> GameWindow = GEngine->GameViewport->GetWindow();
        if (GameWindow.IsValid())
        {
            return GameWindow->GetDPIScaleFactor();
        }
    }
    return 1.0f;
}
```

## 常见问题

### 问题1：编辑器模式下窗口设置不生效
**原因**：编辑器有自己独立的窗口管理系统
**解决方案**：使用 `#if WITH_EDITOR` 宏区分处理
```cpp
#if WITH_EDITOR
    // 编辑器模式下的特殊处理
    UE_LOG(LogTemp, Warning, TEXT("编辑器模式下窗口设置受限"));
#else
    // 独立游戏模式下的正常处理
    FWindowSetupUtils::SetWindowSizeAndPosition(Width, Height, PosX, PosY);
#endif
```

### 问题2：全屏模式切换失败
**原因**：某些显卡驱动或Windows设置可能限制全屏切换
**解决方案**：
1. 检查显卡控制面板设置
2. 尝试使用无边框窗口模式替代
3. 确保游戏有管理员权限（如果需要）

### 问题3：窗口位置保存不正确
**原因**：多显示器配置变化或DPI缩放
**解决方案**：保存相对位置而非绝对坐标
```cpp
// 保存相对于主显示器的位置
int32 RelativeX = PosX - PrimaryMonitorLeft;
int32 RelativeY = PosY - PrimaryMonitorTop;
```

## 最佳实践

1. **命令行参数优先**：允许用户通过命令行覆盖所有设置
2. **配置持久化**：记住用户最后一次的窗口设置
3. **边界检查**：确保窗口至少在一个显示器上可见
4. **错误处理**：提供有意义的错误信息
5. **平台兼容性**：考虑不同操作系统和DPI缩放

## 扩展功能建议

1. **热键支持**：添加窗口管理的快捷键（如Alt+Enter切换全屏）
2. **布局预设**：保存多个窗口布局预设
3. **多窗口模式**：支持多个游戏窗口同时运行
4. **窗口贴边**：实现类似Windows的窗口贴边自动调整

## 技术支持

如果遇到问题：
1. 检查控制台输出中的错误信息
2. 确认模块依赖已正确添加
3. 验证命令行参数格式是否正确
4. 检查是否有其他系统软件干扰窗口管理

---

**示例项目位置**：`D:\UEProjects\MyLearnCS\Examples\WindowSetup\`

**最后更新**：2025年4月21日