#include "game/audio/banks/message_bank_queue_storage.h"
#include "game/audio/banks/message_bank_layout.h"
#include "game/audio/banks/message_bank_records.h"
#include "game/audio/queues/channel_slots.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"




// The slot pick of a stream channel, on its own: the same steps
// DrainChannel 0x008324DD (audio/drainchannel.cpp) carries inline. No
// direct call to it is in the image; it sits right before that body.
// Belongs next to audio/drainchannel.cpp.

namespace nfs::audio {
namespace {

// 0x00831D15 -- the entry a pending pair names, cdecl, one word; or null.
// 0x00831C3B -- the eight-byte scratch filled from an entry, cdecl, two
// words; zero when nothing was produced.

// 0x0083247E, 95 bytes. Picks a slot for a channel. The channel in edi
// (`lea eax,[edi*8+0x9C2A20]` first, never written), nothing on the stack,
// `ebp` frame, bare `ret`; the slot in eax.
//
// 0x00832484..0x008324B5: the pair of the channel (eight bytes each from
//   0x009C2A20) with a first half-word other than 0xFFFF is looked up
//   (0x00831D15) and its scratch filled (0x00831C3B).
// 0x008324B7..0x008324DB: the slot is asked for (0x00832336) with the
//   scratch when that produced something, else with null; a produced
//   scratch that got no slot asks once more with null.
int PickSlot_83247eBody(unsigned channel) {
    unsigned scratch[2];
    scratch[0] = 0;
    scratch[1] = 0;
    int produced = 0;
    auto* const pair = reinterpret_cast<message_bank_queue::KeyHalf*>(
        message_bank_queue::PendingAddress(channel));
    if (*pair != 0xffffu) {
        void* const entry = MessageBankRecords::Find(pair);
        if (entry != nullptr) {
            produced = MessageBankLayout::ReadOptionalSection(
                entry, reinterpret_cast<MessageBankLayout::OptionalSection*>(scratch));
        }
    }
    int slot = AudioChannelSlots::SelectBest(
        produced != 0 ? scratch : nullptr, channel);
    if (produced != 0 && slot < 0) {
        slot = AudioChannelSlots::SelectBest(nullptr, channel);
    }
    return slot;
}

}  // namespace

// Outside the unnamed namespace: a replacement declared inside one has no
// external symbol and `make abi` reports it missing from the module.
NFS_TAKE_EDI_CDECL_R(0, int, PickSlot_83247e, (), PickSlot_83247eBody)

}  // namespace nfs::audio

NFS_BIND_CODE(0x0083247e, nfs::audio::PickSlot_83247e);
NFS_DIAGNOSTIC_CODE(0x0083247e, nfs::audio::PickSlot_83247e);
