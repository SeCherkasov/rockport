#include "game/memory/pools/fast_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/location.h"
#include "game/race/original_data/objects.h"

namespace nfs::frontend {
bool NFS_THISCALL TestOrClaim_5dca70(void* self, unsigned key, unsigned mask);
}  // namespace nfs::frontend

namespace nfs::shape21 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// One argument forwarded with a constant behind it. Three targets, three
// answers, so three of them rather than one.
template <unsigned Mask>
bool NFS_THISCALL ClaimWithMask(void* self, unsigned key) {
    return ::nfs::frontend::TestOrClaim_5dca70(self, key, Mask);
}

}  // namespace nfs::shape21

NFS_BIND_CODE(0x0050df90, nfs::shape21::ClaimWithMask<0x2u>);
NFS_DIAGNOSTIC_CODE(0x0050df90, nfs::shape21::ClaimWithMask<0x2u>);
NFS_BIND_CODE(0x00565d90, nfs::shape21::ClaimWithMask<0x8u>);
NFS_DIAGNOSTIC_CODE(0x00565d90, nfs::shape21::ClaimWithMask<0x8u>);
NFS_BIND_CODE(0x00565da0, nfs::shape21::ClaimWithMask<0x4u>);
NFS_DIAGNOSTIC_CODE(0x00565da0, nfs::shape21::ClaimWithMask<0x4u>);
NFS_BIND_CODE(0x00565db0, nfs::shape21::ClaimWithMask<0x10u>);
NFS_DIAGNOSTIC_CODE(0x00565db0, nfs::shape21::ClaimWithMask<0x10u>);
namespace nfs::memory {

struct FastMem;
void NFS_THISCALL FastMemFree(FastMem* self, void* block, unsigned size,
                              const char*);

}  // namespace nfs::memory

namespace nfs::memory {

// Batch sixty-seven. Ten shapes; nothing here is wrapped in an unnamed
// namespace on purpose -- an unnamed one gives the symbol internal linkage,
// its demangled name grows an `(anonymous namespace)::` in the middle, and
// both `make abi` and `make regs` then fail to find it and pass the replacement
// over in silence.

struct FastMem;
void NFS_THISCALL FastMemFree(FastMem* self, void* block, unsigned size,
                              const char*);

}  // namespace nfs::memory

namespace nfs::shape23 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The vtable put back over the object and the object itself given to the small
// pool. The size is the pool's free-list number, so it is the original's and
// not ours to round.
template <auto Vtable, unsigned Size>
void* NFS_THISCALL StoreThenFastFree(void* self, unsigned flags) {
    At<unsigned>(self, 0) = Vtable.Address();
    if ((flags & 1u) != 0) {
        ::nfs::memory::FastMemFree(
            reinterpret_cast<::nfs::memory::FastMem*>(NFS_AT_INT(fastMemoryPool)), self, Size,
            nullptr);
    }
    return self;
}

}  // namespace nfs::shape23

NFS_BIND_CODE(0x005de0b0, nfs::shape23::StoreThenFastFree<NFS_COPY_LOCATION(rdata_008A397C), 0x18u>);
NFS_DIAGNOSTIC_CODE(0x005de0b0, nfs::shape23::StoreThenFastFree<NFS_COPY_LOCATION(rdata_008A397C), 0x18u>);
namespace nfs::shape24 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape24

namespace nfs::shape25 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape25

namespace nfs::shape26 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape26

namespace nfs::shape27 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape27
