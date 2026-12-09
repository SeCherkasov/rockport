#include "game/world/triggers/world_publication.h"
#include "core/field.h"
#include "game/message/events/event_scratch.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/triggers/wtrigger.h"
#include "core/original_data/shared/objects.h"

using nfs::message::EventScratch;

namespace nfs::world {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const unsigned char*>(self) + offset);
}

}  // namespace

// 0x007668A0. When self[0x18] carries an event list, re-seeds a global record
// at 0x0091F170 from self[0x30..0x3c] (leaving one field at a constant 1.0f,
// as the original does by overwriting a dead write with the immediate),
// records the argument and a second global's [4] field, then fires the list
// through 0x00633F40. Independently, clears bit 8 of self[0x10] whenever bit
// 9 is set (the original tests one bit and clears a different one).
unsigned NFS_THISCALL WTrigger::FireEvents(WTrigger* self, unsigned arg) {
    auto* const wTrigger = self;
    if (wTrigger->eventList != nullptr) {
        using Slot = EventScratch::Slot;
        unsigned* const words = EventScratch::Words();
        volatile unsigned* const published = words;
        const auto field = [published](Slot slot) -> volatile unsigned& {
            return published[static_cast<unsigned>(slot)];
        };
        // `mov edi,0x91f170; mov ecx,0x19; rep stos`. Through the barrier
        // the base stays the one the original names.
        __builtin_memset(::nfs::Opaque(words), 0, sizeof(EventScratch));
        unsigned char* const src = reinterpret_cast<unsigned char*>(self) + 0x30u;
        // Keep publication and source reads in the original order.
        field(Slot::SourceKey) = arg;
        field(Slot::PositionX) = At<volatile unsigned>(src, 0x0u);
        field(Slot::PositionY) = At<volatile unsigned>(src, 0x4u);
        field(Slot::PositionZ) = At<volatile unsigned>(src, 0x8u);
        field(Slot::PositionW) = 0x3f800000u;
        field(Slot::Trigger) = reinterpret_cast<unsigned>(self);
        void* const other = NFS_OBJ(publishedWorldTriggerManager);
        field(Slot::TriggerPayload) = At<volatile unsigned>(other, 0x4u);
        void* const list = wTrigger->eventList;
        // This existing message boundary keeps the native ignored second
        // word until its owner publishes a packet-preserving public entry.
        ::nfs::CodeAt<void(void*, unsigned)>(0x00633f40u)(list, 0u);
    }
    // `mov eax,[esi+0x10]` is the last write to eax on both paths, so the
    // flag word -- masked or not -- is what the function leaves behind.
    unsigned flags = wTrigger->flags;
    if ((flags & 0x00000200u) != 0u) {
        flags &= 0xfffffeffu;
        wTrigger->flags = flags;
    }
    return flags;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007668a0, nfs::world::WTrigger::FireEvents);
NFS_DIAGNOSTIC_CODE(0x007668a0, nfs::world::WTrigger::FireEvents);
