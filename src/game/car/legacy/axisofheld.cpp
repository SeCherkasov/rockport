#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/transforms/transform.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car
namespace nfs::math {
}  // namespace nfs::math



namespace nfs::math {

float* QuaternionAxisX(const float* quaternion, float* result);

}  // namespace nfs::math

namespace nfs::shape21 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Through the address rather than by name: the original makes a plain `call`
// here, and the axis bodies are named by several registrations each -- three
// for Z, two for Y, two for X -- so none of them has one address of its own
// for the relay to send it to. Only the address itself says where the call
// has to land: our body today, a neighbouring plugin's patch tomorrow.
using QuaternionAxisFn = decltype(::nfs::math::QuaternionAxisX);

// A quaternion two dereferences away from `this`, and a buffer to write the
// answer into. The field holds a pointer to a pointer, not to the quaternion.
template <unsigned Field, unsigned Target>
float* NFS_THISCALL AxisOfHeld(void* self, float* result) {
    return CodeAt<QuaternionAxisFn>(Target)(
        *reinterpret_cast<const float**>(At<unsigned char*>(self, Field)),
        result);
}

template <unsigned Field>
void NFS_THISCALL AffineOfHeld(void* self, void* result) {
    ::nfs::math::QuaternionToAffine(
        *reinterpret_cast<const void**>(At<unsigned char*>(self, Field)),
        result);
}

}  // namespace nfs::shape21

NFS_BIND_CODE(0x0069a040, nfs::shape21::AxisOfHeld<0x18u, 0x005ca870u>);
NFS_DIAGNOSTIC_CODE(0x0069a040, nfs::shape21::AxisOfHeld<0x18u, 0x005ca870u>);
NFS_BIND_CODE(0x0069a060, nfs::shape21::AxisOfHeld<0x18u, 0x005ca6f0u>);
NFS_DIAGNOSTIC_CODE(0x0069a060, nfs::shape21::AxisOfHeld<0x18u, 0x005ca6f0u>);
NFS_BIND_CODE(0x0069a080, nfs::shape21::AxisOfHeld<0x18u, 0x005ca7b0u>);
NFS_DIAGNOSTIC_CODE(0x0069a080, nfs::shape21::AxisOfHeld<0x18u, 0x005ca7b0u>);
NFS_BIND_CODE(0x006b6550, nfs::shape21::AffineOfHeld<0x18u>);
NFS_DIAGNOSTIC_CODE(0x006b6550, nfs::shape21::AffineOfHeld<0x18u>);
namespace nfs::shape22 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The target answers in al (0x0048BF2C, 0x0048BAE7) and the wrapper passes
// eax back untouched, so the answer is handed on.
bool ForwardSwapped_48c0e0(const void* first, const void* second, void* third) {
    return ::nfs::CodeAt<bool(const void*, const void*, void*)>(0x0048b5d0u)(
        second, first, third);
}

}  // namespace nfs::shape22

NFS_BIND_CODE(0x0048c0e0, nfs::shape22::ForwardSwapped_48c0e0);
NFS_DIAGNOSTIC_CODE(0x0048c0e0, nfs::shape22::ForwardSwapped_48c0e0);
namespace nfs::shape23 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape23

namespace nfs::shape24 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A pair written into the caller's two words: the node stepped back by the
// offset of its own header, and the object itself. A null node stays null and
// is not stepped back.
template <unsigned Offset>
void* NFS_THISCALL MakePairFromNode(void* self, void* out) {
    unsigned char* const node = At<unsigned char*>(self, 0);
    void** const pair = static_cast<void**>(out);
    pair[0] = node == nullptr ? nullptr : node - Offset;
    pair[1] = self;
    return out;
}

}  // namespace nfs::shape24

NFS_BIND_CODE(0x006a50c0, nfs::shape24::MakePairFromNode<0x58u>);
NFS_DIAGNOSTIC_CODE(0x006a50c0, nfs::shape24::MakePairFromNode<0x58u>);
namespace nfs::shape25 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A pair made of the object and the base it sits on. A null object gives a
// null base, and the second half is then the same null.
template <unsigned Delta>
void** NFS_THISCALL PairFromSelf(void* self, void** out) {
    out[0] = (self != nullptr) ? static_cast<unsigned char*>(self) - Delta
                               : nullptr;
    out[1] = self;
    return out;
}

}  // namespace nfs::shape25

NFS_BIND_CODE(0x006a50f0, nfs::shape25::PairFromSelf<0x58u>);
NFS_DIAGNOSTIC_CODE(0x006a50f0, nfs::shape25::PairFromSelf<0x58u>);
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

// Two records are the same when their first two words are.
int NFS_THISCALL FirstTwoWordsEqual(void* self, const void* other) {
    const unsigned* const them = static_cast<const unsigned*>(other);
    return (At<unsigned>(self, 0) == them[0] &&
            At<unsigned>(self, 4) == them[1])
               ? 1
               : 0;
}

}  // namespace nfs::shape27

NFS_BIND_CODE(0x00467740, nfs::shape27::FirstTwoWordsEqual);
NFS_DIAGNOSTIC_CODE(0x00467740, nfs::shape27::FirstTwoWordsEqual);
NFS_BIND_CODE(0x00667990, nfs::shape27::FirstTwoWordsEqual);
NFS_DIAGNOSTIC_CODE(0x00667990, nfs::shape27::FirstTwoWordsEqual);
