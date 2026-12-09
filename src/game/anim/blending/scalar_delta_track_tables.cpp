#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/anim/blending/scalar_delta_track_tables.h"
#include "game/anim/resources/animation_allocator_storage.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/anim/legacy/class_008957c8.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

template <class Signature>
inline Signature* Slot(const void* object, unsigned offset) {
    const char* const table = *reinterpret_cast<const char* const*>(object);
    return *reinterpret_cast<Signature* const*>(table + offset);
}

// A borrowed initialization context. The published buffers belong to the
// existing track; callbacks, failure behavior and cleanup boundaries stay there.
class ScalarTableInitialization {
public:
    explicit ScalarTableInitialization(void* input)
        : self(input), obj(static_cast<Class_008957C8*>(input)),
          source(At<void*>(input, 0x0c)) {}

    bool HasEntries() const {
        const unsigned entries = At<unsigned short>(source, 0x0e);
        return entries != 0;
    }

    void AllocateBuffers() {
        void* const manager = ::nfs::anim::CurrentAnimationChannelManager();
        using Take = void* NFS_THISCALL(void*, unsigned);

        void* first = Slot<Take>(manager, 0x14)(
            manager, At<unsigned short>(source, 0x0e) << 2);
        obj->field_18 = first;
        At<void*>(self, 0x14) = first;

        void* second = Slot<Take>(::nfs::anim::CurrentAnimationChannelManager(), 0x14)(
            ::nfs::anim::CurrentAnimationChannelManager(), At<unsigned short>(source, 0x0e) << 2);
        obj->field_24 = second;
        At<void*>(self, 0x20) = second;

        void* wide = Slot<Take>(::nfs::anim::CurrentAnimationChannelManager(), 0x14)(
            ::nfs::anim::CurrentAnimationChannelManager(), At<unsigned short>(source, 0x0e) << 4);
        At<void*>(self, 0x2c) = wide;
    }

    void PopulateCoefficients() {
        if (At<unsigned short>(source, 0x0e) == 0) { return; }

        const char* record = static_cast<const char*>(source) + 0x14;
        unsigned offset = 0;
        for (unsigned entry = 0; entry < At<unsigned short>(source, 0x0e);
             ++entry) {
            PopulateRow(record, offset);
            record += 0x0c;
            offset += 0x10;
        }
    }

private:
    // Copy the unscaled span as a word before reading it as a float. Bounds
    // use the record's span after the in-place scale store, as before.
    void PopulateRow(const char* record, unsigned offset) {
        At<int>(At<void*>(self, 0x2c), offset + 0x0) =
            *reinterpret_cast<const int*>(record + 0x0);
        ::nfs::StoreWord(At<void*>(self, 0x2c), offset + 0x4,
                         *reinterpret_cast<const int*>(record + 0x4));
        At<float>(At<void*>(self, 0x2c), offset + 0x4) =
            At<float>(At<void*>(self, 0x2c), offset + 0x4) *
            Constant(NFS_AT_INT(sharedFloat0p000015259022));

        const float span = *reinterpret_cast<const float*>(record + 0x4);

        At<float>(At<void*>(self, 0x2c), offset + 0x8) =
            *reinterpret_cast<const unsigned short*>(record + 0x8) *
                Wide(span) * Constant(NFS_AT_INT(sharedFloat0p000030518044)) -
            span;

        At<float>(At<void*>(self, 0x2c), offset + 0xc) =
            *reinterpret_cast<const unsigned short*>(record + 0xa) *
            Wide(span) * Constant(NFS_AT_INT(sharedFloat0p000030518044));
        At<float>(At<void*>(self, 0x2c), offset + 0xc) =
            At<float>(At<void*>(self, 0x2c), offset + 0xc) *
            Constant(NFS_AT_INT(animationByteScale));
    }

    void* self;
    Class_008957C8* obj;
    void* source;
};

}  // namespace

// 0x00495980: Class_008957C8 scalar delta track, thiscall0/void, plain RET.
void NFS_THISCALL ScalarDeltaTrackTables::InitializeBuffers(void* self) {
    ScalarTableInitialization tables{self};
    if (!tables.HasEntries()) { return; }
    tables.AllocateBuffers();
    tables.PopulateCoefficients();
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x00495980, nfs::anim::ScalarDeltaTrackTables::InitializeBuffers);
NFS_DIAGNOSTIC_CODE(0x00495980, nfs::anim::ScalarDeltaTrackTables::InitializeBuffers);
