#pragma once
#include "TestScene_Main.h"

class ShadowMapping : public TestScene_Main
{
	struct Transform {
		Vector3 position;
		Vector3 rotation;
		Vector3 scale;
		Vector4 color;
		int meshToUse;
		Vector4 tillingAndOffset;
	};

public:
	ShadowMapping();
	~ShadowMapping();

	void Start() override;
	void Update() override;
	void ImGuiRender(GLFWwindow* window) override;
	void Render() override;
	void HandleInput(GLFWwindow* window) override;
	void OnMouseMove(float xOffset, float yOffset, float xPos, float yPos) override;
	void OnScroll(float xOffset, float yOffset)override;
	void Exit() override;

	static ShadowMapping* GetInstance();

private:
	static ShadowMapping instance;

	void AddCubeTransform();
	void AddSphereTransform();

	Camera cam;

	Shader shader;
	Mesh meshes[2];

	TextureLoader tex;

	std::vector<Transform> transforms;

	Matrix4x4 model, projection, view;

	bool camMoveRotate = false;

	int token = 0;

	std::string lightLabels[2] = { "Directional Light", "Spot Light" };
	int lightType = 0;

	Vector3 spherePosition = Vector3(0,0,0);
	Vector3 sphereScale = Vector3::One();

	//Shadow 
	TextureLoader depthTex;
	GLuint depthFBO = 0;
	const int SHADOW_W = 2048, SHADOW_H = 2048;
	Shader depthShader;
	Matrix4x4 lightView, lightProj, lightSpace;
	Vector3 lightDir = Vector3(-0.5f, -1.0f, -0.3f);
	Vector3 lightPos = Vector3(0.0f, 0.0f, 0.0f);
	float leftRightBound = 20.0f, nearClip = 1, farClip = 100;
	float renderArea = 20;
	void RenderDepthMap();

	// SPOT
	float spotOuterDeg = 45;
	float spotInnerDeg = 35;
	float spotRange = 45.0f;
	Vector3 spotDir = Vector3(0, -1, 0.1);
	Vector3 spotPos = Vector3(0, 6, 0);
	float radius = 10;
	Vector3 animatedSpotPos;
	Vector3 animatedSpotDir;
	bool rotateSpotlight = true;
};

