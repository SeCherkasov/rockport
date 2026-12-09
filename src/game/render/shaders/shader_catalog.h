#pragma once

namespace nfs::render {

struct __attribute__((may_alias)) ShaderNameHash {
    unsigned volatile low;
    unsigned volatile high;
};
static_assert(sizeof(ShaderNameHash) == 8);

// Looks up the renderer's shader-name table without caching mutable names.
class ShaderCatalog final {
public:
    static int Find(const ShaderNameHash& hash);
    static const unsigned* DeclarationWords(unsigned format);
    static const char* MaterialName(unsigned format);
};

}  // namespace nfs::render
