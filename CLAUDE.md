# claude.md - UE5 Compute Shader 项目

## 项目简介
本项目基于 **Unreal Engine 5** 开发，聚焦于利用 **Compute Shader** 实现 GPU 通用计算，包括但不限于：
- 粒子系统数据更新
- 纹理与缓冲区处理
- 自定义渲染特性（通过 RDG 集成到管线）
- 物理模拟加速

## 技术栈与依赖
- **引擎版本**：UE 5.3+（兼容 5.4/5.5）
- **Shader 语言**：HLSL（`.usf` / `.ush`）
- **C++ 接口**：基于 `FGlobalShader` 与 **Render Dependency Graph (RDG)**
- **核心模块**：`RenderCore`, `RHI`, `Renderer`, `Projects`
- **辅助调试**：`RenderDoc` 插件，`r.ShaderDevelopmentMode 1`

## 角色
我是一名UE5 TA开发人员