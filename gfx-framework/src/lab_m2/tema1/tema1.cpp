#include "lab_m2/tema1/tema1.h"

#include <vector>
#include <iostream>
#include <glm/gtc/noise.hpp>
#include <glm/gtx/compatibility.hpp>

using namespace std;
using namespace m2;


//Generates a random value between 0 and 1.
inline float Rand01()
{
    return rand() / static_cast<float>(RAND_MAX);
}

/*
 *  To find out more about `FrameStart`, `Update`, `FrameEnd`
 *  and the order in which they are called, see `world.cpp`.
 */


Tema1::Tema1()
{

}


Tema1::~Tema1()
{
}

void Tema1::GenerateVertices(int m, int n)
{
    vertices.clear();
    float x, z, d;
    float noiseScale = 0.1f;
    float noiseAmplitude = 10.0f;
    float transitionStart = 1.0f;
    float transitionEnd = 1.3f;

    for (int i = 0; i < m ; i++) {
        for (int j = 0; j < n ; j++) {
            float x = (j - n / 2.0f) * scale;
            float z = (i - m / 2.0f) * scale;
            float y, baseHeight;
            float t;

            d = (sqrt(pow(x, 2) + pow(z, 2))) / radius;
            if (d < 1)
            {
                y = (pow(d, 2) / 2.0)* hmax;
            }
            else if (sqrt(x * x + z * z) > radius * 2.5f)
            {
                baseHeight = 13.0f;
                glm::vec3 noiseInput(x * noiseScale, z * noiseScale, 0.0f);
                float noise = glm::perlin(noiseInput);
                t = glm::smoothstep(transitionStart, transitionEnd, d);
                y = glm::lerp(baseHeight, baseHeight + noise * noiseAmplitude, t);
            }
            else
            {
                baseHeight = (1 - (pow((2 - d), 2) / 2.0)) * hmax;
                glm::vec3 noiseInput(x * noiseScale, z * noiseScale, 0.0f);
                float noise = glm::perlin(noiseInput);
                t = glm::smoothstep(transitionStart, transitionEnd, d);
                y = glm::lerp(baseHeight, baseHeight + noise * noiseAmplitude, t);
            }
            vertices.push_back({ glm::vec3(x, y, z), glm::vec3(0.0f) });
        }
    }
}

glm::vec3 Tema1::evaluateCubicBezier(float t)
{
    float oneMinusT = 1.0f - t;
    return oneMinusT * oneMinusT * oneMinusT * P0
        + 3.0f * oneMinusT * oneMinusT * t * P1
        + 3.0f * oneMinusT * t * t * P2
        + t * t * t * P3;
}

float Tema1::deformHeight(float yb, float h, float dBezier, float rCascade) {

    //Clamp
    float normalizedDistance = glm::clamp(dBezier / rCascade, 0.0f, 1.0f);
    // Sinus calculus
    float influence = 1.0f - sin((M_PI / 2.0f) - normalizedDistance * (M_PI / 2.0f));
    // Interpolare
    return glm::lerp(yb, h, influence);
}

float Tema1::findClosestPointOnCubicBezier(glm::vec2 vertex, glm::vec3& closestPoint)
{
    float minDistance = std::numeric_limits<float>::max();
    float tStep = 0.001f;

    for (float t = 0.0f; t <= 1.0f; t += tStep) {
        glm::vec3 bezier3DPoint = evaluateCubicBezier(t);
        glm::vec2 bezierPoint = glm::vec2(bezier3DPoint.x, bezier3DPoint.z);
        float distance = glm::distance(vertex, bezierPoint);

        if (distance < minDistance) {
            minDistance = distance;
            closestPoint = bezier3DPoint;
        }
    }
    return minDistance;
}

void Tema1::GenerateBezier()
{
    for (int i = 0; i < vertices.size(); i++) {

        glm::vec3 position = vertices[i].position;
        glm::vec2 vertexXZ = glm::vec2(vertices[i].position.x, vertices[i].position.z);
        float originalHeight = position.y;

        glm::vec3 closestPoint;
        float dBezier = findClosestPointOnCubicBezier(vertexXZ, closestPoint);
        float yb = closestPoint.y;

        vertices[i].position.y = deformHeight(yb, originalHeight, dBezier, radiusCascade);
    }
}

void Tema1::ComputeNormals() 
{
    for (int i = 1; i < m - 1; i++) {
        for (int j = 1; j < n - 1; j++) {
            glm::vec3 dx = vertices[(i * n) + j + 1].position - vertices[(i * n) + j - 1].position;
            glm::vec3 dz = vertices[(i * n) + j + n].position - vertices[(i * n) + j - n].position;
            if (glm::length(dx) > 0.0f && glm::length(dz) > 0.0f) {
                vertices[(i * n) + j].normal = glm::normalize(glm::cross(dz, dx));
            }
            else {
                vertices[(i * n) + j].normal = glm::vec3(0.0f, 1.0f, 0.0f);
            }
        }
    }
}

std::vector<unsigned int> Tema1::GenerateIndices()
{
    for (unsigned int i = 0; i < m - 1; i++) {
        for (unsigned int j = 0; j < n - 1; j++) {
            indices.insert(indices.end(), { (i * n) + j, (i + 1) * n + j, (i * n) + (j + 1) });
            indices.insert(indices.end(), { (i * n) + (j + 1), (i + 1) * n + j, (i + 1) * n + (j + 1) });
        }
    }
    return indices;
}

void Tema1::Init()
{
    outputType = 6;

    m = 200;
    n = 200;
    scale = 0.5f;
    hmax = 15.0f;
    radius = 12.0f;
    radiusCascade = 2.2f;
    P0 = glm::vec3(1.0f, 0.0f, 1.0f);
    P1 = glm::vec3(15.5f, 5.0f, 15.5f);
    P2 = glm::vec3(6.5f, 13.5f, 6.5f);
    P3 = glm::vec3(17.5f, 15.5f, 17.5f);

    auto camera = GetSceneCamera();
    camera->SetPositionAndRotation(glm::vec3(0, 0, 0), glm::quat(glm::vec3(-20 * TO_RADIANS, 0, 0)));
    camera->Update();

    TextureManager::LoadTexture(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::TEXTURES), "ground.jpg");

    // Load a mesh from file into GPU memory
    {
        Mesh* mesh = new Mesh("sphere");
        mesh->LoadMesh(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::MODELS, "primitives"), "sphere.obj");
        mesh->UseMaterials(false);
        meshes[mesh->GetMeshID()] = mesh;
    }

    {
        Mesh* mesh = new Mesh("quad");
        mesh->LoadMesh(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::MODELS, "primitives"), "quad.obj");
        mesh->UseMaterials(false);
        meshes[mesh->GetMeshID()] = mesh;
    }

    LoadShader("Render2Texture");
    LoadShader("Composition");
    LoadShader("LightPass");

    std::string shaderPath = PATH_JOIN(window->props.selfDir, SOURCE_PATH::M2, "tema1", "shaders");

    // Create a shader program for terrain rendering

    auto resolution = window->GetResolution();

    frameBuffer = new FrameBuffer();
    frameBuffer->Generate(resolution.x, resolution.y, 3);
    //frameBuffer contains 3 textures (position, normal and color)

    lightBuffer = new FrameBuffer();
    lightBuffer->Generate(resolution.x, resolution.y, 1, false);
    //lightBuffer contains 1 texture (light accumulation)

    GenerateVertices(m, n);
    GenerateBezier();
    ComputeNormals();
    std::vector<unsigned int> indices = GenerateIndices();
    meshes["surface"] = new Mesh("terrain");
    meshes["surface"]->InitFromData(vertices, indices);

    LightInfo lightInfo;
    for (int i = 0; i < 10; ++i)
    {
        // TODO(student): Set lightInfo with random position, random color
        // and a random radius for each light source.
        // You can use the Rand01 function defined above.
        // The chosen position is between (-10, 0, -10) and (10, 3, 10)
        // The chosen color is between (0, 0, 0) and (1, 1, 1).
        // The chosen radius is between 3 and 4.

        lightInfo.position = glm::vec3((Rand01() - 0.5) * 6.0, Rand01() * 8, (Rand01() - 0.5) * 6.0);
        lightInfo.color = glm::vec3(Rand01(), Rand01(), Rand01());
        lightInfo.radius = Rand01() + 2.5f;

        lights.push_back(lightInfo);
    }
    for (int i = 0; i < 10; ++i)
    {
        // TODO(student): Set lightInfo with random position, random color
        // and a random radius for each light source.
        // You can use the Rand01 function defined above.
        // The chosen position is between (-10, 0, -10) and (10, 3, 10)
        // The chosen color is between (0, 0, 0) and (1, 1, 1).
        // The chosen radius is between 3 and 4.

        lightInfo.position = glm::vec3((Rand01() - 0.5) * 12.0, Rand01() * 10, (Rand01() - 0.5) * 12.0);
        lightInfo.color = glm::vec3(Rand01(), Rand01(), Rand01());
        lightInfo.radius = Rand01() + 2.5f;

        lights.push_back(lightInfo);
    }
    for (int i = 0; i < 10; ++i)
    {
        // TODO(student): Set lightInfo with random position, random color
        // and a random radius for each light source.
        // You can use the Rand01 function defined above.
        // The chosen position is between (-10, 0, -10) and (10, 3, 10)
        // The chosen color is between (0, 0, 0) and (1, 1, 1).
        // The chosen radius is between 3 and 4.

        lightInfo.position = glm::vec3((Rand01() - 0.5) * 20.0, Rand01() * 15, (Rand01() - 0.5) * 20);
        lightInfo.color = glm::vec3(Rand01(), Rand01(), Rand01());
        lightInfo.radius = Rand01() + 3;

        lights.push_back(lightInfo);
    }
    
}


void Tema1::FrameStart()
{
}

void Tema1::RenderMeshInstanced(Mesh* mesh, Shader* shader, const glm::mat4& modelMatrix, int instances, const glm::vec3& color)
{
    if (!mesh || !shader || !shader->GetProgramID())
        return;

    // Render an object using the specified shader
    glUseProgram(shader->program);

    // Bind model matrix
    GLint loc_model_matrix = glGetUniformLocation(shader->program, "Model");
    glUniformMatrix4fv(loc_model_matrix, 1, GL_FALSE, glm::value_ptr(modelMatrix));

    // Bind view matrix
    glm::mat4 viewMatrix = GetSceneCamera()->GetViewMatrix();
    int loc_view_matrix = glGetUniformLocation(shader->program, "View");
    glUniformMatrix4fv(loc_view_matrix, 1, GL_FALSE, glm::value_ptr(viewMatrix));

    // Bind projection matrix
    glm::mat4 projectionMatrix = GetSceneCamera()->GetProjectionMatrix();
    int loc_projection_matrix = glGetUniformLocation(shader->program, "Projection");
    glUniformMatrix4fv(loc_projection_matrix, 1, GL_FALSE, glm::value_ptr(projectionMatrix));

    // Draw the object instanced
    glBindVertexArray(mesh->GetBuffers()->m_VAO);
    glDrawElementsInstanced(mesh->GetDrawMode(), static_cast<int>(mesh->indices.size()), GL_UNSIGNED_INT, (void*)0, instances);
}

void Tema1::Update(float deltaTimeSeconds)
{
    auto camera = GetSceneCamera();
    ClearScreen();
    frameBuffer->Bind();

    for (auto& l : lights)
    {
        // TODO(student): Move the light sources in an orbit around the center of the scene.
        // The orbit is in the xoz plane. Compute rotationRadians for the current frame 
        // such that the light sources rotate 6 degrees/second. Use deltaTimeSeconds.
        float rotationRadians = RADIANS(6 * deltaTimeSeconds);

        glm::mat4 rotateMatrix = glm::rotate(glm::mat4(1.0f), rotationRadians, glm::vec3(0, 1, 0));
        l.position = rotateMatrix * glm::vec4(l.position, 1.0f);
    }

    // ------------------------------------------------------------------------
    // Deferred rendering pass
    {
        frameBuffer->Bind();

        auto shader = shaders["Render2Texture"];

        TextureManager::GetTexture("default.png")->BindToTextureUnit(GL_TEXTURE0);

        // Render a simple point light bulb for each light (for debugging purposes)
        TextureManager::GetTexture("default.png")->BindToTextureUnit(GL_TEXTURE0);
        for (auto &l : lights)
        {
            auto model = glm::translate(glm::mat4(1), l.position);
            model = glm::scale(model, glm::vec3(0.2f));
            RenderMesh(meshes["sphere"], shader, model);
        }

        TextureManager::GetTexture("ground.jpg")->BindToTextureUnit(GL_TEXTURE0);
        RenderMesh(meshes["surface"], shader, glm::vec3(0, 0, 0), glm::vec3(0.5f));
    }

    // ------------------------------------------------------------------------
    // Lighting pass
    {
        glm::vec3 ambientLight(0.4f);
        //Set the initial light accumulation in each pixel to be equal to the ambient light.
        lightBuffer->SetClearColor(glm::vec4(ambientLight.x, ambientLight.y, ambientLight.z, 1.0f));
        lightBuffer->Bind();
        glClearColor(0, 0, 0, 1);

        // Enable buffer color accumulation
        glDepthMask(GL_FALSE);
        glEnable(GL_BLEND);
        glBlendEquation(GL_FUNC_ADD);
        glBlendFunc(GL_ONE, GL_ONE);

        auto shader = shaders["LightPass"];
        shader->Use();

        {
            int texturePositionsLoc = shader->GetUniformLocation("texture_position");
            glUniform1i(texturePositionsLoc, 0);
            frameBuffer->BindTexture(0, GL_TEXTURE0);
        }

        {
            int textureNormalsLoc = shader->GetUniformLocation("texture_normal");
            glUniform1i(textureNormalsLoc, 1);
            frameBuffer->BindTexture(1, GL_TEXTURE0 + 1);
        }

        auto camera = GetSceneCamera();
        glm::vec3 cameraPos = camera->m_transform->GetWorldPosition();
        int loc_eyePosition = shader->GetUniformLocation("eye_position");
        glUniform3fv(loc_eyePosition, 1, glm::value_ptr(cameraPos));

        auto resolution = window->GetResolution();
        int loc_resolution = shader->GetUniformLocation("resolution");
        glUniform2i(loc_resolution, resolution.x, resolution.y);

        //Front face culling
        glEnable(GL_CULL_FACE);
        glCullFace(GL_FRONT);

        for (auto& lightInfo : lights)
        {
            // TODO(student): Set the shader uniforms 'light_position', 'light_color' and 'light_radius'
            // with the values from the light source. Use shader 'shader'.
            glUniform3fv(glGetUniformLocation(shader->GetProgramID(), "light_position"), 1, glm::value_ptr(lightInfo.position));
            glUniform3fv(glGetUniformLocation(shader->GetProgramID(), "light_color"), 1, glm::value_ptr(lightInfo.color));
            glUniform1f(glGetUniformLocation(shader->GetProgramID(), "light_radius"), lightInfo.radius);


            // TODO(student): Draw the mesh "sphere" at the position of the light source
            // and scaled 2 times the light source radius.
            // Use RenderMesh(mesh, shader, position, scale). Use shader 'shader'.
            RenderMesh(meshes["sphere"], shader, lightInfo.position, glm::vec3(2 * lightInfo.radius));

        }

        glDisable(GL_CULL_FACE);

        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    // ------------------------------------------------------------------------
    // Composition pass
    {
        FrameBuffer::BindDefault();

        auto shader = shaders["Composition"];
        shader->Use();

        int outputTypeLoc = shader->GetUniformLocation("output_type");
        glUniform1i(outputTypeLoc, outputType);

        {
            int texturePositionsLoc = shader->GetUniformLocation("texture_position");
            glUniform1i(texturePositionsLoc, 1);
            frameBuffer->BindTexture(0, GL_TEXTURE0 + 1);
        }

        {
            int textureNormalsLoc = shader->GetUniformLocation("texture_normal");
            glUniform1i(textureNormalsLoc, 2);
            frameBuffer->BindTexture(1, GL_TEXTURE0 + 2);
        }

        {
            int textureColorLoc = shader->GetUniformLocation("texture_color");
            glUniform1i(textureColorLoc, 3);
            frameBuffer->BindTexture(2, GL_TEXTURE0 + 3);
        }

        {
            int textureDepthLoc = shader->GetUniformLocation("texture_depth");
            glUniform1i(textureDepthLoc, 4);
            frameBuffer->BindDepthTexture(GL_TEXTURE0 + 4);
        }

        {
            int textureLightLoc = shader->GetUniformLocation("texture_light");
            glUniform1i(textureLightLoc, 5);
            lightBuffer->BindTexture(0, GL_TEXTURE0 + 5);
        }

        // Render the object again but with different properties
        RenderMesh(meshes["quad"], shader, glm::vec3(0, 0, 0));
    }
}


void Tema1::FrameEnd()
{
    DrawCoordinateSystem();
}


void Tema1::LoadShader(const std::string &name)
{
    std::string shaderPath = PATH_JOIN(window->props.selfDir, SOURCE_PATH::M2, "tema1", "shaders");

    // Create a shader program for particle system
    {
        Shader *shader = new Shader(name);
        shader->AddShader(PATH_JOIN(shaderPath, name + ".VS.glsl"), GL_VERTEX_SHADER);
        shader->AddShader(PATH_JOIN(shaderPath, name + ".FS.glsl"), GL_FRAGMENT_SHADER);

        shader->CreateAndLink();
        shaders[shader->GetName()] = shader;
    }
}

void Tema1::CreateFramebuffer(int width, int height)
{
    // TODO(student): In this method, use the attributes
    // 'framebuffer_object', 'color_texture'
    // declared in Tema_1.h

    // TODO(student): Generate and bind the framebuffer
    glGenFramebuffers(1, &framebuffer_object);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_object);

    // TODO(student): Generate and bind the color texture
    glGenTextures(1, &color_texture);
    glBindTexture(GL_TEXTURE_CUBE_MAP, color_texture);

    // TODO(student): Initialize the color textures
    for (int i = 0; i < 6; i++) {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB,
            width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    }


    if (color_texture) {
        //cubemap params
        glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);

        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        if (GLEW_EXT_texture_filter_anisotropic) {
            float maxAnisotropy;

            glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAnisotropy);
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, maxAnisotropy);
        }
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        // Bind the color textures to the framebuffer as a color attachments
        glFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, color_texture, 0);

        glGenerateMipmap(GL_TEXTURE_CUBE_MAP);

        std::vector<GLenum> draw_textures;
        draw_textures.push_back(GL_COLOR_ATTACHMENT0);
        glDrawBuffers(draw_textures.size(), &draw_textures[0]);

    }

    // TODO(student): Generate and bind the depth texture
    glGenTextures(1, &depth_texture);
    glBindTexture(GL_TEXTURE_CUBE_MAP, depth_texture);

    // TODO(student): Initialize the depth textures
    glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X, 0, GL_DEPTH_COMPONENT, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_Y, 0, GL_DEPTH_COMPONENT, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_Z, 0, GL_DEPTH_COMPONENT, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexImage2D(GL_TEXTURE_CUBE_MAP_NEGATIVE_X, 0, GL_DEPTH_COMPONENT, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexImage2D(GL_TEXTURE_CUBE_MAP_NEGATIVE_Y, 0, GL_DEPTH_COMPONENT, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexImage2D(GL_TEXTURE_CUBE_MAP_NEGATIVE_Z, 0, GL_DEPTH_COMPONENT, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);


    if (depth_texture) {
        glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, depth_texture, 0);
    }

    glCheckFramebufferStatus(GL_FRAMEBUFFER);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);



}


/*
 *  These are callback functions. To find more about callbacks and
 *  how they behave, see `input_controller.h`.
 */


void Tema1::OnInputUpdate(float deltaTime, int mods)
{
    // Treat continuous update based on input
}


void Tema1::OnKeyPress(int key, int mods)
{
    // Add key press event

    // These are the key mappings for compositing different passes.
    // What does each key seem to activate? Where can you find the
    // answer? Examine the source code to find out!
    int index = key - GLFW_KEY_0;
    if (index >= 0 && index <= 9)
    {
        outputType = index;
    }
}


void Tema1::OnKeyRelease(int key, int mods)
{
    // Add key release event
}


void Tema1::OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY)
{
    // Add mouse move event
}


void Tema1::OnMouseBtnPress(int mouseX, int mouseY, int button, int mods)
{
    // Add mouse button press event
}


void Tema1::OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods)
{
    // Add mouse button release event
}


void Tema1::OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY)
{
    // Treat mouse scroll event
}


void Tema1::OnWindowResize(int width, int height)
{
    // Treat window resize event
    frameBuffer->Resize(width, height, 32);
    lightBuffer->Resize(width, height, 32);
}
