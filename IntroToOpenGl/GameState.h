#pragma once
#include <stdio.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <functional>
#include <glad.h>
#include <GLFW/glfw3.h>
#include <string>
//Imgui
#include "Imgui/imgui.h"
#include "Imgui/imgui_impl_glfw.h"
#include "Imgui/imgui_impl_opengl3.h"
//General
#include "Shader.h"
#include "Vector.h"
#include "stb_image.h"
#include "Matrix.h"
#include "constants.h"
#include "Geometry.h"
#include "Camera.h"
#include "RayUtils.h"
#include "Event.h"
#include "EngineEvents.h"
#include "Utils.h"
#include "TextureLoader.h"

using namespace Matrix;
using namespace Vector;
using namespace Geometry;
using namespace RayUtils;
using namespace Utils;

class GameState
{
	// = 0 makes the function pure virtual, meaning that any class that inherits from this class must implement this function. It also makes the GameState class an abstract
public:
	virtual void Start() = 0;
	virtual void Update() = 0;
	virtual void ImGuiLeftPanel() = 0;
	virtual void ImGuiRender(GLFWwindow* window) = 0;
	virtual void Render() = 0;
	virtual void HandleInput(GLFWwindow* window) = 0;
	virtual void OnMouseMove(float xOffset, float yOffset, float xPos, float yPos);
	virtual void OnScroll(float xOffset, float yOffset);
	virtual void OnScreenSizeUpdate(int width, int height);
	virtual void Exit() = 0;
};