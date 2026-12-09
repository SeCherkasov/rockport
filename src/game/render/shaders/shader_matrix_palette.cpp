#include "platform/render/materials.h"
#include "game/render/shaders/shader_types.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
namespace {

using PaletteWord = unsigned __attribute__((may_alias));
static_assert(sizeof(PaletteWord) == 4);
static_assert(8 * sizeof(ShaderParam) + offsetof(ShaderParam, handle) == 0x164);

}  // namespace

long ShaderBase::PublishMatrixPalette(const void* matrices,
                                     const unsigned char* mesh) {
    alignas(16) volatile unsigned palette[16][16];
    const auto* const indices =
        reinterpret_cast<const volatile unsigned char*>(mesh);

    // Native 0x006C7F74..0x006C7FD3 reads each index immediately before
    // its forward sixteen-DWORD copy. Preserve raw bits and overlapping reads.
    for (unsigned slot = 0; slot != 16; ++slot) {
        const unsigned index = indices[0x1e + slot];
        const unsigned sourceAddress =
            reinterpret_cast<unsigned>(matrices) + (index << 6);
        const auto* const source =
            reinterpret_cast<const volatile PaletteWord*>(sourceAddress);
        for (unsigned word = 0; word != 16; ++word) {
            palette[slot][word] = source[word];
        }
    }

    // The current shader is sampled only after all copies (0x006C7FD5).
    // Load effect before params and its handle, as in 0x006C7FDB..0x006C7FE1.
    const volatile ShaderBase* const shader =
        *reinterpret_cast<ShaderBase* volatile*>(NFS_AT(bss_00982C80));
    void* const effect = shader->material;
    const volatile ShaderParam* const params = shader->params;
    void* const handle = reinterpret_cast<void*>(params[8].handle);
    return platform::render::MaterialSetMatrixArray(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(handle), const_cast<const unsigned (*)[16]>(palette), 16);
}

long __attribute__((force_align_arg_pointer)) PublishMatrixPaletteEntry(
    const void* matrices, const unsigned char* mesh) {
    return ShaderBase::PublishMatrixPalette(matrices, mesh);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006C7F50, nfs::render::PublishMatrixPaletteEntry);
NFS_DIAGNOSTIC_CODE(0x006C7F50, nfs::render::PublishMatrixPaletteEntry);
