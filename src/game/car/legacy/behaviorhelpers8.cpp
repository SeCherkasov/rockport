#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/legacy/class_008ad350.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
void* NFS_STDCALL MatrixMultiply_7e7d5e(void* out, const void* first, const void* second);;
using MatrixMultiply_7e7d5eFn = void* NFS_STDCALL(void* out, const void* first, const void* second);;
}  // namespace nfs::render

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// Construct, Multiply, PlaceA, PlaceB and others, zPhysicsBehaviors.obj.

namespace nfs::car {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace


}  // namespace nfs::car

namespace nfs::car {
using Find6b03e0Fn = void* NFS_THISCALL(void* list, unsigned key);

// 0x006B6790, 231 bytes. Constructor: PInput::PInput (0x0069CAD0,
// `ret 0x4`) with params; IInputPlayer at +0x74 (0x006B55A0, `ret 0x4`)
// with the owner [params+4] upcast to its +0x10 sub-object (null-checked,
// 0x006B67BE); vtables 0x008AC6BC / 0x008AC6B4 / 0x008AC670 / 0x008AC658
// at +0 / +8 / +0x48 / +0x74; ActionQueue at +0x84 (0x00643FC0, `ret 0x4`)
// with 0; the words +0x310..+0x328 and byte +0x32C cleared; interfaces
// 0x004040E0 and 0x00403770 of the owner list ([+0x34]+4) into +0x7C and
// +0x80. Answers `this`. Thiscall, `ret 0x4`.
using Base6b6790Fn = void NFS_THISCALL(void* self, void* arg);


}  // namespace nfs::car

namespace nfs::car {
namespace {

}  // namespace

// 0x006BC660 and 0x006BC6A0, 62 bytes each. Hands the stored position to
// 0x004FD2C0 (stdcall, `ret 0x10`, answer in st(0) passed on): the given
// word, the 16-bit field at +0x5A (or +0x5C) times the float at
// 0x008A8DB4, the signed byte at +0x52, and the 16-bit field at +0x58
// times the float at 0x008AE820, both products rounded into their
// argument slots. Thiscall, `ret 0x4`.
using Place6bc660Fn = long double NFS_STDCALL(
    unsigned first, float second, int third, float fourth);

namespace {

inline long double Place6bc660(void* self, unsigned word, unsigned field) {
    const int lead = At<short>(self, 0x58);
    const int kind = At<signed char>(self, 0x52);
    const int tail = At<short>(self, field);
    const float fourth =
        static_cast<long double>(lead) * NFS_OBJ(sharedFloatOne256th);
    const float second =
        static_cast<long double>(tail) * NFS_OBJ(sharedFloatOne1024th);
    return ::nfs::CodeAt<Place6bc660Fn>(0x004fd2c0u)(word, second, kind,
                                                     fourth);
}

}  // namespace

long double NFS_THISCALL PlaceA_6bc660(void* self, unsigned word) {
    return Place6bc660(self, word, 0x5a);
}

}  // namespace nfs::car

namespace nfs::car {
long double NFS_THISCALL PlaceB_6bc6a0(void* self, unsigned word) {
    return Place6bc660(self, word, 0x5c);
}

}  // namespace nfs::car

namespace nfs::car {
// 0x006BC9A0, 46 bytes. Multiplies this matrix by the second argument
// through 0x007E7D5E (`jmp ds:0x008904B0`, D3DXMatrixMultiply, stdcall,
// all 64 bytes of the destination written) into a 0x40-byte local and
// copies it word by word (`rep movsd`, 16 words) into the first argument,
// which is the answer. thiscall, `ret 0x8`.
using Multiply6bc9a0Fn = void* NFS_STDCALL(float* out, const float* left,
                                           const float* right);

float* NFS_THISCALL Multiply_6bc9a0(const float* self, float* out,
                                    const float* right) {
    float product[16];
    ::nfs::Named<::nfs::render::MatrixMultiply_7e7d5eFn>(&::nfs::render::MatrixMultiply_7e7d5e)(product, self, right);
    CopyWords(out, product, 16);
    return out;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006bc660, nfs::car::PlaceA_6bc660);
NFS_DIAGNOSTIC_CODE(0x006bc660, nfs::car::PlaceA_6bc660);
NFS_BIND_CODE(0x006bc6a0, nfs::car::PlaceB_6bc6a0);
NFS_DIAGNOSTIC_CODE(0x006bc6a0, nfs::car::PlaceB_6bc6a0);
NFS_BIND_CODE(0x006bc9a0, nfs::car::Multiply_6bc9a0);
NFS_DIAGNOSTIC_CODE(0x006bc9a0, nfs::car::Multiply_6bc9a0);
