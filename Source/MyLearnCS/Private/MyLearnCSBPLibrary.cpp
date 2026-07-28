// Copyright Epic Games, Inc. All Rights Reserved.

/**
 * MyLearnCS蓝图函数库实现
 * 
 * 本文件提供蓝图可调用的C++函数接口
 * 蓝图函数库允许在蓝图中调用静态C++函数，无需实例化对象
 */

#include "MyLearnCSBPLibrary.h"
#include "MyLearnCS.h"

/**
 * 构造函数
 * 蓝图函数库通常不需要复杂初始化，此处留空
 * @param ObjectInitializer UE对象初始化器
 */
UMyLearnCSBPLibrary::UMyLearnCSBPLibrary(const FObjectInitializer& ObjectInitializer)
: Super(ObjectInitializer)
{

}

/**
 * 示例函数 - 演示蓝图函数库用法
 * 
 * 此函数作为占位示例，展示如何定义蓝图可调用的函数
 * 实际使用时可根据需求修改实现逻辑
 * 
 * @param Param 输入参数（示例用）
 * @return 示例返回值（当前固定返回-1）
 */
float UMyLearnCSBPLibrary::MyLearnCSSampleFunction(float Param)
{
	return -1;
}

