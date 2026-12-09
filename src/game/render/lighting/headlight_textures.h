#pragma once

namespace nfs::render {
struct ShaderBase;

// Builds the headlight falloff ramp and binds the two headlight textures.
class HeadlightTextures final {
public:
    static void BuildRamp();
    static void Bind(const ShaderBase& shader);
};

}  // namespace nfs::render
