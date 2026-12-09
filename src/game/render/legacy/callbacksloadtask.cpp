#include "platform/render/materials.h"
#include "platform/render.h"
#include "game/render/device/render_pass_publication.h"

#include <bit>
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/render/lighting/light_context.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Batch 17, part A.
//
// Seven bodies out of the 200..1200-byte band that have nothing in common but
// the band itself: a re-entrant callback drain guarded by a critical section,
// a task-state step reached only through a function pointer, a front-end
// message handler, a binding table filler that takes two of its arguments in
// registers, the track loader's polling handler, the start of a pursuit, and
// one virtual slot that hands a colour to a renderer.
//
// Everything the original reaches by address is reached here with
// ::nfs::CodeAt, and every convention below was read off the `ret` operand of
// the target rather than off the shape of its body.

namespace nfs::render {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x006C6630 -- slot 40 of vtable 0x008AF1F8: hand the renderer a four-word
// colour, picked from one of four sets depending on a flag of ours and a flag
// of the world's.
//
// thiscall, no stack arguments, bare `ret`.
//
//     [self+0x40]   which pair of sets to use
//     [self+0x44]   the owner the parameter is fetched from, at +0xBB4 when
//                   the flag is set and at +0x45C when it is not
//     [self+0x48]   the object whose vtable carries the sink at +0x88
//
// The sink is __stdcall: the body pushes three words and then unwinds only its
// own frame -- `pop esi; add esp,0x10` against a `sub esp,0x10; push esi`
// prologue -- so the twelve bytes of arguments went away with the call.
//
// The colour is built in a sixteen-byte local that is written as raw words in
// three of the four paths and through the x87 stack in the fourth, and never
// read back here. It is kept as words and filled with ::nfs::StoreWord so that
// the two kinds of store cannot be reordered against one another; the bits
// that land are the same either way.
void NFS_THISCALL EmitTintedColour_6c6630(void* self) {
    auto* const obj = static_cast<LightShaderState*>(self);

    unsigned colour[4];
    void* const state = NFS_OBJ(bss_00982A20);

    if (obj->vectorColourEnabled != 0) {
        ::nfs::StoreWord(colour, 0x0, NFS_OBJ(data_009018D8));
        ::nfs::StoreWord(colour, 0x4, NFS_OBJ(data_009018D4));
        ::nfs::StoreWord(colour, 0x8, NFS_OBJ(data_009018D0));
        float level;
        if (At<int>(state, 0) == 0) {
            level = NFS_OBJ(data_009018CC);
        } else {
            level = NFS_OBJ(data_009018C8);
            ::nfs::StoreWord(colour, 0x0, 0x3f000000u);
            ::nfs::StoreWord(colour, 0x4, 0x3f000000u);
            ::nfs::StoreWord(colour, 0x8, 0x3f000000u);
        }
        void* const target = obj->material;
        level *= PublishedRenderPass().effectLevel;
        void* const parameter = At<void*>(obj->parameters, 0xbb4);
        ::nfs::StoreWord(colour, 0xc, level);
        ::nfs::platform::render::MaterialSetVector(static_cast<::nfs::platform::render::Material*>(target),static_cast<::nfs::platform::render::MaterialParameter*>(parameter), colour);
        return;
    }

    ::nfs::StoreWord(colour, 0x0, 0u);
    ::nfs::StoreWord(colour, 0x4, 0u);
    ::nfs::StoreWord(colour, 0x8, 0u);
    if (At<int>(state, 0) == 0) {
        ::nfs::StoreWord(colour, 0xc, std::bit_cast<unsigned>(PublishedRenderPass().effectLevel));
    } else {
        const float level = PublishedRenderPass().effectLevel;
        ::nfs::StoreWord(colour, 0xc, level + level);
    }
    void* const target = obj->material;
    void* const parameter = At<void*>(obj->parameters, 0x45c);
    ::nfs::platform::render::MaterialSetVector(static_cast<::nfs::platform::render::Material*>(target),static_cast<::nfs::platform::render::MaterialParameter*>(parameter), colour);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006c6630, nfs::render::EmitTintedColour_6c6630);
NFS_DIAGNOSTIC_CODE(0x006c6630, nfs::render::EmitTintedColour_6c6630);
