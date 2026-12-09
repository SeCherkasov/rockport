#include "core/original_data/shared/camera_support_tables.h"
#include "game/memory/pools/fast_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/scalar/sine.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/location.h"

namespace nfs::shape21 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape21

namespace nfs::memory {

struct FastMem;
void NFS_THISCALL FastMemFree(FastMem* self, void* block, unsigned size,
                              const char*);

}  // namespace nfs::memory

namespace nfs::shape22 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape22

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

NFS_BIND_CODE(0x00467960, nfs::shape23::StoreThenFastFree<NFS_COPY_LOCATION(sampleStorageBaseDispatch), 0x8u>);
NFS_DIAGNOSTIC_CODE(0x00467960, nfs::shape23::StoreThenFastFree<NFS_COPY_LOCATION(sampleStorageBaseDispatch), 0x8u>);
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

namespace nfs::math {

// Batch seventy. Thirteen shapes. Two groups of the tier are left out: one
// hands its first argument in ebx, which C has no way to say, and one calls
// a template instantiation of ours that cannot be named from here.

long double SineOfPackedAngle(unsigned short angle);

}  // namespace nfs::math

namespace nfs::shape26 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004667A0 / 0x004692A0. The rounded numerator occupies the saved ECX
// slot, so POP ECX replies with its raw bits. Keep the raw DWORD arguments,
// one FSTP and wide FDIVR in the original order, including that physical reply.
long double TangentOfPackedAngle(unsigned angle) {
    asm volatile("pushl %%ecx\n\t"
                 "pushl %%esi\n\t"
                 "movl 12(%%esp), %%esi\n\t"
                 "pushl %%esi\n\t"
                 "call " NFS_ASM_CODE(4578096) "\n\t"  // 0x0045DB30
                 "fstps 8(%%esp)\n\t"
                 "pushl %%esi\n\t"
                 "call " NFS_ASM_CODE(4578288) "\n\t"  // 0x0045DBF0
                 "fdivrs 12(%%esp)\n\t"
                 "addl $8, %%esp\n\t"
                 "popl %%esi\n\t"
                 "popl %%ecx\n\t"
                 "ret"
                 : "+m"(angle)
                 :
                 : "eax", "ecx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::shape26

NFS_BIND_CODE(0x004667a0, nfs::shape26::TangentOfPackedAngle);
NFS_DIAGNOSTIC_CODE(0x004667a0, nfs::shape26::TangentOfPackedAngle);
NFS_BIND_CODE(0x004692a0, nfs::shape26::TangentOfPackedAngle);
NFS_DIAGNOSTIC_CODE(0x004692a0, nfs::shape26::TangentOfPackedAngle);
