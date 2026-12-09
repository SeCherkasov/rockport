#include <cstdint>
#include "game/render/device/resources.h"

#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Leaves between 0x00695A10 and 0x006CEA70: two takes of the first free slot of
// the same ninety-six-entry table, four small predicates over flag bytes, three
// copies out of a strided array, a table reset, two bit tests that differ only
// in which way round they answer, and a range filled with copies of one record.
// None of them calls anything.

namespace nfs::render {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006BF1B0. Three words of one entry of the object's own array -- eighty bytes
// an entry, the words at +0x40, +0x44 and +0x48 -- handed out through three
// pointers.
void NFS_THISCALL ReadEntryTriple_6bf1b0(void* self, unsigned index, unsigned* first,
                                         unsigned* second, unsigned* third) {
    const char* const entry = reinterpret_cast<char*>(self) + index * 0x50u;
    *first = At<unsigned>(entry, 0x40);
    *second = At<unsigned>(entry, 0x44);
    *third = At<unsigned>(entry, 0x48);
}

// 0x006C08D0. The state word at 0x00982BB8 recomputed from two others: with
// 0x00982BC0 standing it is two and the second word is cleared; with both clear
// it is one; with 0x00982BC0 clear and 0x00982BBC standing it stays zero.
void RefreshState_6c08d0() {
    NFS_OBJ(bss_00982BB8) = 0u;
    if (NFS_OBJ(bss_00982BC0) != 0u) {
        NFS_OBJ(bss_00982BB8) = 0x2u;
        NFS_OBJ(bss_00982BBC) = 0u;
        return;
    }
    if (NFS_OBJ(bss_00982BBC) == 0u) {
        NFS_OBJ(bss_00982BB8) = 0x1u;
    }
}

// 0x006C1480 and 0x006C14C0. Select the anisotropic-filter quality
// allowed by the device and current mode, preserving the adapter exclusion.
template <bool Minification>
int CapabilityLevel() {
    if (Global<int>(NFS_AT(data_00901818)) != 2) {
        return 2;
    }
    const bool supported = Minification
        ? DeviceResources::VolatileCapabilities().minAnisotropy
        : DeviceResources::VolatileCapabilities().magAnisotropy;
    if (!supported) {
        return 2;
    }
    return (DeviceResources::AdapterIdentity().vendorId != 0x102bu ? 1 : 0) + 2;
}

// 0x006C2A00. Whether any one of six words stands.
bool AnyModeSet_6c2a00() {
    return NFS_OBJ(data_009017DC) != 0u || NFS_OBJ(data_00901800) != 0u ||
           NFS_OBJ(data_009017F0) != 0u || NFS_OBJ(data_00901810) != 0u ||
           Global<unsigned>(NFS_AT(data_00901828)) != 0u || NFS_OBJ(data_009017D0) != 0u;
}

// 0x006C3CD0. The first of a hundred and two forty-byte entries whose word at
// +0x20 matches, with the word at +0x24 of that entry written over. No match
// answers no and writes nothing.
bool NFS_THISCALL BindEntryByKey_6c3cd0(void* self, unsigned key, unsigned value) {
    for (int index = 0; index < 0x66; ++index) {
        char* const entry = reinterpret_cast<char*>(self) + 0x20 + index * 0x28;
        if (At<unsigned>(entry, 0x0) == key) {
            At<unsigned>(entry, 0x4) = value;
            return true;
        }
    }
    return false;
}

namespace {

struct TransformResetBlock {
    static constexpr unsigned kWordCount = 76;
    static constexpr unsigned kIdentityRun = 0x40 / sizeof(std::uint32_t);
    std::uint32_t words[kWordCount];
};

static_assert(sizeof(TransformResetBlock) == 0x130);

}  // namespace

// 0x006C8360. Clear the work block before publishing four float-one words.
void ResetTransformBlock_6c8360() {
    static constinit TransformResetBlock block{};
    ::nfs::ZeroWordsBlock(block.words, TransformResetBlock::kWordCount);
    volatile std::uint32_t* const identity = block.words + TransformResetBlock::kIdentityRun;
    identity[0] = 0x3f800000u;
    identity[1] = 0x3f800000u;
    identity[2] = 0x3f800000u;
    identity[3] = 0x3f800000u;
}

// 0x006C84D0. Six words copied into the object, in two triples, and the object
// answered.
void* NFS_THISCALL CopySixWords_6c84d0(void* self, const void* source) {
    At<unsigned>(self, 0x0) = At<unsigned>(source, 0x0);
    At<unsigned>(self, 0x4) = At<unsigned>(source, 0x4);
    At<unsigned>(self, 0x8) = At<unsigned>(source, 0x8);
    At<unsigned>(self, 0xc) = At<unsigned>(source, 0xc);
    At<unsigned>(self, 0x10) = At<unsigned>(source, 0x10);
    At<unsigned>(self, 0x14) = At<unsigned>(source, 0x14);
    return self;
}

// 0x006C9E80 and 0x006C9EC0. One byte of the grid the object keeps at +0x2288 --
// two hundred and seventy-two bytes a row -- and the byte thirty further along
// the same cell. The two differ only in which way round they read the pair: the
// first answers yes when the low byte is clear and the far one set, the second
// when the low byte is set and the far one clear.
template <bool Set>
bool NFS_THISCALL GridBitAgrees(void* self, unsigned row, unsigned column) {
    const char* const cell = reinterpret_cast<char*>(self) + row * 0x110u + column;
    if (((At<unsigned char>(cell, 0x2288) & 0x80u) != 0u) != Set) {
        return false;
    }
    return ((At<unsigned char>(cell, 0x30) & 0x80u) != 0u) != Set;
}
NFS_BIND_CODE(0x006bf1b0, nfs::render::ReadEntryTriple_6bf1b0);
NFS_DIAGNOSTIC_CODE(0x006bf1b0, nfs::render::ReadEntryTriple_6bf1b0);
NFS_BIND_CODE(0x006c08d0, nfs::render::RefreshState_6c08d0);
NFS_DIAGNOSTIC_CODE(0x006c08d0, nfs::render::RefreshState_6c08d0);
NFS_BIND_CODE(0x006c1480, (nfs::render::CapabilityLevel<true>));
NFS_DIAGNOSTIC_CODE(0x006c1480, (nfs::render::CapabilityLevel<true>));
NFS_BIND_CODE(0x006c14c0, (nfs::render::CapabilityLevel<false>));
NFS_DIAGNOSTIC_CODE(0x006c14c0, (nfs::render::CapabilityLevel<false>));
NFS_BIND_CODE(0x006c2a00, nfs::render::AnyModeSet_6c2a00);
NFS_DIAGNOSTIC_CODE(0x006c2a00, nfs::render::AnyModeSet_6c2a00);
NFS_BIND_CODE(0x006c3cd0, nfs::render::BindEntryByKey_6c3cd0);
NFS_DIAGNOSTIC_CODE(0x006c3cd0, nfs::render::BindEntryByKey_6c3cd0);
NFS_BIND_CODE(0x006c8360, nfs::render::ResetTransformBlock_6c8360);
NFS_DIAGNOSTIC_CODE(0x006c8360, nfs::render::ResetTransformBlock_6c8360);
NFS_BIND_CODE(0x006c84d0, nfs::render::CopySixWords_6c84d0);
NFS_DIAGNOSTIC_CODE(0x006c84d0, nfs::render::CopySixWords_6c84d0);
NFS_BIND_CODE(0x006c9e80, (nfs::render::GridBitAgrees<false>));
NFS_DIAGNOSTIC_CODE(0x006c9e80, (nfs::render::GridBitAgrees<false>));
NFS_BIND_CODE(0x006c9ec0, (nfs::render::GridBitAgrees<true>));
NFS_DIAGNOSTIC_CODE(0x006c9ec0, (nfs::render::GridBitAgrees<true>));

}  // namespace nfs::render
