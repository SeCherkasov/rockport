#include "game/frontend/map/world_map_screen.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"



// StepQuality, zFe.obj.

namespace nfs::math {
// Already ours (math/fields.cpp): the primary template, re-declared so the
// call below names the very instantiation that file emits.
template <unsigned StoreA, unsigned RefA, unsigned StoreB, unsigned RefB>
void NFS_THISCALL PublishPairFrom(void* self, const float* source);
}  // namespace nfs::math

namespace nfs::sweep18 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// Callee signatures, each taken from the operand of the original's `ret`.
using NoneFn = void NFS_THISCALL(void*);                          // ret

}  // namespace

// 0x00552CB0 (ret 4). Step the quality index at +0x168 within [0, 3] by the
// sign of the argument, and on a change refresh the object, publish the
// reciprocal of one of four scales into the pair field at +0x160+0x1C, tell
// 0x00530C10 about the scale itself, and mirror the index into the world's
// byte at +0x44 or +0x45 depending on the mode at +0x164.
void NFS_THISCALL StepQuality_552cb0(void* self, int step) {
    const int current = At<int>(self, 0x168);
    int next = current;
    if (step == -1) {
        --next;
        if (next <= 0) {
            next = 0;
        }
    } else if (step == 1) {
        ++next;
        if (next >= 3) {
            next = 3;
        }
    }
    if (next == current) {
        return;
    }
    At<int>(self, 0x168) = next;
    reinterpret_cast<::nfs::frontend::WorldMapScreen*>(self)->PublishPrompts();

    unsigned scale = 0x3f800000u;
    if (next == 1) {
        scale = 0x40000000u;
    } else if (next == 2) {
        scale = 0x40533333u;
    } else if (next == 3) {
        scale = 0x40a00000u;
    }
    const float divisor = __builtin_bit_cast(float, scale);
    const float value = NFS_OBJ(sharedUnitAndBaseInterface, .unity) / divisor;
    const float pair[2] = {value, value};
    ::nfs::math::PublishPairFrom<0x8u, 0x0u, 0x34u, 0x2cu>(
        Bytes(At<void*>(self, 0x160), 0x1c), pair);
    volatile float zoomPacket;
    asm volatile("movl %1, %0" : "=m"(zoomPacket) : "r"(scale));
    reinterpret_cast<::nfs::frontend::WorldMapScreen*>(self)->PanToCursor(zoomPacket);

    const unsigned mode = At<unsigned>(self, 0x164);
    if (mode <= 1u) {
        At<unsigned char>(At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10), 0x44) =
            At<unsigned char>(self, 0x168);
        return;
    }
    if (mode == 3u) {
        At<unsigned char>(At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10), 0x45) =
            At<unsigned char>(self, 0x168);
    }
}

}  // namespace nfs::sweep18

NFS_BIND_CODE(0x00552cb0, nfs::sweep18::StepQuality_552cb0);
NFS_DIAGNOSTIC_CODE(0x00552cb0, nfs::sweep18::StepQuality_552cb0);
