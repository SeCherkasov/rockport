#include "game/message/sequencer/event_sequencer.h"
#include "game/message/sequencer/registry_storage.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}

unsigned EventSequencerRegistry::SetClockBits(unsigned timeBits) {
    using ClockWord = unsigned __attribute__((may_alias));
    *reinterpret_cast<volatile ClockWord*>(&SequencerClock()) = timeBits;
    return timeBits;
}

void EventSequencerRegistry::Update(float time) {
    if (time <= SequencerClock()) return;
    unsigned timeBits;
    __builtin_memcpy(&timeBits, &time, sizeof(timeBits));
    unsigned index = 0;
    while (index < RegisteredSequencerCount()) {
        auto* const system = RegisteredSequencerSystems()[index];
        // A completed system removes itself; ask the same registry slot again.
        if (!system->UpdateEncoded(index, timeBits)) ++index;
    }
    SetClockBits(timeBits);
}
void EventSequencerRegistry::Advance(float delta) {
    if (delta <= NFS_OBJ(sharedFloatZero)) return;
    // 645910 stores the sum as float before the registry time comparison.
    volatile float time = SequencerClock() + delta;
    Update(time);
}
void EventSequencerRegistry::AdvanceEncoded(unsigned deltaBits) {
    Advance(__builtin_bit_cast(float, deltaBits));
}

bool EventSequencerRegistry::RemoveAt(unsigned index) {
    const unsigned count = RegisteredSequencerCount();
    if (index >= count) return false;
    const unsigned last = count - 1;
    auto* const registry = RegisteredSequencerSystems();
    if (index < last) CopyWords(registry + index, registry + index + 1, last - index);
    registry[last] = nullptr;
    RegisteredSequencerCount() = last;
    return true;
}

void EventSequencerRegistry::StopAll(unsigned bound) {
    using Word = unsigned __attribute__((may_alias));
    auto& countCell = static_cast<volatile unsigned&>(RegisteredSequencerCount());
    EventSequencerSystem* volatile* const registry = RegisteredSequencerSystems();
    unsigned count = countCell;
    for (unsigned cursor = 0; cursor < count; ++cursor) {
        auto* const system = registry[cursor];
        unsigned index = 0;
        while (index < count && registry[index] != system) ++index;
        if (index == count) index = 0xffffffffu;
        const unsigned termination = *reinterpret_cast<volatile Word*>(
            NFS_AT(bss_0092040C));
        system->TerminateAction(termination, index, bound, 1u, 0u);
        // Termination can erase or replace registry entries and its count.
        count = countCell;
    }
}

void EventSequencerSystem::Unregister() {
    if (activeSpan == nullptr) return;
    const unsigned count = RegisteredSequencerCount();
    auto* const registry = RegisteredSequencerSystems();
    for (unsigned index = 0; index < count; ++index) {
        if (registry[index] == this) {
            EventSequencerRegistry::RemoveAt(index);
            return;
        }
    }
}
}
namespace nfs::init {
void Update_6458c0(float time) { message::EventSequencerRegistry::Update(time); }
void UpdateDelta_645910(float delta) { message::EventSequencerRegistry::Advance(delta); }
bool NFS_REGPARM3 RemoveAt_627510(unsigned index) {
    return message::EventSequencerRegistry::RemoveAt(index);
}
}
namespace nfs::sweep23 {
void NFS_THISCALL UnregisterSelf_6340d0(void* self) {
    static_cast<message::EventSequencerSystem*>(self)->Unregister();
}
}
NFS_BIND_CODE(0x006458c0, nfs::init::Update_6458c0);
NFS_DIAGNOSTIC_CODE(0x006458c0, nfs::init::Update_6458c0);
NFS_BIND_CODE(0x00645910, nfs::init::UpdateDelta_645910);
NFS_DIAGNOSTIC_CODE(0x00645910, nfs::init::UpdateDelta_645910);
NFS_BIND_CODE(0x00627510, nfs::init::RemoveAt_627510);
NFS_DIAGNOSTIC_CODE(0x00627510, nfs::init::RemoveAt_627510);
NFS_BIND_CODE(0x006340d0, nfs::sweep23::UnregisterSelf_6340d0);
NFS_DIAGNOSTIC_CODE(0x006340d0, nfs::sweep23::UnregisterSelf_6340d0);
NFS_BIND_CODE(0x0063cba0, nfs::message::EventSequencerRegistry::StopAll);
NFS_DIAGNOSTIC_CODE(0x0063cba0, nfs::message::EventSequencerRegistry::StopAll);

NFS_BIND_CODE(0x006274c0, nfs::message::EventSequencerRegistry::SetClockBits);
NFS_DIAGNOSTIC_CODE(0x006274c0, nfs::message::EventSequencerRegistry::SetClockBits);
