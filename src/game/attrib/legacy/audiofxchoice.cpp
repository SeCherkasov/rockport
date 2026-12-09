#include "core/original_data/shared/shared_float_operands.h"
#include "game/attrib/collections/collection_handle.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
void* NFS_THISCALL Attrib_Gen_effects_AudioFX_BOTTOM(void* owner);
void* NFS_THISCALL Attrib_Gen_effects_AudioFX_REAR(void* owner);
void* NFS_THISCALL Attrib_Gen_effects_AudioFX_SIDE(void* owner);
void* NFS_THISCALL Attrib_Gen_effects_AudioFX_TOP(void* owner);
}  // namespace nfs::attrib



// Which of the effects' AudioFX collections a world effect plays with: the
// direction to it against two rows of the listener's matrix picks front,
// rear, top, bottom or side, and the answer is a reference to it.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline long double Wide(float value) { return value; }

// 0x00454810 -- Attrib::Instance::GetAttributePointer, thiscall (instance,
// key, index), `ret 8`.
// 0x006269B0 -- the default data area of a size, cdecl.
using ChooseAudioFX7689e0DefaultFn = void*(unsigned size);
// 0x00768650 REAR, 0x00768690 TOP, 0x00768600 BOTTOM, 0x00768670 SIDE --
// thiscall on the instance, no words.
using ChooseAudioFX7689e0FieldFn = void* NFS_THISCALL(void* instance);

// The body of 0x007689E0; the thunk below hands it ecx and edi.
//
// 0x007689F8..0x00768A12: no matrix or no vector is the instance's own
//   reference at +0x8.
// 0x00768A18..0x00768A53: the dot product with the first row stays on the
//   register stack; the one with the third row is stored as a float.
// 0x00768A57..0x00768AC5: below -0.707 on the first row is the field
//   0x53DE9F00 (the inline accessor, 12 bytes of default); above 0.707 is
//   REAR; then below and above on the third row are TOP and BOTTOM, and
//   anything else is SIDE.
// 0x00768ACA..0x00768B4A: the field is assigned into a local reference; a
//   reference with both its first two words set is copied out, otherwise
//   the instance's own is.
void* ChooseAudioFXBody_7689e0(const float* vector, void* instance, void* out,
                               const float* matrix) {
    if (matrix != nullptr && vector != nullptr) {
        CollectionRef spec = {0u, 0u, nullptr};
        const long double front = (Wide(matrix[2]) * vector[2] +
                                   Wide(matrix[1]) * vector[1]) +
                                  Wide(matrix[0]) * vector[0];
        volatile float up = static_cast<float>(
            (Wide(matrix[10]) * vector[2] + Wide(matrix[9]) * vector[1]) +
            Wide(matrix[8]) * vector[0]);
        const float low = NFS_OBJ(sharedFloatNegative0p707);
        const float high = NFS_OBJ(sharedFloat0p707);
        void* field;
        if (front < low) {
            field = static_cast<const CollectionHandle*>(instance)->ValuePointer(0x53de9f00u, 0);
            if (field == nullptr) {
                field = ::nfs::Named<ChooseAudioFX7689e0DefaultFn>(&::nfs::attrib::DefaultValuePtr)(0xc);
            }
        } else if (front > high) {
            field =
                ::nfs::Named<ChooseAudioFX7689e0FieldFn>(&::nfs::attrib::Attrib_Gen_effects_AudioFX_REAR)(
                    instance);
        } else if (up < low) {
            field =
                ::nfs::Named<ChooseAudioFX7689e0FieldFn>(&::nfs::attrib::Attrib_Gen_effects_AudioFX_TOP)(
                    instance);
        } else if (up > high) {
            field =
                ::nfs::Named<ChooseAudioFX7689e0FieldFn>(&::nfs::attrib::Attrib_Gen_effects_AudioFX_BOTTOM)(
                    instance);
        } else {
            field =
                ::nfs::Named<ChooseAudioFX7689e0FieldFn>(&::nfs::attrib::Attrib_Gen_effects_AudioFX_SIDE)(
                    instance);
        }
        spec.AssignFrom(
            static_cast<const CollectionRef*>(field));
        if (spec.collection_key != 0 && spec.class_key != 0) {
            static_cast<CollectionRef*>(out)->CopyFrom(&spec);
            if (spec.collection != nullptr) {
                spec.Release();
            }
            return out;
        }
        if (spec.collection != nullptr) {
            spec.Release();
        }
    }
    static_cast<CollectionRef*>(out)->CopyFrom(
        static_cast<const CollectionRef*>(At<void*>(instance, 0x8)));
    return out;
}

}  // namespace

// 0x007689E0, 363 bytes. The AudioFX reference for a direction: the vector
// in ecx (`cmp ecx,esi` at 0x00768A10, then read), the effects instance in
// edi (`mov ecx,edi` at 0x00768A4F, `[edi+0x8]`; never written first), then
// (the answer's reference, the matrix) on the stack; cdecl, bare `ret`, the
// callers 0x00779460 and 0x00786C40 clear two words. The answer in eax is
// the first word. The fs:0 frame only guards the local reference.
NFS_TAKE_ECX_EDI_CDECL_R(2, void*, ChooseAudioFX_7689e0,
                         ([[maybe_unused]] const float* vector,
                          [[maybe_unused]] void* instance,
                          [[maybe_unused]] void* out,
                          [[maybe_unused]] const float* matrix),
                         ChooseAudioFXBody_7689e0)

}  // namespace nfs::attrib

NFS_BIND_CODE(0x007689e0, nfs::attrib::ChooseAudioFX_7689e0);
NFS_DIAGNOSTIC_CODE(0x007689e0, nfs::attrib::ChooseAudioFX_7689e0);
