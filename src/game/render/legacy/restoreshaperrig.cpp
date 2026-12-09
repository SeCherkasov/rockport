#include "core/hook.h"
#include "core/original.h"
#include "game/render/legacy/shaperrigcopy.h"

namespace nfs::sweep26 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004FC940. Seven interleaved DWORD reads/writes, stride 0x1C.
// The final +1C word lies beyond that stride; neither +00 nor +20 is copied.
void RestoreShaperRig(void* destination, unsigned index, const void* source) {
    const unsigned offset = index * 0x1cu;
    auto* const to = reinterpret_cast<::nfs::render::ShaperRigCopyWindow*>(
        reinterpret_cast<unsigned>(destination) + offset);
    const auto* const from = reinterpret_cast<const ::nfs::render::ShaperRigCopyWindow*>(
        reinterpret_cast<unsigned>(source) + offset);

    {
        uint32_t bits;
        __builtin_memcpy(&bits, &from->field_04_bits, sizeof(bits));
        __builtin_memcpy(&to->field_04_bits, &bits, sizeof(bits));
    }
    {
        uint32_t bits;
        __builtin_memcpy(&bits, &from->field_10_bits, sizeof(bits));
        __builtin_memcpy(&to->field_10_bits, &bits, sizeof(bits));
    }
    {
        uint32_t bits;
        __builtin_memcpy(&bits, &from->field_14_bits, sizeof(bits));
        __builtin_memcpy(&to->field_14_bits, &bits, sizeof(bits));
    }
    {
        uint32_t bits;
        __builtin_memcpy(&bits, &from->field_18_bits, sizeof(bits));
        __builtin_memcpy(&to->field_18_bits, &bits, sizeof(bits));
    }
    {
        uint32_t bits;
        __builtin_memcpy(&bits, &from->field_1C_bits, sizeof(bits));
        __builtin_memcpy(&to->field_1C_bits, &bits, sizeof(bits));
    }
    {
        uint32_t bits;
        __builtin_memcpy(&bits, &from->field_08_bits, sizeof(bits));
        __builtin_memcpy(&to->field_08_bits, &bits, sizeof(bits));
    }
    {
        uint32_t bits;
        __builtin_memcpy(&bits, &from->field_0C_bits, sizeof(bits));
        __builtin_memcpy(&to->field_0C_bits, &bits, sizeof(bits));
    }
}

// 0x004FC990. Fill in one record of the same array and mark it present.
//
// The bit is `1 << (index - 2)`, which says index two is the first real slot;
// x86 takes the shift count five bits wide and so does this. The three words
// copied out of the last argument go to the head of the object, not to the
// record -- they are the array's own, written afresh with every record.
void AddQuickDynamicLight(void* object, unsigned index, unsigned first,
                       unsigned second, unsigned third, unsigned fourth,
                       const void* point) {
    At<unsigned>(object, 0x90) |= 1u << ((index - 2u) & 31u);

    {
        uint32_t bits;
        __builtin_memcpy(&bits, static_cast<const unsigned char*>(point) + 0x00, sizeof(bits));
        __builtin_memcpy(static_cast<unsigned char*>(object) + 0x80, &bits, sizeof(bits));
    }
    {
        uint32_t bits;
        __builtin_memcpy(&bits, static_cast<const unsigned char*>(point) + 0x04, sizeof(bits));
        __builtin_memcpy(static_cast<unsigned char*>(object) + 0x84, &bits, sizeof(bits));
    }
    {
        uint32_t bits;
        __builtin_memcpy(&bits, static_cast<const unsigned char*>(point) + 0x08, sizeof(bits));
        __builtin_memcpy(static_cast<unsigned char*>(object) + 0x88, &bits, sizeof(bits));
    }

    auto* const slot = reinterpret_cast<::nfs::render::ShaperRigCopyWindow*>(
        reinterpret_cast<unsigned>(object) + index * 0x1cu);
    __builtin_memcpy(&slot->field_10_bits, &first, sizeof(first));
    __builtin_memcpy(&slot->field_14_bits, &second, sizeof(second));
    const uint32_t kind = 4u;
    __builtin_memcpy(&slot->field_04_bits, &kind, sizeof(kind));
    __builtin_memcpy(&slot->field_18_bits, &third, sizeof(third));
    __builtin_memcpy(&slot->field_1C_bits, &fourth, sizeof(fourth));
}

}  // namespace nfs::sweep26

NFS_BIND_CODE(0x004fc940, nfs::sweep26::RestoreShaperRig);
NFS_DIAGNOSTIC_CODE(0x004fc940, nfs::sweep26::RestoreShaperRig);
NFS_BIND_CODE(0x004fc990, nfs::sweep26::AddQuickDynamicLight);
NFS_DIAGNOSTIC_CODE(0x004fc990, nfs::sweep26::AddQuickDynamicLight);
