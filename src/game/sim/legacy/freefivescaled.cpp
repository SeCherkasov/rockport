#include "core/field.h"
#include "game/stl/original_data/low_rdata.h"
#include "core/original_data/shared/objects.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape4 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The object in the field is released through its first virtual and the
// field is cleared. Two spellings of it are in the image: in half the
// copies the test jumps over the clearing store, in the other half it jumps
// onto it. Both leave the field zero, because that is what it already holds
// on that path; the clearing is written unconditionally here.
template <unsigned Field>
void NFS_THISCALL ReleaseSlot(void* self) {
    void* held = At<void*>(self, Field);
    if (held != nullptr) {
        void** vtable = *reinterpret_cast<void***>(held);
        reinterpret_cast<void NFS_THISCALL (*)(void*, unsigned)>(vtable[0])(
            held, 1u);
    }
    At<void*>(self, Field) = nullptr;
}

// count * 5 << Shift bytes back to the small-block pool, and nothing at all for
// a null block. The tag is a name the pool keeps for its own accounting.
template <unsigned Shift, unsigned Tag>
void NFS_STDCALL FreeFiveScaled(void* block, unsigned count) {
    if (block == nullptr) {
        return;
    }
    nfs::memory::PoolFree(block, (count * 5u) << Shift,
                          reinterpret_cast<const char*>([]() -> unsigned {
                              {
                                  static_assert(Tag == 0x00890f10u);
                                  return NFS_AT(stlPoolTag);
                              }
                          }()));
}

}  // namespace nfs::shape4

namespace {

NFS_BIND_CODE(0x006cc530, nfs::shape4::FreeFiveScaled<0x3u, 0x890f10u>);
NFS_DIAGNOSTIC_CODE(0x006cc530, nfs::shape4::FreeFiveScaled<0x3u, 0x890f10u>);
NFS_BIND_CODE(0x006e9c40, nfs::shape4::ReleaseSlot<0x44u>);
NFS_DIAGNOSTIC_CODE(0x006e9c40, nfs::shape4::ReleaseSlot<0x44u>);

}  // namespace
