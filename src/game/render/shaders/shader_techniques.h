#pragma once

namespace nfs::render {
struct ShaderBase;
struct ShaderTechniqueEntries;

// Builds declarations, filters supported techniques and selects detail levels.
class ShaderTechniques final {
public:
    static void Build(ShaderBase& shader, unsigned format);
    static void RebuildMaterial(ShaderBase& shader);
    static void SelectAll();
    static bool UsesDetailLevels(unsigned kind);
    // Separate profile owners reuse the proven declaration decoder without
    // rebuilding or replacing any PC material/registry slot.
    static unsigned CreateProfileDeclaration(ShaderBase&, unsigned format);

private:
    friend struct ShaderTechniqueEntries;
    static void BuildBorrowed(ShaderBase& shader, const volatile unsigned& format);
    static unsigned BuildDeclaration(ShaderBase& shader, unsigned format);
};

}  // namespace nfs::render
