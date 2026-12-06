#include "WorldRenderer.hpp"

#include "PrecompilerHeader.hpp"

#include <glm/gtc/matrix_transform.hpp>

#include "Graphics/IRendererBackend.hpp"
#include "Math/Frustum.hpp"
#include "World/ChunkMesher.hpp"
#include "World/World.hpp"

namespace
{
const glm::vec3 OPAQUE_MARKER_COLOR(0.0f, 0.8f, 0.0f);
const glm::vec3 WATER_MARKER_COLOR(0.0f, 0.4f, 1.0f);
const glm::vec3 PREPARE_MARKER_COLOR(1.0f, 0.6f, 0.0f);

glm::mat4 getChunkModelMatrix(const Chunk& chunk)
{
    glm::vec3 worldPos(
        chunk.getChunkX() * CHUNK_SIZE,
        0.f,
        chunk.getChunkZ() * CHUNK_SIZE
    );
    return glm::translate(glm::mat4(1.0f), worldPos);
}
}

WorldRenderer::WorldRenderer(IRendererBackend& renderer)
    : m_renderer(renderer)
{
}

void WorldRenderer::uploadIfDirty(Chunk& chunk, ChunkManager& chunkManager)
{
    if (!chunk.isDirty())
    {
        return;
    }

    int x = chunk.getChunkX();
    int z = chunk.getChunkZ();

    ChunkNeighbors neighbors;
    neighbors.left = chunkManager.getChunk(x - 1, z);
    neighbors.right = chunkManager.getChunk(x + 1, z);
    neighbors.back = chunkManager.getChunk(x, z - 1);
    neighbors.front = chunkManager.getChunk(x, z + 1);

    m_renderer.DebBeginEvent(PREPARE_MARKER_COLOR, "Remesh chunk (%d, %d)", x, z);
    m_renderer.DebBeginEvent(PREPARE_MARKER_COLOR, "Mesh chunk");
    ChunkMesher::generateMesh(chunk, neighbors);
    m_renderer.DebEndEvent();
    m_renderer.uploadMesh(chunk.getMeshHandle(), chunk.getQuads());
    m_renderer.uploadMesh(chunk.getTransparentMeshHandle(), chunk.getTransparentQuads());
    m_renderer.DebEndEvent();

    chunk.setDirty(false);
}

void WorldRenderer::draw(World& world, const Frustum& frustum)
{
    ChunkManager& chunkManager = world.GetChunkManager();

    m_visibleChunks.clear();
    for (auto& [id, chunk] : chunkManager.getChunks())
    {
        if (frustum.intersectsChunk(*chunk))
        {
            m_visibleChunks.push_back(chunk.get());
        }
    }

    const auto dirtyCount = std::ranges::count_if(m_visibleChunks,
        [](const Chunk* chunk) { return chunk->isDirty(); });
    if (dirtyCount > 0)
    {
        m_renderer.DebBeginEvent(PREPARE_MARKER_COLOR, "Upload dirty chunks: %lld chunks",
            static_cast<long long>(dirtyCount));
        for (Chunk* chunk : m_visibleChunks)
        {
            uploadIfDirty(*chunk, chunkManager);
        }
        m_renderer.DebEndEvent();
    }

    // First pass: draw all opaque geometry
    m_renderer.DebBeginEvent(OPAQUE_MARKER_COLOR, "Draw opaque chunks");
    unsigned int opaqueIndex = 0;
    for (Chunk* chunk : m_visibleChunks)
    {
        m_renderer.DebBeginEvent(OPAQUE_MARKER_COLOR, "Draw chunk #%u (%d, %d)",
            opaqueIndex, chunk->getChunkX(), chunk->getChunkZ());
        m_renderer.draw(chunk->getMeshId(), getChunkModelMatrix(*chunk));
        m_renderer.DebEndEvent();
        ++opaqueIndex;
    }
    m_renderer.DebEndEvent();

    // Second pass: draw transparent geometry (water) with depth write disabled
    m_renderer.DebBeginEvent(WATER_MARKER_COLOR, "Draw water chunks (alpha blend, no depth write)");
    m_renderer.beginTransparentPass();
    unsigned int waterIndex = 0;
    for (Chunk* chunk : m_visibleChunks)
    {
        if (chunk->getTransparentQuads().empty())
        {
            continue;
        }

        m_renderer.DebBeginEvent(WATER_MARKER_COLOR, "Draw chunk #%u (%d, %d)",
            waterIndex, chunk->getChunkX(), chunk->getChunkZ());
        m_renderer.draw(chunk->getTransparentMeshId(), getChunkModelMatrix(*chunk));
        m_renderer.DebEndEvent();
        ++waterIndex;
    }
    m_renderer.endTransparentPass();
    m_renderer.DebEndEvent();
}

void WorldRenderer::prepareAllChunks(World& world)
{
    ChunkManager& chunkManager = world.GetChunkManager();
    const size_t chunkCount = chunkManager.getChunks().size();

    m_renderer.DebBeginEvent(PREPARE_MARKER_COLOR, "Prepare all chunks: %zu chunks", chunkCount);
    for (auto& [id, chunk] : chunkManager.getChunks())
    {
        uploadIfDirty(*chunk, chunkManager);
    }
    m_renderer.DebEndEvent();
}
