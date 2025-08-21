#pragma once

#include <string>
#include <vector>

#include "components/simple_scene.h"
#include "components/transform.h"
#include "core/gpu/frame_buffer.h"


namespace m2
{
    struct LightInfo
    {
        glm::vec3 position;
        glm::vec3 color;
        float radius;
    };

    class Tema1 : public gfxc::SimpleScene
    {
     public:
        Tema1();
        ~Tema1();

        void Init() override;

     private:
        void FrameStart() override;
        void Update(float deltaTimeSeconds) override;
        void FrameEnd() override;

        void OnInputUpdate(float deltaTime, int mods) override;
        void OnKeyPress(int key, int mods) override;
        void OnKeyRelease(int key, int mods) override;
        void OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY) override;
        void OnMouseBtnPress(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY) override;
        void OnWindowResize(int width, int height) override;

        void LoadShader(const std::string &fileName);

        //std::vector<VertexFormat> Tema1::GenerateTerrain();
        void Tema1::CreateFramebuffer(int width, int height);
        void Tema1::RenderMeshInstanced(Mesh* mesh, Shader* shader, const glm::mat4& modelMatrix, int instances, const glm::vec3& color);

        void Tema1::GenerateVertices(int m, int n);

        glm::vec3 Tema1::evaluateCubicBezier(float t);
        float Tema1::findClosestPointOnCubicBezier(glm::vec2 vertex, glm::vec3& closestPoint);
        float Tema1::deformHeight(float yb, float h, float dClosest, float rCascade);

        void Tema1::GenerateBezier();
        void Tema1::ComputeNormals();
        std::vector<unsigned int> Tema1::GenerateIndices();

     private:
        FrameBuffer *frameBuffer;
        FrameBuffer *lightBuffer;
        std::vector<LightInfo> lights;
        int outputType;

        unsigned int framebuffer_object;
        unsigned int color_texture;
        unsigned int depth_texture;
        unsigned int type;

        int m, n;
        float scale;
        float hmax;
        float radius;

        glm::vec3 center;
        std::vector<VertexFormat> vertices;
        std::vector<unsigned int> indices;

        float radiusCascade;
        glm::vec3 P0;
        glm::vec3 P1;
        glm::vec3 P2;
        glm::vec3 P3;
    };
}   // namespace m2
