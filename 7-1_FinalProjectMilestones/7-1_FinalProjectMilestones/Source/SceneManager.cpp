///////////////////////////////////////////////////////////////////////////////
// scenemanager.cpp
// ============
// manage the preparing and rendering of 3D scenes - textures, materials, lighting
//
//  AUTHOR: Ioana Crabtree-Aki
//	Created for CS-330-Computational Graphics and Visualization, Dec. 12th, 2026
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#include <glm/gtx/transform.hpp>
#include <cstddef>

// declaration of global variables
namespace
{
	const char* g_ModelName = "model";
	const char* g_ColorValueName = "objectColor";
	const char* g_TextureValueName = "objectTexture";
	const char* g_UseTextureName = "bUseTexture";
	const char* g_UseLightingName = "bUseLighting";
}

/***********************************************************
 *  SceneManager()
 *
 *  The constructor for the class
 ***********************************************************/
SceneManager::SceneManager(ShaderManager* pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();

	// Initialize the texture collection before loading images.
	for (int i = 0; i < 16; i++)
	{
		m_textureIDs[i].tag = "";
		m_textureIDs[i].ID = 0;
	}

	m_loadedTextures = 0;
}

/***********************************************************
 *  ~SceneManager()
 *
 *  The destructor for the class
 ***********************************************************/
SceneManager::~SceneManager()
{
	m_pShaderManager = NULL;
	delete m_basicMeshes;
	m_basicMeshes = NULL;
}

/***********************************************************
 *  CreateGLTexture()
 *
 *  This method is used for loading textures from image files,
 *  configuring the texture mapping parameters in OpenGL,
 *  generating the mipmaps, and loading the read texture into
 *  the next available texture slot in memory.
 ***********************************************************/
bool SceneManager::CreateGLTexture(const char* filename, std::string tag)
{
	int width = 0;
	int height = 0;
	int colorChannels = 0;
	GLuint textureID = 0;

	// indicate to always flip images vertically when loaded
	stbi_set_flip_vertically_on_load(true);

	// try to parse the image data from the specified image file
	unsigned char* image = stbi_load(
		filename,
		&width,
		&height,
		&colorChannels,
		0);

	// if the image was successfully read from the image file
	if (image)
	{
		std::cout << "Successfully loaded image:" << filename << ", width:" << width << ", height:" << height << ", channels:" << colorChannels << std::endl;

		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);

		// Align image rows for texture loading.
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

		// set the texture wrapping parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		// set texture filtering parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		// if the loaded image is in RGB format
		if (colorChannels == 3)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
		// if the loaded image is in RGBA format - it supports transparency
		else if (colorChannels == 4)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
		else
		{
			std::cout << "Not implemented to handle image with " << colorChannels << " channels" << std::endl;
			return false;
		}

		// generate the texture mipmaps for mapping textures to lower resolutions
		glGenerateMipmap(GL_TEXTURE_2D);

		// free the image data from local memory
		stbi_image_free(image);
		glBindTexture(GL_TEXTURE_2D, 0); // Unbind the texture

		// register the loaded texture and associate it with the special tag string
		m_textureIDs[m_loadedTextures].ID = textureID;
		m_textureIDs[m_loadedTextures].tag = tag;
		m_loadedTextures++;

		return true;
	}

	std::cout << "Could not load image:" << filename << std::endl;

	// Error loading the image
	return false;
}

/***********************************************************
 *  BindGLTextures()
 *
 *  This method is used for binding the loaded textures to
 *  OpenGL texture memory slots.  There are up to 16 slots.
 ***********************************************************/
void SceneManager::BindGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		// bind textures on corresponding texture units
		glActiveTexture(GL_TEXTURE0 + i);
		glBindTexture(GL_TEXTURE_2D, m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  DestroyGLTextures()
 *
 *  This method is used for freeing the memory in all the
 *  used texture memory slots.
 ***********************************************************/
void SceneManager::DestroyGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		glGenTextures(1, &m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  FindTextureID()
 *
 *  This method is used for getting an ID for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureID(std::string tag)
{
	int textureID = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureID = m_textureIDs[index].ID;
			bFound = true;
		}
		else
			index++;
	}

	return(textureID);
}

/***********************************************************
 *  FindTextureSlot()
 *
 *  This method is used for getting a slot index for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureSlot(std::string tag)
{
	int textureSlot = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureSlot = index;
			bFound = true;
		}
		else
			index++;
	}

	return(textureSlot);
}

/***********************************************************
 *  FindMaterial()
 *
 *  This method is used for getting a material from the previously
 *  defined materials list that is associated with the passed in tag.
 ***********************************************************/
bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material)
{
	if (m_objectMaterials.size() == 0)
	{
		return(false);
	}

	std::size_t index = 0;
	bool bFound = false;
	while ((index < m_objectMaterials.size()) && (bFound == false))
	{
		if (m_objectMaterials[index].tag.compare(tag) == 0)
		{
			bFound = true;
			material.diffuseColor = m_objectMaterials[index].diffuseColor;
			material.specularColor = m_objectMaterials[index].specularColor;
			material.shininess = m_objectMaterials[index].shininess;
		}
		else
		{
			index++;
		}
	}

	return(bFound);
}

/***********************************************************
 *  SetTransformations()
 *
 *  This method is used for setting the transform buffer
 *  using the passed in transformation values.
 ***********************************************************/
void SceneManager::SetTransformations(
	glm::vec3 scaleXYZ,
	float XrotationDegrees,
	float YrotationDegrees,
	float ZrotationDegrees,
	glm::vec3 positionXYZ)
{
	// variables for this method
	glm::mat4 modelView;
	glm::mat4 scale;
	glm::mat4 rotationX;
	glm::mat4 rotationY;
	glm::mat4 rotationZ;
	glm::mat4 translation;

	// set the scale value in the transform buffer
	scale = glm::scale(scaleXYZ);
	// set the rotation values in the transform buffer
	rotationX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
	rotationY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
	rotationZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
	// set the translation value in the transform buffer
	translation = glm::translate(positionXYZ);

	modelView = translation * rotationZ * rotationY * rotationX * scale;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setMat4Value(g_ModelName, modelView);
	}
}

/***********************************************************
 *  SetShaderColor()
 *
 *  This method is used for setting the passed in color
 *  into the shader for the next draw command
 ***********************************************************/
void SceneManager::SetShaderColor(
	float redColorValue,
	float greenColorValue,
	float blueColorValue,
	float alphaValue)
{
	// variables for this method
	glm::vec4 currentColor;

	currentColor.r = redColorValue;
	currentColor.g = greenColorValue;
	currentColor.b = blueColorValue;
	currentColor.a = alphaValue;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, false);
		m_pShaderManager->setVec4Value(g_ColorValueName, currentColor);
	}
}

/***********************************************************
 *  SetShaderTexture()
 *
 *  This method is used for setting the texture data
 *  associated with the passed in ID into the shader.
 ***********************************************************/
void SceneManager::SetShaderTexture(
	std::string textureTag)
{
	if (NULL != m_pShaderManager)
	{
		int textureID = FindTextureSlot(textureTag);
		if (textureID >= 0)
		{
			m_pShaderManager->setIntValue(g_UseTextureName, true);
			m_pShaderManager->setSampler2DValue(g_TextureValueName, textureID);
		}
		else
		{
			SetShaderColor(0.5f, 0.5f, 0.5f, 1.0f);
		}
	}
}

/***********************************************************
 *  SetTextureUVScale()
 *
 *  This method is used for setting the texture UV scale
 *  values into the shader.
 ***********************************************************/
void SceneManager::SetTextureUVScale(float u, float v)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
	}
}

/***********************************************************
 *  SetShaderMaterial()
 *
 *  This method is used for passing the material values
 *  into the shader.
 ***********************************************************/
void SceneManager::SetShaderMaterial(
	std::string materialTag)
{
	if (m_objectMaterials.size() > 0)
	{
		OBJECT_MATERIAL material;
		bool bReturn = false;

		bReturn = FindMaterial(materialTag, material);
		if (bReturn == true)
		{
			m_pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
			m_pShaderManager->setVec3Value("material.specularColor", material.specularColor);
			m_pShaderManager->setFloatValue("material.shininess", material.shininess);
		}
	}
}

/***********************************************************
 *  LoadSceneTextures()
 *
 *  This method loads and binds the textures used for the
 *  individual components of the computer monitor.
 ***********************************************************/
void SceneManager::LoadSceneTextures()
{
	// Load the textures for each monitor component.
	CreateGLTexture("Textures/Monitor.Base.jpg", "monitorBase");
	CreateGLTexture("Textures/Monitor.Frame.jpg", "monitorFrame");
	CreateGLTexture("Textures/Monitor.Stand.jpg", "monitorStand");
	CreateGLTexture("Textures/Monitor.Wallpaper.jpg", "monitorWallpaper");

	// Load the wood texture for the desk plane.
	CreateGLTexture("Textures/Desk.Surface.jpg", "deskSurface");

	// Bind the loaded textures to OpenGL texture slots.
	BindGLTextures();
}

/**************************************************************/
/*** STUDENTS CAN MODIFY the code in the methods BELOW for  ***/
/*** preparing and rendering their own 3D replicated scenes.***/
/*** Please refer to the code in the OpenGL sample project  ***/
/*** for assistance.                                        ***/
/**************************************************************/


/***********************************************************
 *  DefineObjectMaterials()
 *
 *  Define the diffuse and specular properties of each surface.
 ***********************************************************/
void SceneManager::DefineObjectMaterials()
{
	m_objectMaterials.clear();
	OBJECT_MATERIAL material;

	// Use a soft reflection for the wooden desk surface.
	material.tag = "desk";
	material.diffuseColor = glm::vec3(1.0f);
	material.specularColor = glm::vec3(0.20f);
	material.shininess = 16.0f;
	m_objectMaterials.push_back(material);

	// Define the material for the monitor base.
	material.tag = "base";
	material.specularColor = glm::vec3(0.25f);
	material.shininess = 24.0f;
	m_objectMaterials.push_back(material);

	// Define the material for the monitor stand.
	material.tag = "stand";
	material.specularColor = glm::vec3(0.35f);
	material.shininess = 32.0f;
	m_objectMaterials.push_back(material);

	// Define the material for the monitor frame.
	material.tag = "frame";
	material.specularColor = glm::vec3(0.25f);
	material.shininess = 32.0f;
	m_objectMaterials.push_back(material);

	// Define the material for the monitor display.
	material.tag = "display";
	material.specularColor = glm::vec3(0.18f);
	material.shininess = 64.0f;
	m_objectMaterials.push_back(material);

	// Define a matte material for the keyboard and pencils.
	material.tag = "plastic";
	material.specularColor = glm::vec3(0.15f);
	material.shininess = 20.0f;
	m_objectMaterials.push_back(material);

	// Define a low-reflection material for notebook covers and pages.
	material.tag = "paper";
	material.specularColor = glm::vec3(0.05f);
	material.shininess = 8.0f;
	m_objectMaterials.push_back(material);

	// Give the coffee mug a slightly glossy ceramic finish.
	material.tag = "ceramic";
	material.specularColor = glm::vec3(0.45f);
	material.shininess = 48.0f;
	m_objectMaterials.push_back(material);
}

/***********************************************************
 *  SetupSceneLights()
 *
 *  Configure the primary and secondary point light sources.
 ***********************************************************/
void SceneManager::SetupSceneLights()
{
	// Disable unused light sources.
	m_pShaderManager->setBoolValue("directionalLight.bActive", false);
	m_pShaderManager->setBoolValue("spotLight.bActive", false);
	m_pShaderManager->setBoolValue("pointLights[2].bActive", false);
	m_pShaderManager->setBoolValue("pointLights[3].bActive", false);
	m_pShaderManager->setBoolValue("pointLights[4].bActive", false);

	// Primary warm white light above the front-right of the desk.
	m_pShaderManager->setVec3Value("pointLights[0].position", glm::vec3(5.0f, 8.0f, 5.0f));
	m_pShaderManager->setVec3Value("pointLights[0].ambient", glm::vec3(0.25f, 0.24f, 0.22f));
	m_pShaderManager->setVec3Value("pointLights[0].diffuse", glm::vec3(0.80f, 0.75f, 0.68f));
	m_pShaderManager->setVec3Value("pointLights[0].specular", glm::vec3(0.60f));
	m_pShaderManager->setBoolValue("pointLights[0].bActive", true);

	// Secondary neutral light softens dark areas behind the monitor.
	m_pShaderManager->setVec3Value("pointLights[1].position", glm::vec3(-5.0f, 5.0f, -4.0f));
	m_pShaderManager->setVec3Value("pointLights[1].ambient", glm::vec3(0.15f));
	m_pShaderManager->setVec3Value("pointLights[1].diffuse", glm::vec3(0.35f));
	m_pShaderManager->setVec3Value("pointLights[1].specular", glm::vec3(0.20f));
	m_pShaderManager->setBoolValue("pointLights[1].bActive", true);

	// Enable Phong lighting after the light sources are configured.
	m_pShaderManager->setBoolValue(g_UseLightingName, true);
}

/***********************************************************
 *  PrepareScene()
 *
 *  This method is used for preparing the 3D scene by loading
 *  the shapes, textures in memory to support the 3D scene
 *  rendering
 ***********************************************************/
void SceneManager::PrepareScene()
{
	// Load the monitor textures before rendering.
	LoadSceneTextures();

	// Define the materials and configure the scene lighting.
	DefineObjectMaterials();
	SetupSceneLights();

	// only one instance of a particular mesh needs to be
	// loaded in memory no matter how many times it is drawn
	// in the rendered 3D scene

	m_basicMeshes->LoadPlaneMesh();
	m_basicMeshes->LoadBoxMesh();
	m_basicMeshes->LoadCylinderMesh();
	m_basicMeshes->LoadConeMesh();
	m_basicMeshes->LoadTorusMesh(0.22f);
}

/***********************************************************
 *  RenderScene()
 *
 *  This method is used for rendering the 3D scene by
 *  transforming and drawing the basic 3D shapes
 ***********************************************************/
void SceneManager::RenderScene()
{
	RenderDesk();
	RenderMonitor();
	RenderKeyboard();
	RenderNotebooks();
	RenderMug();
	RenderPencilHolder();
	RenderMouse();
}

/***********************************************************
 *  RenderDesk()
 *
 *  Render the textured desk plane.
 ***********************************************************/
void SceneManager::RenderDesk()
{
	// declare the variables for the transformations
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	/*** Set needed transformations before drawing the basic mesh.  ***/
	/*** This same ordering of code should be used for transforming ***/
	/*** and drawing all the basic 3D shapes.                      ***/
	/******************************************************************/
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(20.0f, 1.0f, 10.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 0.0f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Apply the desktop texture and its reflective material.
	SetShaderColor(0.85f, 0.85f, 0.85f, 1.0f);
	if (FindTextureSlot("deskSurface") >= 0)
	{
		SetShaderTexture("deskSurface");
		SetTextureUVScale(1.0f, 1.0f);
	}
	SetShaderMaterial("desk");

	// draw the mesh with transformation values
	m_basicMeshes->DrawPlaneMesh();
	/****************************************************************/
}

/***********************************************************
 *  RenderMonitor()
 *
 *  Render the monitor components with a shared rotation.
 ***********************************************************/
void SceneManager::RenderMonitor()
{
	// declare the variables for the transformations
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	// Rotate all monitor components together.
	const float monitorRotation = 10.0f;

	// Monitor base - rectangular box
	scaleXYZ = glm::vec3(2.0f, 0.2f, 1.3f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = monitorRotation;
	ZrotationDegrees = 0.0f;
	positionXYZ = glm::vec3(0.0f, 0.1f, 0.0f);
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	// Apply and tile the base texture.
	SetShaderMaterial("base");
	SetShaderTexture("monitorBase");
	SetTextureUVScale(1.0f, 1.0f);
	m_basicMeshes->DrawBoxMesh();
	/****************************************************************/

	// Monitor stand - vertical cylinder
	scaleXYZ = glm::vec3(0.18f, 1.8f, 0.18f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = monitorRotation;
	ZrotationDegrees = 0.0f;
	positionXYZ = glm::vec3(0.0f, 0.2f, 0.0f);
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	// Apply the stand texture.
	SetShaderMaterial("stand");
	SetShaderTexture("monitorStand");
	SetTextureUVScale(1.0f, 1.0f);
	m_basicMeshes->DrawCylinderMesh();
	/****************************************************************/

	// Monitor frame - large rectangular box
	scaleXYZ = glm::vec3(5.0f, 2.9f, 0.3f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = monitorRotation;
	ZrotationDegrees = 0.0f;
	positionXYZ = glm::vec3(0.0f, 3.3f, 0.0f);
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	// Tile the frame texture to reduce stretching.
	SetShaderMaterial("frame");
	SetShaderTexture("monitorFrame");
	SetTextureUVScale(1.0f, 1.0f);
	m_basicMeshes->DrawBoxMesh();
	/****************************************************************/

	// Monitor display - thin box in front of the frame
	scaleXYZ = glm::vec3(4.7f, 2.64375f, 0.03f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = monitorRotation;
	ZrotationDegrees = 0.0f;
	// Rotate the display offset with the frame to keep both aligned.
	positionXYZ = glm::vec3(
		glm::rotate(glm::radians(monitorRotation), glm::vec3(0.0f, 1.0f, 0.0f))
		* glm::vec4(0.0f, 3.3f, 0.165f, 1.0f));
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	// Apply the wallpaper without repeating it.
	SetShaderMaterial("display");
	SetShaderTexture("monitorWallpaper");
	SetTextureUVScale(1.0f, 1.0f);
	m_basicMeshes->DrawBoxMesh();
	/****************************************************************/
}

/***********************************************************
 *  RenderColoredBox()
 *
 *  Reuse the same mesh, transformation, color, and material
 *  logic for the smaller objects throughout the desk scene.
 ***********************************************************/
void SceneManager::RenderColoredBox(glm::vec3 scaleXYZ,
	glm::vec3 positionXYZ, glm::vec3 color, std::string materialTag,
	float rotationY)
{
	SetTransformations(scaleXYZ, 0.0f, rotationY, 0.0f, positionXYZ);
	SetShaderColor(color.r, color.g, color.b, 1.0f);
	SetShaderMaterial(materialTag);
	m_basicMeshes->DrawBoxMesh();
}

/***********************************************************
 *  RenderKeyboard()
 *
 *  Render a flattened keyboard base and simplified rows
 *  of keys. Reuse the box mesh to keep geometry low-poly.
 ***********************************************************/
void SceneManager::RenderKeyboard()
{
	const float centerZ = 1.65f;
	RenderColoredBox(glm::vec3(3.65f, 0.10f, 0.92f),
		glm::vec3(0.0f, 0.05f, centerZ), glm::vec3(0.68f, 0.69f, 0.70f),
		"plastic", 0.0f);

	// Four rows of individual keys and a simplified bottom row.
	for (int row = 0; row < 4; row++)
	{
		for (int column = 0; column < 14; column++)
		{
			float x = -1.56f + column * 0.24f;
			float z = centerZ - 0.32f + row * 0.16f;
			RenderColoredBox(glm::vec3(0.20f, 0.045f, 0.13f),
				glm::vec3(x, 0.1225f, z), glm::vec3(0.88f, 0.88f, 0.86f),
				"plastic", 0.0f);
		}
	}

	// Add a space bar and two groups of modifier keys.
	RenderColoredBox(glm::vec3(1.42f, 0.045f, 0.13f),
		glm::vec3(-0.12f, 0.1225f, centerZ + 0.32f),
		glm::vec3(0.88f, 0.88f, 0.86f), "plastic", 0.0f);
	for (int i = 0; i < 3; i++)
	{
		RenderColoredBox(glm::vec3(0.20f, 0.045f, 0.13f),
			glm::vec3(-1.56f + i * 0.24f, 0.1225f, centerZ + 0.32f),
			glm::vec3(0.88f, 0.88f, 0.86f), "plastic", 0.0f);
		RenderColoredBox(glm::vec3(0.20f, 0.045f, 0.13f),
			glm::vec3(0.90f + i * 0.24f, 0.1225f, centerZ + 0.32f),
			glm::vec3(0.88f, 0.88f, 0.86f), "plastic", 0.0f);
	}
}

/***********************************************************
 *  RenderNotebooks()
 *
 *  Render a stack of three notebooks with separate covers
 *  and page blocks, using the same box mesh for each layer.
 ***********************************************************/
void SceneManager::RenderNotebooks()
{
	const glm::vec3 coverColors[] = {
		glm::vec3(0.30f, 0.28f, 0.24f),
		glm::vec3(0.15f, 0.16f, 0.17f),
		glm::vec3(0.42f, 0.47f, 0.53f)
	};

	for (int i = 0; i < 3; i++)
	{
		float width = 1.65f - i * 0.10f;
		float depth = 1.12f - i * 0.06f;
		float y = i * 0.19f;
		float x = -4.02f + i * 0.035f;
		float rotation = (i == 1) ? -4.0f : 2.0f;

		// Bottom cover, page block, and top cover.
		RenderColoredBox(glm::vec3(width, 0.03f, depth),
			glm::vec3(x, y + 0.015f, 0.85f), coverColors[i], "paper", rotation);
		RenderColoredBox(glm::vec3(width - 0.06f, 0.13f, depth - 0.06f),
			glm::vec3(x, y + 0.095f, 0.85f),
			glm::vec3(0.88f, 0.85f, 0.77f), "paper", rotation);
		RenderColoredBox(glm::vec3(width, 0.03f, depth),
			glm::vec3(x, y + 0.175f, 0.85f), coverColors[i], "paper", rotation);
	}
}

/***********************************************************
 *  RenderMug()
 *
 *  Create a ceramic mug from a cylinder and a torus handle.
 *  A recessed dark surface represents coffee inside the mug.
 ***********************************************************/
void SceneManager::RenderMug()
{
	const float x = -2.65f;
	const float z = 1.10f;
	SetShaderMaterial("ceramic");
	SetShaderColor(0.20f, 0.21f, 0.22f, 1.0f);

	// Draw the cylinder without its top so the coffee is recessed.
	SetTransformations(glm::vec3(0.34f, 0.78f, 0.34f),
		0.0f, 0.0f, 0.0f, glm::vec3(x, 0.0f, z));
	m_basicMeshes->DrawCylinderMesh(false, true, true);

	// Draw a dark coffee surface just below the rim.
	SetShaderMaterial("plastic");
	SetShaderColor(0.10f, 0.065f, 0.04f, 1.0f);
	SetTransformations(glm::vec3(0.325f, 0.02f, 0.325f),
		0.0f, 0.0f, 0.0f, glm::vec3(x, 0.68f, z));
	m_basicMeshes->DrawCylinderMesh(true, false, false);

	// The torus is already in the XY plane, so it forms a side handle.
	SetShaderMaterial("ceramic");
	SetShaderColor(0.20f, 0.21f, 0.22f, 1.0f);
	SetTransformations(glm::vec3(0.19f, 0.23f, 0.19f),
		0.0f, 0.0f, 0.0f, glm::vec3(x + 0.37f, 0.44f, z));
	m_basicMeshes->DrawTorusMesh();

	// Rotate the torus horizontally to make a rounded lip.
	SetTransformations(glm::vec3(0.28f, 0.28f, 0.12f),
		90.0f, 0.0f, 0.0f, glm::vec3(x, 0.78f, z));
	m_basicMeshes->DrawTorusMesh();
}

/***********************************************************
 *  RenderPencilHolder()
 *
 *  Build an open pencil holder from box meshes and use
 *  cylinders and cones for three pencils of different heights.
 ***********************************************************/
void SceneManager::RenderPencilHolder()
{
	const float x = 3.40f;
	const float z = 0.65f;
	const glm::vec3 holderColor(0.86f, 0.86f, 0.83f);

	// Build the bottom and four sides, leaving the top open.
	RenderColoredBox(glm::vec3(0.72f, 0.08f, 0.72f),
		glm::vec3(x, 0.04f, z), holderColor, "ceramic", 0.0f);
	for (int side = -1; side <= 1; side += 2)
	{
		RenderColoredBox(glm::vec3(0.07f, 0.76f, 0.72f),
			glm::vec3(x + side * 0.325f, 0.46f, z), holderColor, "ceramic", 0.0f);
		RenderColoredBox(glm::vec3(0.58f, 0.76f, 0.07f),
			glm::vec3(x, 0.46f, z + side * 0.325f), holderColor, "ceramic", 0.0f);
	}

	// Pencil shafts and pointed tips share the same position and rotation.
	const glm::vec3 pencilColors[] = {
		glm::vec3(0.19f, 0.20f, 0.21f),
		glm::vec3(0.56f, 0.42f, 0.22f),
		glm::vec3(0.29f, 0.31f, 0.35f)
	};
	for (int i = 0; i < 3; i++)
	{
		float height = 1.35f + i * 0.13f;
		float tilt = 8.0f - i * 7.0f;
		glm::vec3 base(x - 0.14f + i * 0.14f, 0.08f, z - 0.09f + i * 0.09f);
		SetShaderMaterial("plastic");
		SetShaderColor(pencilColors[i].r, pencilColors[i].g, pencilColors[i].b, 1.0f);
		SetTransformations(glm::vec3(0.038f, height, 0.038f),
			0.0f, 0.0f, tilt, base);
		m_basicMeshes->DrawCylinderMesh(false, false, true);

		// Rotate the tip offset to keep it attached to the angled shaft.
		glm::vec3 tip = base + glm::vec3(glm::rotate(glm::radians(tilt),
			glm::vec3(0.0f, 0.0f, 1.0f)) * glm::vec4(0.0f, height, 0.0f, 0.0f));
		SetShaderColor(0.66f, 0.53f, 0.37f, 1.0f);
		SetTransformations(glm::vec3(0.038f, 0.15f, 0.038f),
			0.0f, 0.0f, tilt, tip);
		m_basicMeshes->DrawConeMesh(false);
	}
}

/***********************************************************
 *  RenderMouse()
 *
 *  Use a flattened cylinder for the small mouse in the
 *  reference photograph and a narrow box for its scroll detail.
 ***********************************************************/
void SceneManager::RenderMouse()
{
	SetShaderMaterial("plastic");
	SetShaderColor(0.88f, 0.88f, 0.86f, 1.0f);
	SetTransformations(glm::vec3(0.27f, 0.13f, 0.43f),
		0.0f, 0.0f, 0.0f, glm::vec3(2.40f, 0.0f, 1.65f));
	m_basicMeshes->DrawCylinderMesh();
	RenderColoredBox(glm::vec3(0.045f, 0.025f, 0.13f),
		glm::vec3(2.40f, 0.1425f, 1.52f), glm::vec3(0.55f), "plastic", 0.0f);
}