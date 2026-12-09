#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/message/queues/actionqueue.h"
#include "core/original_data/shared/float_gap_threshold.h"
#include "game/message/queues/input_mapping.h"
#include "game/message/io_module.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
unsigned FloatBits(const float& value) {
    unsigned bits;
    __builtin_memcpy(&bits, &value, sizeof(bits));
    return bits;
}
}
void ActionQueue::PollInput() {
    if (mapping == nullptr || enabled == 0) return;
    const int deviceIndex = port;
    if (deviceIndex < 0) return;
    void* const device = InputModule::Acquire()->DeviceAt(deviceIndex);
    if (device == nullptr) return;
    unsigned event[3] = {0, 0, 0};
    mapping->RefreshValues(device);
    InputMapping* const bindings = mapping;
    InputBinding* const end = bindings->sentinel;
    InputBinding* group = end->next;
    InputBinding* value = group;
    if (value == end) return;
    const float zero = NFS_OBJ(sharedFloatZero);
    do {
        if (value->action != group->action) group = value;
        if (value->currentValue < zero) { value = value->next; continue; }
        long double moved = static_cast<long double>(value->currentValue) - value->previousValue;
        if (moved < zero) moved = -moved;
        if (!(moved > NFS_OBJ(sharedFloatGapThreshold))) { value = value->next; continue; }
        bool report = true;
        const unsigned kind = value->kind;
        if (kind == 0 && group != end) {
            InputBinding* other = group;
            while (other != end) {
                if (other != value) {
                    if (other->action != value->action) break;
                    if (other->kind == 0 && other->currentValue > value->currentValue) {
                        report = false;
                        break;
                    }
                }
                other = other->next;
            }
        }
        if (report) {
            event[0] = 0;
            const float now = value->currentValue;
            const float previous = value->previousValue;
            const float mark = NFS_OBJ(sharedGeneralHalf);
            if (kind > 4) report = false;
            else if (kind == 1 || kind == 3) report = now >= mark && previous < mark && previous >= zero;
            else if (kind == 2 || kind == 4) report = now < mark && previous >= mark;
        }
        if (report) {
            event[0] = value->action;
            event[2] = FloatBits(value->currentValue);
            event[1] = *reinterpret_cast<unsigned*>(static_cast<unsigned char*>(device) + 0x24);
            if (event[0] != 0) Accept({event});
        }
        StoreWord(value, offsetof(InputBinding, previousValue), FloatBits(value->currentValue));
        value = value->next;
    } while (value != bindings->sentinel);
}
}
namespace nfs::init {
void NFS_THISCALL Refresh_642c90(void* self, void* device) {
    static_cast<message::ActionQueue*>(self)->mapping->RefreshValues(device);
}
void NFS_THISCALL ReportCrossings_6448e0(void* self) {
    static_cast<message::ActionQueue*>(self)->PollInput();
}
}
NFS_BIND_CODE(0x006448e0, nfs::init::ReportCrossings_6448e0);
NFS_DIAGNOSTIC_CODE(0x006448e0, nfs::init::ReportCrossings_6448e0);

NFS_BIND_CODE(0x00642c90, nfs::init::Refresh_642c90);
NFS_DIAGNOSTIC_CODE(0x00642c90, nfs::init::Refresh_642c90);
