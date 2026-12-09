#pragma once

namespace nfs::render {
struct ShaderBase;

// Creates the fixed parameter table and initial technique state of a shader.
class ShaderParameters final {
public:
    static void Initialize(ShaderBase& shader);

private:
    static void InitializeEntry(ShaderBase& shader, unsigned index);
};

}  // namespace nfs::render
