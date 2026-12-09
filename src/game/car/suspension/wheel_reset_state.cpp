#include "game/attrib/collections/shared_surface_storage.h"
#include "game/car/suspension/wheel.h"
#include "game/math/vectors/vector_constants.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/world/legacy/wworldpos.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
volatile Word& Raw(unsigned& field) {
    return *reinterpret_cast<volatile Word*>(&field);
}
// The builder leaves some raw representation bytes untouched. Copy all fifteen
// words, including those bytes, without evaluating indeterminate C++ values.
// REP also retains the native forward/overlapping word-copy contract.
void CopyContactPrefix(Wheel* wheel, const void* source) {
    void* destination = wheel;
    unsigned count = 15;
    asm volatile("rep movsl"
        : "+D"(destination), "+S"(source), "+c"(count) : : "memory");
}
__attribute__((noipa, force_align_arg_pointer))
unsigned ResetIncoming(Wheel* self, unsigned* scratch) {
    return self->ResetContactState(scratch);
}
}  // namespace

unsigned Wheel::ResetContactState() {
    // Ordinary callers do not borrow or destroy an incoming argument home.
    unsigned scratch[15];
    return ResetContactState(scratch);
}

unsigned Wheel::ResetContactState(unsigned* scratch) {
    Raw(field_b4) = ::nfs::math::vectorConstants.ReadZeroWord(0);
    Raw(field_b8) = ::nfs::math::vectorConstants.ReadZeroWord(1);
    Raw(field_bc) = ::nfs::math::vectorConstants.ReadZeroWord(2);
    Raw(field_c0) = ::nfs::math::vectorConstants.ReadZeroWord(3);
    Raw(field_b0) = 0;
    Raw(field_68) = 0;
    Raw(field_8c) = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    Raw(field_90) = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    const unsigned velocityZ = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
    Raw(field_78) = 0;
    Raw(field_94) = velocityZ;
    Raw(field_3c) = ::nfs::math::vectorConstants.ReadZeroWord(0);
    Raw(field_40) = ::nfs::math::vectorConstants.ReadZeroWord(1);
    Raw(field_44) = ::nfs::math::vectorConstants.ReadZeroWord(2);
    Raw(field_48) = ::nfs::math::vectorConstants.ReadZeroWord(3);
    Raw(field_5c) = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    Raw(field_60) = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    Raw(field_64) = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);

    auto* const surface = *reinterpret_cast<attrib::Collection* volatile*>(
        ::nfs::attrib::SharedSurfaceCollectionAddress());
    auto* const handle = reinterpret_cast<attrib::CollectionHandle*>(
        reinterpret_cast<unsigned char*>(this) + 0x9c);
    handle->SetCollection(surface);

    void* const built = world::Construct_449320(scratch, 0x3ccccccdu);
    const unsigned reply = reinterpret_cast<unsigned>(built);
    CopyContactPrefix(this, built);
    return reply;
}

__attribute__((naked, noipa))
unsigned NFS_THISCALL Wheel::ResetContactEntry(Wheel*) {
    // Native671518 supplies entryESP-0x3c to the builder. Preserve the exact
    // scratch address as well as its raw full-EAX reply; RET consumes no args.
    asm volatile("sub $0x3c,%%esp\n\tmov %%esp,%%eax\n\t"
                 "push %%eax\n\tpush %%ecx\n\tcall %c[body]\n\t"
                 "add $8,%%esp\n\tadd $0x3c,%%esp\n\tret"
        : : [body] "i"(&ResetIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00671460, nfs::car::Wheel::ResetContactEntry);
NFS_DIAGNOSTIC_CODE(0x00671460, nfs::car::Wheel::ResetContactEntry);
