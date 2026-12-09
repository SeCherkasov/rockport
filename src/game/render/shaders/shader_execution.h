#pragma once

namespace nfs::render {
struct ShaderBase;

// Owns the ordering of shader hooks, effect passes and current-shader state.
class ShaderExecution final {
public:
    static long Begin(ShaderBase& shader);
    static long End(ShaderBase& shader);
    static long BeginPass(ShaderBase& shader, unsigned pass);
    static long Commit(ShaderBase& shader);
    static long EndPass(ShaderBase& shader);
    static long DisableTextureTransforms();
};

}  // namespace nfs::render
