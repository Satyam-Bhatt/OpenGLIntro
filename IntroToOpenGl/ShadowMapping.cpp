#include "ShadowMapping.h"


// INTRO TO SHADOW MAPPING
// So we create a frame buffer texture 2D first which is of type depth that means we don't have a color output
// The texture is pixelated - no mipmaps and nearrest filtering so that we can get exact values 
// Then we write on that texture by binding the frame buffer and rendering each object from the perspective of the light
// The shader that we use for this rendering only has the vertex shader and fragment is empty as we are just writing the depth value in this texture
// When we render normally we read from the texture we just created. We check for each fragment if its in shadow by tallying with the depth texture. For this we convert the fragment from object space to light space and then map from 0-1 and then check if the z value of the position is more than the z value of the depth texture. If z of the position is more the value of depth texture then we return 1 else 0 telling us if its in shadow or not.
// =======================
ShadowMapping ShadowMapping::instance;

ShadowMapping::ShadowMapping()
{
	cam = Camera(Vector3(0, 2, -10), Vector3(0, 1, 0), 90, -15);
}

ShadowMapping::~ShadowMapping()
{
	Exit();
}

void ShadowMapping::Start()
{
	glEnable(GL_DEPTH_TEST);

	// === Shadow ====
	depthTex.CreateDepth(SHADOW_W, SHADOW_H);

	glGenFramebuffers(1, &depthFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthTex.ID, 0);
	// Defalt state of glDrawBuffer and glReadBuffer is GL_COLOR_ATTACHMENT0
	// As we are attaching depth texture, those defaults should point to nothing.
	// We set them to null so that glCheckFramebufferStatus doesn't return GL_FRAMEBUFFER_INCOMPLETE_DRAW_BUFFER or GL_FRAMEBUFFER_INCOMPLETE_READ_BUFFER
	// Rendering to an incomplete FBO generates GL_INVALID_FRAMEBUFFER_OPERATION and draws nothing
	// Most drivers take care of it but some might not
	glDrawBuffer(GL_NONE);// Tells that fragment shader output goes nowhere
	glReadBuffer(GL_NONE);// Tells that read operations like glReadPixels, glBlitFramebuffer, glCopyTexImage have no color source
	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
		std::cout << "Shadow FBO is incomplete" << std::endl;
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	// ===============

	depthShader = Shader("DepthOnly.shader");

	tex = TextureLoader("Images/WhiteCheck.png");

	shader = Shader("RenderSingleColor_Shadow.shader");
	shader.Use();
	shader.SetTexture("shadowMap", 0);

	meshes[0] = Cube();
	meshes[1] = Sphere();

	AddCubeTransform();
	AddSphereTransform();

	projection = Matrix4x4::CreateProjectionMatrix_FOV_LeftHanded(45.0f * (PI / 180), (float)viewportData.width, (float)viewportData.height, 0.1f, 100.0f);

	// When window is resized recalculate the projection matrix and also setup the Frame Buffer Object
	token = onWindowResize.subscribe([&](int width, int height, int leftPanel)
	{
		projection = Matrix4x4::CreateProjectionMatrix_FOV_LeftHanded(45.0f * (PI / 180), (float)viewportData.width, (float)viewportData.height, 0.1f, 100.0f);
	});
}

void ShadowMapping::AddCubeTransform()
{
	Transform t;
	t.position = Vector3(0, -2, 0);
	t.rotation = Vector3(0, 0, 0);
	t.scale = Vector3(50, 1, 50);
	t.color = Vector4(1, 1, 1, 1);
	t.meshToUse = 0;
	t.tillingAndOffset = Vector4(10, 10, 0, 0);

	transforms.push_back(t);
}

void ShadowMapping::AddSphereTransform()
{
	Transform t;
	t.position = Vector3(0, 0, 0);
	t.rotation = spherePosition;
	t.scale = sphereScale;
	t.color = Vector4(1, 0, 0, 1);
	t.meshToUse = 1;
	t.tillingAndOffset = Vector4(1, 1, 0, 0);

	transforms.push_back(t);
}

void ShadowMapping::Update()
{
	transforms[1].position = spherePosition;
	transforms[1].scale = sphereScale;
}

void ShadowMapping::ImGuiRender(GLFWwindow* window)
{
	GLint viewport[4];
	glGetIntegerv(GL_VIEWPORT, viewport);

	ImGui::SetNextWindowPos(
		ImVec2(viewport[0] + viewport[2] / 2, viewport[3]),
		ImGuiCond_Always,
		ImVec2(0.5f, 1.0f)
	);

	ImGui::Begin("Info", 0, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
		ImGuiWindowFlags_AlwaysAutoResize);

	ImGui::Text("Welcome to my leap to shadow mapping");
	ImGui::Text("Hold RMB and use WASDQE to move around the scene");
	ImGui::DragFloat3("Position", &spherePosition.x, 0.05f);
	ImGui::SameLine();
	ImGui::DragFloat3("Scale", &sphereScale.x, 0.05f);
	ImGui::Separator();

	for (int i = 0; i < sizeof(lightLabels) / sizeof(lightLabels[0]); i++)
	{
		ImGui::SameLine();
		ImGui::RadioButton(lightLabels[i].c_str(), &lightType, i);
	}

	if (lightType == 0)
	{
		ImGui::Text("Directional Light Settings");
		ImGui::DragFloat3("Light Direction", &lightDir.x, 0.005f);

		ImGui::SetNextItemWidth(75);
		ImGui::DragFloat("Distance", &renderArea, 0.05f, 1.0f, 200.0f);
		ImGui::SameLine();
		ImGui::SetNextItemWidth(75);
		ImGui::DragFloat("Box Size", &leftRightBound, 0.05f, 1.0f, 200.0f);
	}
	else
	{
		ImGui::Text("Spot Light Settings");
		ImGui::Checkbox("Rotate Spot Light", &rotateSpotlight);
		if(!rotateSpotlight)
		{ 
			ImGui::DragFloat3("Spot Direction", &spotDir.x, 0.05f);
			ImGui::DragFloat3("Spot Position", &spotPos.x, 0.05f);
		
		}
		ImGui::SetNextItemWidth(75);
		ImGui::DragFloat("Spot Degree", &spotOuterDeg, 0.1f, 1.0f, 85.0f);
		ImGui::SameLine();
		ImGui::SetNextItemWidth(75);
		ImGui::DragFloat("Spot Degree IN", &spotInnerDeg, 0.1f, 0.0f, spotOuterDeg);
		ImGui::SameLine();
		ImGui::SetNextItemWidth(75);
		ImGui::DragFloat("Spot Range", &spotRange, 0.1f, 1.0f, 100.0f);
	}

	float clip[2] = { nearClip, farClip };
	if (ImGui::DragFloat2("Near / Far Clip", clip, 0.1f, 0.01f, 500.0f))
	{
		nearClip = clip[0];
		farClip = clip[1];
	}


	ImGui::End();

	if(lightType == 0)
	{ 
		ImGui::Begin("Shadow Map Debug");
		ImGui::Image((ImTextureID)(intptr_t)depthTex.ID, ImVec2(256, 256), ImVec2(0, 1), ImVec2(1, 0));
		ImGui::End();
	}
}

void ShadowMapping::Render()
{
	RenderDepthMap();

	// These 2 values help us in smoothing out cone edges as we put them in smoothstep
	float cosOuter = cosf(spotOuterDeg * (PI / 180.0f));
	float cosInner = cosf(spotInnerDeg * (PI / 180.0f));

	view = cam.GetViewMatrix();

	depthTex.Bind(0);
	tex.Bind(1);

	for (int i = 0; i < transforms.size(); i++)
	{
		// We get a refrence because we don't want to copy it 
		const Transform& t = transforms[i];

		model = Matrix4x4::Identity();

		model = Matrix4x4::Translation(model, t.position);
		model = Matrix4x4::Rotation(model, Vector3(1, 0, 0), t.rotation.x * (PI / 180));
		model = Matrix4x4::Rotation(model, Vector3(0, 1, 0), t.rotation.y * (PI / 180));
		model = Matrix4x4::Rotation(model, Vector3(0, 0, 1), t.rotation.z * (PI / 180));
		model = Matrix4x4::Scale(model, t.scale);

		shader.Use();
		shader.SetMat4_Custom("model", model.m);
		shader.SetMat4_Custom("view", view.m);
		shader.SetMat4_Custom("projection", projection.m);
		shader.SetVec4("color", t.color);
		shader.SetMat4_Custom("lightSpace", lightSpace.m);
		shader.SetVec3("lightDir", lightDir);
		if (rotateSpotlight)
		{
			shader.SetVec3("spotPos", animatedSpotPos);
			shader.SetVec3("spotDir", animatedSpotDir.Normalize());
		}
		else
		{
			shader.SetVec3("spotPos", spotPos);
			shader.SetVec3("spotDir", spotDir.Normalize());
		}
		shader.SetFloat("cosInner", cosInner);
		shader.SetFloat("cosOuter", cosOuter);
		shader.SetFloat("spotRange", spotRange);
		shader.SetInt("lightType", lightType);

		meshes[t.meshToUse].Draw();
	}
}

void ShadowMapping::RenderDepthMap()
{
	// Need to save it for anchoring as ImGui misbehaves
	GLint prevViewport[4];
	GLint prevFBO;
	glGetIntegerv(GL_VIEWPORT, prevViewport);
	glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFBO);

	if (lightType == 0) // DIRECTIONAL
	{
		// We want to render shadows around the camera and move with it
		Vector3 target = cam.CameraPosition;
		// - lightDir * renderArea moves it back so that we can gather objects in front of the light. for example lightDir is (-0.5f, -1.0f, -0.3f) and renderArea is 20 so the final position is -(-10.0f, -20.0f, -6.0f). The negative sign makes it positive pushing it back in the postive direction as we are looking from above to down below. Target is added just move it with the camera
		lightPos = target - lightDir.Normalize() * renderArea;
		// Basically a view matrix from the position of the light. Moves everything from world space to light space. Light is pointing towards the camera but the shadow changes as the light direction changes
		// TODO: Create an offset around the camera. So that we don't get a lot that is behind the camera
		lightView = Matrix4x4::CreateLookAtMatrix_LeftHanded(lightPos, target, Vector3(0, 1, 0));

		// Creates an orthographic view of the scene being rendered throught the light. As we are applying directional light we use ortho graphic projection because all objects recieve same amount of light hence should cast some shadows.
		// We can change the bounds here to decide what gets shadows and what doesn't. This also decides how far the objects get shadow
		// We use orthographic projection as in directional light all the light rays are parallel to each other.
		lightProj = Matrix4x4::CreateProjectionMatrixSymmetric_ORTHO_LeftHanded(leftRightBound, leftRightBound, nearClip, farClip);

	}
	else // SPOT
	{
		Vector3 d = spotDir.Normalize();
		// right = cross(up, forward)
		// if up and forward are 0 then cross product is 0 and we don't want that as then everything becomes NaN
		// this only happens when the light points straight up or down and this prevents that
		// if d.y > 0.99 means its nearly vertical in that case we change the up otherwise its (0,1,0)
		Vector3 up = fabs(d.y) > 0.99f ? Vector3(0, 0, 1) : Vector3(0, 1, 0); 
		// Rotate around
		float fov = spotOuterDeg * 2.0f * (PI / 180.0f);
		// It is used to write on a square texture that is why the height and width is similar to that texture
		lightProj = Matrix4x4::CreateProjectionMatrix_FOV_LeftHanded(fov, (float)SHADOW_W, (float)SHADOW_H, nearClip, farClip);
		if (rotateSpotlight)
		{
			float t = (float)glfwGetTime();
			animatedSpotPos = Vector3(sinf(t) * radius, spotPos.y, cosf(t) * radius);
			animatedSpotDir = -animatedSpotPos.Normalize();
			up = fabs(animatedSpotDir.y) > 0.99f ? Vector3(0, 0, 1) : Vector3(0, 1, 0);
			lightView = Matrix4x4::CreateLookAtMatrix_LeftHanded(animatedSpotPos, Vector3(0, 0, 0), up);
		}
		else
		{
			// https://www.desmos.com/calculator/nqne6pphrv
			// We are just moving the target direction as our spot position and direction changes
			// Its normal vector addition where 2 vectors when added means stacking one over the head of the other the above link shows that only
			lightView = Matrix4x4::CreateLookAtMatrix_LeftHanded(spotPos, spotPos + d, up);
		}
	}

	// We calculate the lightSpace as its one computation per draw call but if we do it on GPU it would happen on per vertex basis
	lightSpace = lightProj * lightView;

	// The viewport is global GL state and maps NDC (-1..1) onto the currently bound framebuffer.
	// The shadow map is SHADOW_W x SHADOW_H, so the viewport must cover all of it (origin 0,0).
	// Otherwise the light's -1..1 range wouldn't match the 0..1 UV range the main pass
	// uses to look it up (p.xy * 0.5 + 0.5).
	//
	// The depth FBO is its own framebuffer, so the screen's leftPanel offset never applies here.
	//
	// The shadow map doesn't have to match the window size, and shouldn't:
	// - Shadow sharpness is (ortho box size / texture resolution), not window size.
	//   A small window would give a blocky shadow map.
	// - Our ortho box is square. A window-shaped texture would stretch it,
	//   making texels non-square (blurrier in one direction).
	// - A window-sized texture would have to be recreated and re-attached on every resize.
	// The map is indexed by light-space position (write with the light's NDC as the pixel
	// position, read with the same NDC as UV), so the screen never enters into it.
	// Screen-sized textures only make sense for screen-space techniques (SSAO, G-buffers, post-processing).
	glViewport(0, 0, SHADOW_W, SHADOW_H);
	glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);
	glClear(GL_DEPTH_BUFFER_BIT);

	depthShader.Use();
	depthShader.SetMat4_Custom("lightSpace", lightSpace.m);

	for (int i = 0; i < transforms.size(); i++)
	{
		const Transform& t = transforms[i];

		model = Matrix4x4::Identity();
		model = Matrix4x4::Translation(model, t.position);
		model = Matrix4x4::Rotation(model, Vector3(1, 0, 0), t.rotation.x * (PI / 180));
		model = Matrix4x4::Rotation(model, Vector3(0, 1, 0), t.rotation.y * (PI / 180));
		model = Matrix4x4::Rotation(model, Vector3(0, 0, 1), t.rotation.z * (PI / 180));
		model = Matrix4x4::Scale(model, t.scale);

		depthShader.SetMat4_Custom("model", model.m);
		meshes[t.meshToUse].Draw();
	}

	glBindFramebuffer(GL_FRAMEBUFFER, prevFBO);
	glViewport(prevViewport[0], prevViewport[1], prevViewport[2], prevViewport[3]);
}

void ShadowMapping::HandleInput(GLFWwindow* window)
{
	if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT))
		camMoveRotate = true;
	else
		camMoveRotate = false;

	if (camMoveRotate)
	{
		if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
			cam.ProcessKeyboard(Camera_Movement::FORWARD);
		if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
			cam.ProcessKeyboard(Camera_Movement::BACKWARD);
		if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
			cam.ProcessKeyboard(Camera_Movement::LEFT);
		if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
			cam.ProcessKeyboard(Camera_Movement::RIGHT);
		if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
			cam.ProcessKeyboard(Camera_Movement::UP);
		if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
			cam.ProcessKeyboard(Camera_Movement::DOWN);
	}
}

void ShadowMapping::OnMouseMove(float xOffset, float yOffset, float xPos, float yPos)
{
	if (camMoveRotate)
		cam.ProcessMouseMovement(xOffset, yOffset);
}

void ShadowMapping::OnScroll(float xOffset, float yOffset)
{}

void ShadowMapping::Exit()
{
	glDisable(GL_DEPTH_TEST);

	shader.Dispose();

	for (Mesh& m : meshes)
		m.CleanUp();

	tex.Unbind();
	tex.Delete();
	depthTex.Unbind();
	depthTex.Delete();

	if (depthFBO != 0)
	{
		glDeleteFramebuffers(1, &depthFBO);
		depthFBO = 0;
	}

	transforms.clear();

	cam.Cleanup();

	if (token != 0)
	{
		onWindowResize.unsubscribe(token);
		token = 0;
	}

	model = projection = view = Matrix4x4::Identity();

	depthShader.Dispose();
	lightView = lightSpace = lightProj = Matrix4x4::Identity();
	lightDir = Vector3(-0.5f, -1.0f, -0.3f);
	renderArea = 20.0f;      // match your header default
	leftRightBound = 20.0f;
	nearClip = 1.0f;
	farClip = 100.0f;

	//SPOT
	spotOuterDeg = 45; spotInnerDeg = 35;
	spotDir = Vector3(0, -1, 0.1f);
	spotPos = Vector3(0, 6, 0);
	spotRange = 15.0f;
}

ShadowMapping* ShadowMapping::GetInstance()
{
	return &instance;
}
