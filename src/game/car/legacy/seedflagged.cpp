#include "game/attrib/collections/shared_surface_storage.h"
#include "game/world/legacy/wworldpos.h"
#include "game/math/vectors/vector_constants.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/suspension/wheel.h"
#include "game/attrib/collections/collection_handle.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// 0x00671330 -- the second constructor of the object that car/wheelreset.cpp
// builds at 0x00671460, and read side by side the two are the same seeding done
// two ways.
//
// The shared layout is visible in both: a base sub-object of 0x3C bytes built by
// 0x00449320, a quad at +0x3C, a triple at +0x4C, a word at +0x58, triples at
// +0x5C, +0x6C, +0x7C and +0x8C with words at +0x68 and +0x78 between them, an
// attribute handle at +0x9C, a word at +0xB0 and a second quad at +0xB4. What
// separates the pair is the ends: 0x00671460 builds the base into a scratch
// block and copies fifteen words over the object afterwards -- which is why its
// writes below +0x3C happen twice -- while this one hands the object straight to
// the base constructor, and it takes a word from its caller for +0x58 where the
// other leaves that field alone.
//
// The word is a flag, and its five callers say so with nothing else: 0x0068F650,
// 0x00690560 and 0x00690CC0 push a zeroed ebx, 0x0068FF00 and 0x0069D970 push a
// literal 1. Four of the five are ours already (car/rebind.cpp), and each
// of them declares the head reached here as `void* NFS_THISCALL(void*,
// unsigned)`.
//
// The original seeds the three and four zero words one component at a time
// (0x008A2FB4 and 0x008A2FC0). The destinations use raw float representations.
//
// The handle at +0x9C is bound through the attribute binder at 0x00467C30 --
// ours, attrib/bind.cpp -- with the collection taken from the global at
// 0x00988E84 and its other two arguments zero. 0x00671460 reaches the same field
// through 0x0045A760 instead; the two are different entry points, and each side
// keeps the one its own original names.
//
// eax comes back holding `this`. None of the five callers reads it -- every one
// of them held the object in esi across the call and goes straight to `fld` --
// but the original writes it, so it is written here as well.

namespace nfs::car {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

// 0x00449320, ours -- world/reset14.cpp. Thiscall, one stack argument. The
// argument is stored without ever being looked at as a number, so 0x3CCCCCCD
// stays a word here rather than becoming 0.025f.
using BuildFn = ::nfs::world::Construct_449320Fn;


inline void PlantTriple(void* self, unsigned offset) {
    At<unsigned>(self, offset + 0x0) = ::nfs::math::vectorConstants.ZeroVectorBits(0);
    At<unsigned>(self, offset + 0x4) = ::nfs::math::vectorConstants.ZeroVectorBits(1);
    At<unsigned>(self, offset + 0x8) = ::nfs::math::vectorConstants.ZeroVectorBits(2);
}

inline void PlantQuad(void* self, unsigned offset) {
    At<unsigned>(self, offset + 0x0) = ::nfs::math::vectorConstants.zeroWords[0];
    At<unsigned>(self, offset + 0x4) = ::nfs::math::vectorConstants.zeroWords[1];
    At<unsigned>(self, offset + 0x8) = ::nfs::math::vectorConstants.zeroWords[2];
    At<unsigned>(self, offset + 0xc) = ::nfs::math::vectorConstants.zeroWords[3];
}

}  // namespace

void* NFS_THISCALL Wheel_Wheel(void* self, unsigned flag) {
    auto* const wheel = static_cast<Wheel*>(self);
    ::nfs::Named<BuildFn>(&::nfs::world::Construct_449320)(self, 0x3ccccccdu);

    PlantQuad(self, 0x3c);
    PlantTriple(self, 0x4c);
    wheel->field_58 = flag;
    PlantTriple(self, 0x5c);
    wheel->field_68 = 0u;
    PlantTriple(self, 0x6c);
    wheel->field_78 = 0u;
    PlantTriple(self, 0x7c);
    PlantTriple(self, 0x8c);

    attrib::CollectionHandle::BindSurfaceCollection(
        &wheel->surfaceAttributes,
        Global<attrib::Collection*>(::nfs::attrib::SharedSurfaceCollectionAddress()),
        0u, nullptr);

    wheel->field_b0 = 0u;
    PlantQuad(self, 0xb4);
    return self;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00671330, nfs::car::Wheel_Wheel);
NFS_DIAGNOSTIC_CODE(0x00671330, nfs::car::Wheel_Wheel);
