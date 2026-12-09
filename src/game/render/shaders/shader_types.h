#pragma once

#include "platform/render/materials.h"

#include "platform/render.h"
#include "core/original.h"
#include <cstddef>

namespace nfs::render {

// The material contract addresses entries by index; preserve its order and size.
struct ShaderParam {
    char name[0x20];
    unsigned hash;
    platform::render::MaterialParameter* handle;
};
static_assert(sizeof(ShaderParam) == 0x28);
static_assert(offsetof(ShaderParam, hash) == 0x20);
static_assert(offsetof(ShaderParam, handle) == 0x24);
inline constexpr unsigned kShaderParamCount = 102;

// Shared binary layout of the base shader and its fourteen shader families.
// Build (0x006D5C10) fills the per-level candidates; SelectAll (0x006D7500)
// chooses a candidate and publishes its handle, pass count and program flag.
struct ShaderBase {
    // Gather the mesh's sixteen palette matrices before reading the current
    // shader and publishing its BLENDMATRICES parameter (0x006C7F50).
    static long PublishMatrixPalette(const void* matrices,
                                     const unsigned char* mesh);

    const void* vptr;
    unsigned formatIndex;
    unsigned vertexStride;
    unsigned techniqueIndex;
    platform::render::MaterialTechnique* technique;
    unsigned passCount;
    unsigned techniqueIndices[4];  // -1 marks a missing candidate.
    int shaderLevels[4];          // -1 until a supported technique is found.
    int maximumDetailLevel;
    int selectedDetailLevel;
    unsigned char usesShaderProgram;
    unsigned char unk_41[3];
    ShaderParam* params;
    platform::render::Material* material;
    void* vertexDeclaration;
};
static_assert(sizeof(ShaderBase) == 0x50);
static_assert(offsetof(ShaderBase, formatIndex) == 4);
static_assert(offsetof(ShaderBase, vertexStride) == 8);
static_assert(offsetof(ShaderBase, techniqueIndex) == 0xc);
static_assert(offsetof(ShaderBase, technique) == 0x10);
static_assert(offsetof(ShaderBase, passCount) == 0x14);
static_assert(offsetof(ShaderBase, techniqueIndices) == 0x18);
static_assert(offsetof(ShaderBase, shaderLevels) == 0x28);
static_assert(offsetof(ShaderBase, maximumDetailLevel) == 0x38);
static_assert(offsetof(ShaderBase, selectedDetailLevel) == 0x3c);
static_assert(offsetof(ShaderBase, usesShaderProgram) == 0x40);
static_assert(offsetof(ShaderBase, params) == 0x44);
static_assert(offsetof(ShaderBase, material) == 0x48);
static_assert(offsetof(ShaderBase, vertexDeclaration) == 0x4c);


}  // namespace nfs::render
