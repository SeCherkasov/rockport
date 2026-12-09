#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/sim/world.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/frontend/manager/manager.h"
#include "game/frontend/input/joy_input.h"
#include "game/frontend/input/input_event_table.h"
#include "game/frontend/text/text_input_tracker.h"
#include "game/message/queues/actionqueue.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::frontend {
namespace {
template<class T> T& At(void* base,unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base)+offset);
}
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
// A slot number of four means slot zero: 0x005594AD and 0x005594CD send that
// case to the code at 0x005594D2, which reads the array at its base.
int SlotOf(int number) { return number == 4 ? 0 : number; }

void WakeSlot(JoyInput& input, int slot) {
    if (input.Queue(slot)->IsEnabled() != 0u) {
        return;
    }
    // The original loads the pointer a second time for the call that follows.
    input.Queue(slot)->SetEnabled(1);
}

// Kind 0x87, from 0x00559457.
void HandleSlotChange(JoyInput& input, int index) {
    void* const state = NFS_OBJ(bss_0091CF90, .field_00);

    // 0x0055945C: the flag is put up only when the bit is set and the byte at
    // the base of the state is two. The store of one at 0x00559468 stands
    // above the test that keeps it, and the fall-through at 0x00559472 puts it
    // back down again.
    int split = 0;
    if ((At<unsigned char>(state, 0x12c) & 0x4u) != 0u &&
        At<unsigned char>(state, 0x0) == 2u) {
        split = 1;
    }

    // 0x0055947F..0x00559486: `dec`, `neg`, `sbb al,al`, `inc al` is the mode
    // word being exactly one, and the `or` puts the flag above beside it. The
    // `je` at 0x00559497 reads the flags that `or` left.
    const bool both =
        (::nfs::sim::SimulationWorld::UserMode() == 1u) || split != 0;

    // The state global is read again at 0x00559488; both bytes are signed.
    void* const owner = NFS_OBJ(bss_0091CF90, .field_00);
    const int first = At<signed char>(owner, 0xc);
    int second = -1;
    if (both) {
        second = At<signed char>(owner, 0xd);
    }

    if (index == first) {
        if (both && second != -1) {
            WakeSlot(input, SlotOf(second));
        }
    } else if (index == second) {
        if (both && first != -1) {
            WakeSlot(input, SlotOf(first));
        }
    }

    // 0x005594F7. The arm for four reaches slot zero the same way.
    if (index == 4) {
        WakeSlot(input, 0);
    } else if (index != -1) {
        WakeSlot(input, index);
    }
}

// What a matched record does with the event, from 0x005595A0.
void PublishValue(void* item, int index, FrontendInputEvent& event) {
    const long double value =
        item != nullptr
            ? static_cast<long double>(At<float>(item, 0x8))
            : static_cast<long double>(Global<const float>(NFS_AT(sharedFloatZero)));
    const int truncated =
        ::nfs::math::IntegerConversion::ToInt32(value + Global<const float>(NFS_AT(sharedGeneralHalf)));
    *reinterpret_cast<std::int32_t*>(FrontendInputEventSlotAddress(event, index)) = truncated;

    if (TextInputTracker::Global()->HasActiveField()) {
        return;
    }
    if (item == nullptr) {
        return;
    }

    // Both tests are `fucompp` with `test ah,0x44` and `jp`. That mask takes
    // C3 and C2, and of the four outcomes only "equal" leaves a single bit
    // standing, so `jp` carries "greater", "less" and "unordered" away
    // together. What falls through is the plain ordered equality, which is
    // what `==` says in C++ as well -- a NaN goes with the jump on both sides.
    const unsigned kind = At<unsigned>(item, 0x0);
    const float one = Global<const float>(NFS_AT(sharedUnitAndBaseInterface));
    if (kind == 0x27u) {
        if (At<float>(item, 0x8) == one) {
            FEManager::RefreshMusicButton();
        }
    } else if (kind == 0x28u) {
        FEManager::Current()->secondMusicButtonHeld =
            At<float>(item, 0x8) == one ? 1u : 0u;
    }
}

// Everything that is not kind 0x87, from 0x00559545.
void HandleValue(JoyInput& input, int index, void* item) {
    // 0x00559548. The answer is never read; the call is in the original and
    // stays here with it.
    input.Queue(index)->IsEnabled();

    for (auto& event : FrontendInputEvents()) {
        if (input.Queue(index)->ActiveDevice() == 0u) {
            *reinterpret_cast<std::int32_t*>(FrontendInputEventSlotAddress(event, index)) = 0;
        } else {
            // The event kind is read again on each iteration, after ActiveDevice.
            const unsigned kind = item != nullptr ? At<unsigned>(item, 0x0) : 0u;
            if (event.kind == kind) {
                PublishValue(item, index, event);
                return;
            }
        }
    }
}

}  // namespace

// --------------------------------------------------------------- 0x00559400
//
// Thiscall, no stack words, bare `ret`. Nothing in the answer: the caller goes
// straight from the call into its own frame.
void JoyInput::PublishEvents() {
    // Preserve native slot tests (including 4 and -1) in this one-slot walk.
    int index = ::nfs::Opaque(0);
    for (;;) {
        auto* const ring = Queue(index);
        if (ring != nullptr &&
            ring->IsEmpty() == 0u) {
            do {
                void* item = nullptr;
                item = Queue(index)->GetAction();
                if (item != nullptr && At<unsigned>(item, 0x0) == 0x87u) {
                    HandleSlotChange(*this, index);
                } else {
                    HandleValue(*this, index, item);
                }
                Queue(index)->Advance();
            } while (Queue(index)->IsEmpty() == 0u);
        }
        ++index;
        if (index >= 1) {
            break;
        }
    }

    BindControllers();
}

}  // namespace nfs::frontend

namespace nfs::frontend {
void NFS_THISCALL PublishDeviceEvents_559400(void** self) {
    reinterpret_cast<JoyInput*>(self)->PublishEvents();
}
}
NFS_BIND_CODE(0x00559400, nfs::frontend::PublishDeviceEvents_559400);
NFS_DIAGNOSTIC_CODE(0x00559400, nfs::frontend::PublishDeviceEvents_559400);
