#include "CameraMain.h"
#include "GLMLookAtCamera.h"
#include "MyLookAtMatrix.h"
#include "FirstPersonCamera.h"

// We can't do much in Dharmashala
// Second busy day
// More busy day
// A bit more chill one day before marathon

CameraMain* CameraMain::instance = nullptr;

CameraMain::CameraMain()
{
	sceneNames[SubScene::GLMLookAtCamera] = "GLM LookAt Camera";
	sceneFactories[SubScene::GLMLookAtCamera] = []() -> CameraMain* {return GLMLookAtCamera::GetInstance(); };

	sceneNames[SubScene::MyLookAtMatrix] = "My LookAt Matrix";
	sceneFactories[SubScene::MyLookAtMatrix] = []() -> CameraMain* {return MyLookAtMatrix::GetInstance(); };

	sceneNames[SubScene::FirstPersonCamera] = "First Person Camera";
	sceneFactories[SubScene::FirstPersonCamera] = []() -> CameraMain* {return FirstPersonCamera::GetInstance(); };
}

CameraMain::~CameraMain()
{
	Exit();
}

void CameraMain::Start()
{
	currentProject = GLMLookAtCamera::GetInstance();
	nextProject = GLMLookAtCamera::GetInstance();
	currentProject->Start();
}

void CameraMain::Update()
{
	currentProject->Update();
}

void CameraMain::ImGuiLeftPanel()
{
	ImGui::SeparatorText("Camera in OpenGL");
	ImGui::Text("Experimenting with camera and its movement");

	for (int i = 0; i < SubScene::COUNT; i++)
	{
		SubScene sceneToString = (SubScene)i;
		std::string sceneName = SceneToString(sceneToString);
		ImGui::SetNextItemOpen(openScene[i]);

		ImGui::Indent(15.0f);
		ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.5f, 0.5f, 0.8f, 0.5f));
		ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6, 2));

		if (ImGui::CollapsingHeader(sceneName.c_str()))
		{
			RenderText((SubScene)i);
			openScene[i] = true;
			current_SubScene = (SubScene)i;

			if (current_SubScene != previous_SubScene)
			{
				ChangeScene();
				previous_SubScene = current_SubScene;
			}

			for (int j = 0; j < SubScene::COUNT; j++)
			{
				if (j != i)
				{
					openScene[j] = false;
				}
			}
		}
		else
		{
			openScene[i] = false;
		}
		ImGui::PopStyleVar(2);
		ImGui::PopStyleColor();
		ImGui::Unindent(15.0f);
	}
}

void CameraMain::ImGuiRender(GLFWwindow* window)
{
	currentProject->ImGuiRender(window);
}

void CameraMain::Render()
{
	currentProject->Render();
	ChangeState();
}

void CameraMain::HandleInput(GLFWwindow* window)
{
	if (currentProject != nullptr) {
		currentProject->HandleInput(window);
	}
}

void CameraMain::OnMouseMove(float xOffset, float yOffset, float xPos, float yPos)
{
	if (currentProject != nullptr) {
		currentProject->OnMouseMove(xOffset, yOffset, xPos, yPos);
	}
}

void CameraMain::OnScroll(float xOffset, float yOffset)
{
	if (currentProject != nullptr) {
		currentProject->OnScroll(xOffset, yOffset);
	}
}

void CameraMain::Exit()
{
	if(currentProject != nullptr)
		currentProject->Exit();
}

CameraMain* CameraMain::GetInstance()
{
	if (instance == nullptr)
		instance = new CameraMain();
	return instance;
}

void CameraMain::DeleteInstance()
{
	std::cout << "CameraMain destructor called" << std::endl;
	if (instance != nullptr)
	{
		std::cout << "Deleting CameraMain instance" << std::endl;
		delete instance;
		instance = nullptr;
	}
}

void CameraMain::SetNextState(CameraMain* nextState)
{
	this->nextProject = nextState;
}

std::string CameraMain::SceneToString(SubScene scene)
{
	auto it = sceneNames.find(scene);
	if (it != sceneNames.end())
	{
		return it->second;
	}
	return "Unknown";
}

void CameraMain::ChangeState()
{
	if (nextProject != currentProject)
	{
		currentProject->Exit();
		currentProject = nextProject;
		currentProject->Start();
	}
}

void CameraMain::ChangeScene()
{
	auto it = sceneFactories.find(current_SubScene);
	if (it != sceneFactories.end())
	{
		mouseValues.firstMouse = true;
		SetNextState(it->second());
	}
}

void CameraMain::RenderText(SubScene sceneName)
{
	if (sceneName == SubScene::GLMLookAtCamera)
	{
		ImGui::TextWrapped("Creating a look at camera with the help of GLM. The camera always points towards the target position.");
		ImGui::Dummy(ImVec2(0.0f, 10.0f));
		ImGui::TextWrapped("When not using look matrix, the camera can be translated and rotated normally but it won't point towards the target position.");
	}
	else if (sceneName == SubScene::MyLookAtMatrix)
	{
		ImGui::TextWrapped("Creating my own look at matrix so that camera is in Left Hand Coordinate Systems");
		ImGui::Dummy(ImVec2(0.0f, 10.0f));
		ImGui::TextWrapped("When switching between regular GLM look at matrix and my matrix, the side sprites of the cube also switch. GLM Look At matrix is right handed so switching over to my look at matrix is basically looking from the camera placed in the opposite direction but facing towards the target position and vice versa. This is also the reason why the rotation is also flipped when we turn on camera rotation.");
	}
	else if (sceneName == SubScene::FirstPersonCamera)
	{
		ImGui::TextWrapped("Creating a first person camera using my own look at matrix. Move around the scene");
	}
	else
	{
		ImGui::TextWrapped("Unknown Scene");
	}
}