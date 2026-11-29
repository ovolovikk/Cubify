#pragma once

#include <vector>

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

#include "Graphics/Mesh/MeshHandle.hpp"
#include "Graphics/Mesh/MeshId.hpp"
#include "Graphics/Mesh/Quad.hpp"
#include "World/WorldSettings.hpp"

class IRendererBackend
{
public:
    virtual ~IRendererBackend() = default;

    virtual void resize(int width, int height) = 0;

    virtual void beginFrame() = 0;
    virtual void endFrame() = 0;
    virtual void beginTransparentPass() = 0;
    virtual void endTransparentPass() = 0;

    virtual void DebBeginEvent(const glm::vec3& color, const char* format, ...) = 0;
    virtual void DebEndEvent() = 0;

    virtual void setViewProjection(const glm::mat4& view, const glm::mat4& projection) = 0;
    virtual void setWorldSettings(const WorldSettings& settings) = 0;

    virtual void uploadMesh(MeshHandle& mesh, const std::vector<Quad>& quads) = 0;
    virtual void draw(MeshId mesh, const glm::mat4& model) = 0;

    virtual bool captureBackBufferInsideFrame(const char* filePath) = 0;
};
