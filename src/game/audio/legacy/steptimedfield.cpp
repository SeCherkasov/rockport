#include "game/audio/state/audio_clock_state.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/string/string.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::shape33 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// One slot of the sink's vtable. Its answer is dropped at both call sites.
using SinkFn = void NFS_THISCALL(void*, int);

}  // namespace

// 0x0082DBB0 and two copies. See the note at the top of the file for the
// widths and for the three parity-carried comparisons; everything below is
// written the way it is because of one of them.
template <unsigned Field, unsigned Slot>
void StepTimedField(void* self) {
    short const target = At<short>(self, Field + 0x0au);
    unsigned const span = At<unsigned>(self, Field + 0x04u) & 0xffffu;
    short const origin = At<short>(self, Field + 0x08u);

    // Both are rounded to single precision on the way out of the original's
    // `fstp DWORD PTR`, and the difference between them is not.
    float const target_f = static_cast<float>(static_cast<int>(target));
    float const origin_f = static_cast<float>(static_cast<int>(origin));
    float reach = target_f - origin_f;

    unsigned const kind = At<unsigned char>(self, Field + 0x0cu) & 0x7fu;
    bool const rising = !(reach < 0.0f);

    unsigned const elapsed =
        ::nfs::audio::AudioGroupTimestamp() - At<unsigned>(self, Field + 0x00u);
    float t = static_cast<float>(elapsed) / static_cast<float>(span);

    if (t >= 1.0f) {
        void* const sink = At<void*>(self, 0x12cu);
        unsigned const vtable = *reinterpret_cast<unsigned*>(sink);
        (*reinterpret_cast<SinkFn**>(vtable + Slot))(sink, target);
        At<unsigned short>(self, Field + 0x08u) = 0xffffu;
        At<unsigned short>(self, Field + 0x0au) = 0xffffu;
        At<unsigned short>(self, Field + 0x0cu) = 0xffffu;
        At<unsigned>(self, Field + 0x00u) = 0u;
        return;
    }

    if (rising) {
        t = 1.0f - t;
    }

    // Anything but 1, 2 and 3 leaves the -1.0 the original loaded before the
    // chain of `dec ecx` ever ran -- a sentinel the range test below throws
    // out. It is the default arm, not a missing one.
    float weight = -1.0f;
    if (kind == 1u) {
        weight = 1.0f - t;
    } else if (kind == 2u) {
        weight = 1.0f - t * t;
    } else if (kind == 3u) {
        // The scale is the game's own word; see the note at the top of the
        // file for why it is not a literal here.
        weight = (1.0f / t) * Global<const float>(NFS_AT(rdata_008C613C));
    }

    // The lower of the two ends, chosen by a signed sixteen-bit compare, plus
    // the distance between them taken as a magnitude.
    float const base = (target >= origin) ? origin_f : target_f;
    if (reach < 0.0f) {
        reach = -reach;
    }

    if (!(weight >= 0.0f)) {
        return;
    }
    if (!(weight <= 1.0f)) {
        return;
    }

    void* const sink = At<void*>(self, 0x12cu);
    unsigned const vtable = *reinterpret_cast<unsigned*>(sink);
    int const value =
        static_cast<int>(static_cast<long long>(weight * reach + base));
    (*reinterpret_cast<SinkFn**>(vtable + Slot))(sink, value);
}

}  // namespace nfs::shape33

NFS_BIND_CODE(0x0082dbb0, nfs::shape33::StepTimedField<0x30u, 0x38u>);
NFS_DIAGNOSTIC_CODE(0x0082dbb0, nfs::shape33::StepTimedField<0x30u, 0x38u>);
NFS_BIND_CODE(0x0082dd50, nfs::shape33::StepTimedField<0x40u, 0x48u>);
NFS_DIAGNOSTIC_CODE(0x0082dd50, nfs::shape33::StepTimedField<0x40u, 0x48u>);
NFS_BIND_CODE(0x0082def0, nfs::shape33::StepTimedField<0x50u, 0x50u>);
NFS_DIAGNOSTIC_CODE(0x0082def0, nfs::shape33::StepTimedField<0x50u, 0x50u>);
