#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/physics/smackable_physics_object.h"
#include "game/car/physics/physicsobject.h"
#include "game/file/legacy/file.h"
#include "game/memory/pools/objpool.h"
#include "game/sim/legacy/sim_model.h"
#include "core/original_data/shared/objects.h"
#include "game/math/transforms/transform.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car



namespace nfs::message {

// message/ids.cpp.
unsigned* RBComplexParams_TypeName(unsigned* out);

}  // namespace nfs::message

namespace nfs::sweep23 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A float literal of the game's own, read where the original reads it.
float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

template <class Fn>
Fn VirtualAt(void* self, unsigned slot) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(self);
    return *reinterpret_cast<Fn*>(table + slot);
}

using BoolThis = unsigned char(NFS_THISCALL*)(void*);
using VoidThis = void(NFS_THISCALL*)(void*);
using PtrThis = void*(NFS_THISCALL*)(void*);
using FloatThis = float(NFS_THISCALL*)(void*);

}  // namespace

// 0x00669CF0. Three words, a sixty-four-byte block, then a byte, a word and a
// byte. The middle is a `rep movsd` of sixteen words; see the -fno-builtin
// note at the top.
void* NFS_THISCALL CopyBlock_669cf0(void* self, const void* source) {
    At<unsigned>(self, 0x00) = At<unsigned>(source, 0x00);
    At<unsigned>(self, 0x04) = At<unsigned>(source, 0x04);
    At<unsigned>(self, 0x08) = At<unsigned>(source, 0x08);

    unsigned* out = &At<unsigned>(self, 0x10);
    const unsigned* in = &At<unsigned>(source, 0x10);
    for (unsigned left = 0x10; left != 0; --left) {
        *out++ = *in++;
    }

    At<unsigned char>(self, 0x50) = At<unsigned char>(source, 0x50);
    At<unsigned>(self, 0x54) = At<unsigned>(source, 0x54);
    At<unsigned char>(self, 0x58) = At<unsigned char>(source, 0x58);
    return self;
}

// 0x00667770. Four words into a block given first. The original copies them
// through a sixteen-byte frame slot first, which changes nothing and is not
// reproduced; the answer is the destination.
void* StoreQuad_667770(void* dest, unsigned first, unsigned second,
                       unsigned third, unsigned fourth) {
    At<unsigned>(dest, 0x00) = first;
    At<unsigned>(dest, 0x04) = second;
    At<unsigned>(dest, 0x08) = third;
    At<unsigned>(dest, 0x0c) = fourth;
    return dest;
}

// --------------------------------------------------------------- objects ----

// 0x006691D0. Three gates in a row, and the answer is true as soon as one of
// the first two says so. The third asks a sub-object for another object and
// asks that one; the original reaches it by a tail jump, which is a call whose
// answer is ours.
unsigned char NFS_THISCALL PVehicle_IsLoading(void* self) {
    void* const gate = At<void*>(self, 0x5c);
    if (gate != nullptr && VirtualAt<BoolThis>(gate, 0x08)(gate) == 0) {
        return 1;
    }
    void* const other = At<void*>(self, 0x60);
    if (other != nullptr && VirtualAt<BoolThis>(other, 0x04)(other) == 0) {
        return 1;
    }
    void* const owner = At<void*>(self, 0x58);
    if (owner == nullptr) {
        return 0;
    }
    void* const found = VirtualAt<PtrThis>(owner, 0x04)(owner);
    if (found == nullptr) {
        return 0;
    }
    return VirtualAt<BoolThis>(found, 0x5c)(found);
}

// 0x00669F50. Commit the pending amount at +0xF4 to the target at +0x114 and
// remember it at +0xF0. Nothing happens without a target, without a positive
// amount, or when the target itself refuses.
//
// The comparison is `fcomp 0.0; fnstsw; test ah,0x41; jnp`, which continues
// only when the amount is strictly above zero.
unsigned char NFS_THISCALL Commit_669f50(void* self) {
    void* const target = At<void*>(self, 0x114);
    if (target == nullptr) {
        return 0;
    }
    if (!(At<float>(self, 0xf4) > Constant(NFS_AT_INT(sharedFloatZero)))) {
        return 0;
    }
    if (VirtualAt<BoolThis>(target, 0x5c)(target) != 0) {
        return 0;
    }
    void* const again = At<void*>(self, 0x114);
    VirtualAt<VoidThis>(again, 0x20)(again);
    void* const third = At<void*>(self, 0x114);
    VirtualAt<VoidThis>(third, 0x2c)(third);
    At<unsigned>(self, 0xf0) = At<unsigned>(self, 0xf4);
    return 1;
}

// 0x0066A020. Ready when the byte at +0x110 is clear, a target exists, and
// either the target's pair of gates agree or its third gate does.
unsigned char NFS_THISCALL Ready_66a020(void* self) {
    if (static_cast<::nfs::car::SmackablePhysicsObject*>(self)->field_110 != 0) {
        return 0;
    }
    void* target = At<void*>(self, 0x114);
    if (target == nullptr) {
        return 0;
    }
    if (VirtualAt<BoolThis>(target, 0x34)(target) != 0) {
        void* const again = At<void*>(self, 0x114);
        if (VirtualAt<BoolThis>(again, 0x48)(again) == 0) {
            return 1;
        }
    }
    target = At<void*>(self, 0x114);
    if (target == nullptr) {
        return 0;
    }
    if (VirtualAt<BoolThis>(target, 0x1c)(target) != 0) {
        return 0;
    }
    return 1;
}

// 0x0066A780. The 0x30-byte entry whose first word is the key, out of the
// entries the object holds from +0x38; the answer points at the same entry
// counted from +0x10, that is, 0x28 bytes before its key. A key equal to the
// global at 0x0091DDBC is the "none" key and is never looked for.
void* NFS_THISCALL FindEntry_66a780(void* self, void* key) {
    if (key == Global<void*>(NFS_AT(sharedNullGameKey))) {
        return nullptr;
    }
    const int count = At<int>(self, 4);
    if (count <= 0) {
        return nullptr;
    }
    int index = 0;
    unsigned char* cursor = static_cast<unsigned char*>(self) + 0x38;
    for (;;) {
        if (At<void*>(cursor, 0) == key) {
            return static_cast<unsigned char*>(self) + 0x10 + index * 0x30;
        }
        ++index;
        cursor += 0x30;
        if (index >= count) {
            return nullptr;
        }
    }
}

// 0x0066B1D0. A vector and a scalar out of the object, from one of two places.
// The near one is the pair at +0xB8/+0xC4, used when the node at +0xD0 has bit
// 8 of its class word set; that road also requires the scalar to be strictly
// positive. Otherwise the sub-object at +0x34 is asked for an owner, the owner
// for a record, and the record for both values.
unsigned char NFS_THISCALL Sample_66b1d0(void* self, void* vector_out,
                                         float* scalar_out) {
    void* const node = static_cast<::nfs::sim::Sim_Model*>(self)->field_d0;
    if (node != nullptr) {
        const unsigned flags = At<unsigned>(At<void*>(node, 0), 0x10) >> 8;
        if ((flags & 1u) != 0) {
            if (!(At<float>(self, 0xc4) > Constant(NFS_AT_INT(sharedFloatZero)))) {
                return 0;
            }
            unsigned char* const source =
                static_cast<unsigned char*>(self) + 0xb8;
            At<unsigned>(vector_out, 0x00) = At<unsigned>(source, 0x00);
            At<unsigned>(vector_out, 0x04) = At<unsigned>(source, 0x04);
            At<unsigned>(vector_out, 0x08) = At<unsigned>(source, 0x08);
            *reinterpret_cast<unsigned*>(scalar_out) = At<unsigned>(self, 0xc4);
            return 1;
        }
    }
    unsigned char* const slot = static_cast<unsigned char*>(self) + 0x34;
    if (VirtualAt<PtrThis>(slot, 0x20)(slot) == nullptr) {
        return 0;
    }
    void* const owner = VirtualAt<PtrThis>(slot, 0x20)(slot);
    void* const found = VirtualAt<PtrThis>(owner, 0x54)(owner);
    if (found == nullptr) {
        return 0;
    }
    *scalar_out = VirtualAt<FloatThis>(found, 0x14)(found);
    void* const vector = VirtualAt<PtrThis>(found, 0x20)(found);
    At<unsigned>(vector_out, 0x00) = At<unsigned>(vector, 0x00);
    At<unsigned>(vector_out, 0x04) = At<unsigned>(vector, 0x04);
    At<unsigned>(vector_out, 0x08) = At<unsigned>(vector, 0x08);
    return 1;
}

// 0x0066A3C0. Two gates, then a distance test, and whatever survives goes on
// to 0x00699B00 — which the original reaches by a tail jump and which is not
// ours, so it goes through OriginalAt.
//
// The vector comes from the sub-object at +0x48 and the test is on its squared
// length against 4 and against 225, that is, against two and fifteen units.
// Below two units bits 0 and 1 of the flag byte block it; between two and
// fifteen only bit 0 does; beyond fifteen nothing does.
//
// Both comparisons are `test ah,5; jp`, which takes the jump on everything but
// "strictly below", so the shape of the test is the one written here.
unsigned char NFS_THISCALL RBSmackable_CanCollideWithWorld(void* self) {
    unsigned char* const gate = static_cast<unsigned char*>(self) + 0x50;
    if (VirtualAt<BoolThis>(gate, 0x5c)(gate) != 0) {
        return 0;
    }
    if (VirtualAt<BoolThis>(gate, 0x40)(gate) == 0) {
        unsigned char* const source = static_cast<unsigned char*>(self) + 0x48;
        using VecFn = const float*(NFS_THISCALL*)(void*);
        const float* const v = VirtualAt<VecFn>(source, 0x24)(source);
        const float x = v[0];
        const float y = v[1];
        const float z = v[2];
        const float square = x * x + y * y + z * z;
        if (square < Constant(NFS_AT_INT(earlySharedFloatFour))) {
            if ((At<unsigned char>(self, 0x144) & 3u) != 0) {
                return 0;
            }
        } else if (square < Constant(NFS_AT_INT(rdata_008911A0))) {
            if ((At<unsigned char>(self, 0x144) & 1u) != 0) {
                return 0;
            }
        }
    }
    return ::nfs::CodeAt<unsigned char NFS_THISCALL(void*)>(0x00699b00u)(self);
}

// 0x006696E0. A snapshot of the source at +0x78 into a caller's record, but
// only for the one key the object answers for. The source fills a sixty-four
// byte frame block through one virtual call, a vector goes into the last
// twelve bytes of that block, the whole block is copied to the record at +4,
// and a second vector goes to +0x44.
unsigned char NFS_THISCALL PhysicsObject_OnService(void* self, unsigned key,
                                           void* out) {
    auto* const obj = static_cast<::nfs::car::PhysicsObject*>(self);
    if (key != At<unsigned>(self, 0x88)) {
        return 0;
    }
    unsigned buffer[16];

    void* const source = obj->field_78;
    using FillFn = void(NFS_THISCALL*)(void*, void*);
    VirtualAt<FillFn>(source, 0x40)(source, buffer);

    void* const again = obj->field_78;
    const unsigned* const first = reinterpret_cast<const unsigned*>(
        VirtualAt<PtrThis>(again, 0x20)(again));
    buffer[12] = first[0];
    buffer[13] = first[1];
    buffer[14] = first[2];

    unsigned* const dest = &At<unsigned>(out, 4);
    for (unsigned i = 0; i < 16; ++i) {
        dest[i] = buffer[i];
    }

    void* const third = obj->field_78;
    const unsigned* const second = reinterpret_cast<const unsigned*>(
        VirtualAt<PtrThis>(third, 0x24)(third));
    At<unsigned>(out, 0x44) = second[0];
    At<unsigned>(out, 0x48) = second[1];
    At<unsigned>(out, 0x4c) = second[2];
    return 1;
}

// 0x00667FF0. The affine matrix of the node at +4: the quaternion at its +0x14
// gives the rotation, and the position at its +4 becomes the last row with one
// in the fourth place. The quaternion is copied to the frame first because
// that is where the restored QuaternionToAffine is given it.
void NFS_THISCALL BuildTransform_667ff0(void* self, void* out) {
    unsigned char* const source = At<unsigned char*>(self, 4);
    unsigned quaternion[4];
    quaternion[0] = At<unsigned>(source, 0x14);
    quaternion[1] = At<unsigned>(source, 0x18);
    quaternion[2] = At<unsigned>(source, 0x1c);
    quaternion[3] = At<unsigned>(source, 0x20);
    ::nfs::math::QuaternionToAffine(quaternion, out);

    unsigned char* const again = At<unsigned char*>(self, 4);
    unsigned char* const row = static_cast<unsigned char*>(out) + 0x30;
    At<unsigned>(row, 0x00) = At<unsigned>(again, 0x04);
    At<unsigned>(row, 0x04) = At<unsigned>(again, 0x08);
    At<unsigned>(row, 0x08) = At<unsigned>(again, 0x0c);
    At<unsigned>(row, 0x0c) = 0x3f800000u;
}

// 0x0066FCE0. A ten-argument parameter block: the type name goes in first
// through the restored writer, then the magic, the self pointer, and the ten
// arguments in the order the original stores them, which is not the order they
// arrive in.
void* NFS_THISCALL ConstructParams_66fce0(void* self, unsigned a0, unsigned a1,
                                          unsigned a2, unsigned a3,
                                          unsigned a4, unsigned a5,
                                          unsigned a6, unsigned a7,
                                          unsigned char a8, unsigned a9) {
    nfs::message::RBComplexParams_TypeName(reinterpret_cast<unsigned*>(self));
    At<unsigned>(self, 0x04) = 0xa6b47facu;
    At<unsigned>(self, 0x10) = a0;
    At<unsigned>(self, 0x1c) = a3;
    At<unsigned>(self, 0x14) = a1;
    At<unsigned>(self, 0x18) = a2;
    At<unsigned>(self, 0x28) = a6;
    At<unsigned>(self, 0x20) = a4;
    At<unsigned>(self, 0x24) = a5;
    At<unsigned>(self, 0x34) = a9;
    At<void*>(self, 0x08) = self;
    At<unsigned char>(self, 0x2c) = a8;
    At<unsigned>(self, 0x30) = a7;
    return self;
}

}  // namespace nfs::sweep23

NFS_BIND_CODE(0x00667770, nfs::sweep23::StoreQuad_667770);
NFS_DIAGNOSTIC_CODE(0x00667770, nfs::sweep23::StoreQuad_667770);
NFS_BIND_CODE(0x0046fd60, nfs::sweep23::StoreQuad_667770);
NFS_DIAGNOSTIC_CODE(0x0046fd60, nfs::sweep23::StoreQuad_667770);
NFS_BIND_CODE(0x00667ff0, nfs::sweep23::BuildTransform_667ff0);
NFS_DIAGNOSTIC_CODE(0x00667ff0, nfs::sweep23::BuildTransform_667ff0);
NFS_BIND_CODE(0x006691d0, nfs::sweep23::PVehicle_IsLoading);
NFS_DIAGNOSTIC_CODE(0x006691d0, nfs::sweep23::PVehicle_IsLoading);
NFS_BIND_CODE(0x006696e0, nfs::sweep23::PhysicsObject_OnService);
NFS_DIAGNOSTIC_CODE(0x006696e0, nfs::sweep23::PhysicsObject_OnService);
NFS_BIND_CODE(0x00669cf0, nfs::sweep23::CopyBlock_669cf0);
NFS_DIAGNOSTIC_CODE(0x00669cf0, nfs::sweep23::CopyBlock_669cf0);
NFS_BIND_CODE(0x00669f50, nfs::sweep23::Commit_669f50);
NFS_DIAGNOSTIC_CODE(0x00669f50, nfs::sweep23::Commit_669f50);
NFS_BIND_CODE(0x0066a020, nfs::sweep23::Ready_66a020);
NFS_DIAGNOSTIC_CODE(0x0066a020, nfs::sweep23::Ready_66a020);
NFS_BIND_CODE(0x0066a3c0, nfs::sweep23::RBSmackable_CanCollideWithWorld);
NFS_DIAGNOSTIC_CODE(0x0066a3c0, nfs::sweep23::RBSmackable_CanCollideWithWorld);
NFS_BIND_CODE(0x0066a780, nfs::sweep23::FindEntry_66a780);
NFS_DIAGNOSTIC_CODE(0x0066a780, nfs::sweep23::FindEntry_66a780);
NFS_BIND_CODE(0x0066b1d0, nfs::sweep23::Sample_66b1d0);
NFS_DIAGNOSTIC_CODE(0x0066b1d0, nfs::sweep23::Sample_66b1d0);
NFS_BIND_CODE(0x0066fce0, nfs::sweep23::ConstructParams_66fce0);
NFS_DIAGNOSTIC_CODE(0x0066fce0, nfs::sweep23::ConstructParams_66fce0);
