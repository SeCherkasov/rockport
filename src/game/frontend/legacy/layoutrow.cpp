#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008a1450.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void ElementCentre_524ee0(void* element, float* across, float* down);
void ElementExtent_515520(void* element, float* across, float* down);
void ElementOrigin_514fd0(void* element, float* across, float* down);
void PlaceElementCentre_525050(void* element, float across, float down);
void PlaceElementOrigin_524cc0(void* element, float across, float down);
}  // namespace nfs::frontend



// LayoutRow, zFe2.obj.

namespace nfs::frontend {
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

inline long double Wide(float value) {
    return value;
}

}  // namespace

// 0x00574680 -- thiscall, bare `ret`: no stack arguments. Slot 4 of
// vtable_008A1450. Lays out six widgets from one set of measurements.
//
// Object fields:
//
//   +0x0C float  left of the frame        +0x10 float  top of the frame
//   +0x1C float  left of the parent       +0x20 float  top of the parent
//   +0x24 handle the frame itself, zero when there is none
//   +0x2C handle the first line           +0x30 handle the second line
//   +0x3C float  the height of a line     +0x44 float  the first baseline
//   +0x48 float  the second baseline      +0x4C handle the third widget
//   +0x50 handle the fourth widget        +0x5C handle the measured text
//
// Every measurement helper takes the thing and two out-pointers, and the two
// answers are not interchangeable: 0x00515520 and 0x00524EE0 are read at
// their second answer here, 0x00514FD0 at its first. The stack slots MSVC
// hands them are reused across blocks, and one of those reuses is a real
// dependency rather than an accident -- the second answer of the very first
// 0x00515520 is added back in five blocks later. It is named `first_extent`
// below for that reason.
//
// 0x008933D4 is 0.5 and 0x0089096C is 1.0. Every product and sum is computed
// at eighty bits and rounded once, where it is stored -- that is what the
// original's `fld; fmul; fadd; fstp DWORD` does, and collapsing it to float
// arithmetic rounds twice.
void NFS_THISCALL LayoutRow_574680(void* self) {
    auto* const object = static_cast<::nfs::frontend::Class_008A1450*>(self);
    using MeasureAFn = void(void*, float*, float*);
    using MeasureBFn = void(void*, float*, float*);
    using MeasureCFn = void(void*, float*, float*);
    using SetPairFn = void(void*, float, float);
    using MovePairFn = void(void*, float, float);

    const long double half = Wide(NFS_OBJ(sharedGeneralHalf));

    float first_lead = 0.0f;
    float first_extent = 0.0f;
    ::nfs::Named<MeasureAFn>(&::nfs::frontend::ElementExtent_515520)(object->field_5c, &first_lead,
                                           &first_extent);
    ::nfs::Named<SetPairFn>(&::nfs::frontend::PlaceElementOrigin_524cc0)(
        object->field_2c, object->field_c,
        static_cast<float>(Wide(first_extent) * half + Wide(object->field_10)));

    // Both fields are spilled before the measurement and read from the spill
    // after it.
    float line_height = object->field_3c;
    float first_base = object->field_44;
    float second_lead = 0.0f;
    float second_extent = 0.0f;
    ::nfs::Named<MeasureBFn>(&::nfs::frontend::ElementCentre_524ee0)(object->field_5c, &second_lead,
                                           &second_extent);
    ::nfs::Named<MovePairFn>(&::nfs::frontend::PlaceElementCentre_525050)(
        object->field_5c,
        static_cast<float>(Wide(line_height) * half + Wide(first_base)),
        second_extent);

    float second_base = object->field_48;
    float third_lead = 0.0f;
    float third_extent = 0.0f;
    ::nfs::Named<MeasureCFn>(&::nfs::frontend::ElementOrigin_514fd0)(object->field_5c, &third_lead,
                                           &third_extent);
    ::nfs::Named<SetPairFn>(&::nfs::frontend::PlaceElementOrigin_524cc0)(object->field_5c, third_lead,
                                          second_base);

    line_height = object->field_3c;
    first_base = object->field_44;
    void* const second_line = object->field_30;
    float fourth_lead = 0.0f;
    float fourth_extent = 0.0f;
    ::nfs::Named<MeasureBFn>(&::nfs::frontend::ElementCentre_524ee0)(second_line, &fourth_lead, &fourth_extent);
    ::nfs::Named<MovePairFn>(&::nfs::frontend::PlaceElementCentre_525050)(
        second_line,
        static_cast<float>(Wide(line_height) * half + Wide(first_base)),
        fourth_extent);

    second_base = object->field_48;
    float fifth_lead = 0.0f;
    float fifth_extent = 0.0f;
    ::nfs::Named<MeasureCFn>(&::nfs::frontend::ElementOrigin_514fd0)(object->field_30, &fifth_lead,
                                           &fifth_extent);
    ::nfs::Named<SetPairFn>(&::nfs::frontend::PlaceElementOrigin_524cc0)(
        object->field_30, fifth_lead,
        static_cast<float>(Wide(second_base) + Wide(first_extent) +
                           Wide(NFS_OBJ(sharedUnitAndBaseInterface, .unity))));

    const float band = static_cast<float>(Wide(object->field_3c) * half +
                                          Wide(object->field_44));
    float sixth_lead = 0.0f;
    float sixth_extent = 0.0f;
    ::nfs::Named<MeasureAFn>(&::nfs::frontend::ElementExtent_515520)(object->field_50, &sixth_lead,
                                           &sixth_extent);
    ::nfs::Named<SetPairFn>(&::nfs::frontend::PlaceElementOrigin_524cc0)(
        object->field_4c, object->field_48,
        static_cast<float>(Wide(band) - (Wide(object->field_3c) * half +
                                         Wide(sixth_lead))));

    ::nfs::Named<SetPairFn>(&::nfs::frontend::PlaceElementOrigin_524cc0)(
        object->field_50, object->field_48,
        static_cast<float>(Wide(object->field_3c) * half + Wide(band)));

    void* const frame = object->field_24;
    if (frame != nullptr) {
        ::nfs::Named<SetPairFn>(&::nfs::frontend::PlaceElementOrigin_524cc0)(
            frame,
            static_cast<float>(Wide(object->field_c) -
                               Wide(object->field_1c)),
            static_cast<float>(Wide(object->field_10) -
                               Wide(object->field_20)));
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00574680, nfs::frontend::LayoutRow_574680);
NFS_DIAGNOSTIC_CODE(0x00574680, nfs::frontend::LayoutRow_574680);
