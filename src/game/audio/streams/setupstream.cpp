#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/banks/message_bank_records.h"
#include "game/audio/queues/channel_messages.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {

// 0x00831D15 -- MessageBankRecords::Find, cdecl, one word: the descriptor for the
// identifier its argument points at, or null.
// 0x00832D5E and 0x00832D6D -- allocate and release through the hooks at
// 0x009C2BF8 and 0x009C2BFC, cdecl, one word each.

// 0x008348DA, 101 bytes. Post a message: look up the descriptor of `id`
// (passed by the address of its own argument slot, and read back from it
// afterwards), allocate 4 + 4 * (signed byte +0xB of the descriptor)
// bytes, put the identifier first and the payload words after it, and
// deliver it; a refused message is released again. Nothing is done when
// the descriptor or the block is missing. Referenced only from a table;
// what it leaves in eax is whatever the last callee left, so it is void.
// cdecl, bare `ret`.
void PostMessage_8348da(const void* payload, unsigned id) {
    unsigned identifier = id;
    unsigned char* const entry =
        static_cast<unsigned char*>(MessageBankRecords::Find(&identifier));
    if (entry == nullptr) {
        return;
    }
    const unsigned size =
        static_cast<unsigned>(static_cast<int>(
                                  static_cast<signed char>(entry[0xb])) *
                                  4 +
                              4);
    unsigned* const block =
        static_cast<unsigned*>(MessageBankRuntime::Allocate(size));
    if (block == nullptr) {
        return;
    }
    block[0] = identifier;
    ::nfs::CopyBlock(block + 1, payload, size - 4);
    if (AudioChannelMessages::Deliver(block) == 0) {
        MessageBankRuntime::Release(block);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x008348da, nfs::audio::PostMessage_8348da);
NFS_DIAGNOSTIC_CODE(0x008348da, nfs::audio::PostMessage_8348da);
