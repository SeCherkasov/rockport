#include "core/fill.h"
#include "game/audio/mixer/mixmap_callbacks.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "game/audio/mixer/nfsmixmap.h"
#include "game/audio/mixer/mixer_lookup_table.h"
#include "game/audio/original_data/objects.h"

// 0x004E9780 -- turn one packed mixer key into the address of the field it
// names.
//
// thiscall, `ret 0xC`: the key is the first stack argument, and two further
// arguments are read a byte at a time -- the one at +0x8 chooses between two
// fields of the record that was found, the one at +0xC chooses between two
// answers for the 0x80000000 class.
//
// The key is read in four places: bits 31..29 are the class, bits 23..16 the
// index into the list at +0x5C, bits 15..11 a second index handed to the
// lookup, and bits 7..0 a third. Bit 28 splits the 0x20000000 class in two.
//
// Five lookups, one per class, all `ret 0x8` and all with the same shape; each
// answers a record whose +0x4 is the block the field lives in. What the class
// then decides is the offset into that block, and whether the block is reached
// through one more indirection.
//
// The 0x40000000 and 0x60000000 classes do not look anything up: they ask the
// hook at 0x00914400 for a block, and when it has none they cut a fresh
// sixty-four byte one out of the array at +0x128, clear it, and hand it to the
// hook at 0x00914404. The answer there is that block plus four times the
// bottom four bits of the key.
//
// A class the dispatch does not name answers 0x00914414, which is what eax
// holds from 0x004E9796 onwards on every path that does not overwrite it.

namespace nfs::audio {

constinit MixMapCallbacks MixMapCallbacks::slots_{};

void* NFS_THISCALL NFSMixMap_GetObjectPtr(void* self, unsigned key,
                                           int wantSecond, int wantDirect) {
    auto* const nfs_mix_map = static_cast<NFSMixMap*>(self);
    const unsigned kind = key & 0xe0000000u;
    const unsigned index = (key >> 16) & 0xffu;
    const unsigned channel = (key >> 11) & 0x1f;

    if (kind == 0x00000000u) {
        const auto* const table = static_cast<MixerLookupTable*>(nfs_mix_map->field_5c[index]);
        const auto* const found = table->FindObjectFields(key, channel);
        auto* const block = static_cast<unsigned char*>(found->fields);
        if (static_cast<unsigned char>(wantSecond) != 0) {
            return block + 8;
        }
        return *reinterpret_cast<unsigned char**>(block) + 0x0c;
    }

    if (kind == 0xa0000000u) {
        const auto* const table = static_cast<MixerLookupTable*>(nfs_mix_map->field_5c[index]);
        const auto* const found = table->FindExtendedFields(key, channel);
        auto* const block = static_cast<unsigned char*>(found->fields);
        if (static_cast<unsigned char>(wantSecond) != 0) {
            return block + 0x18;
        }
        return block + 0x1c;
    }

    if (kind == 0x80000000u) {
        const auto* const table = static_cast<MixerLookupTable*>(nfs_mix_map->field_5c[index]);
        auto* const found = table->FindDirectObject(key, channel);
        if (static_cast<unsigned char>(wantDirect) != 0) {
            return found;
        }
        auto* const block = static_cast<unsigned char*>(found->fields);
        if (static_cast<unsigned char>(wantSecond) != 0) {
            return block + 0x0c;
        }
        return block + 0x10;
    }

    if (kind == 0x20000000u) {
        const auto* const table = static_cast<MixerLookupTable*>(nfs_mix_map->field_5c[index]);
        if ((key & 0x10000000u) != 0) {
            return static_cast<unsigned char*>(table->FindCommandGroup(key, channel)->fields) + 4;
        }
        return static_cast<unsigned char*>(table->FindPackedCommandGroup(key, channel)->fields) + 8;
    }

    if (kind == 0x40000000u || kind == 0x60000000u) {
        unsigned char* block =
            reinterpret_cast<unsigned char*>(MixMapCallbacks::Slots().findBlock(key));
        const unsigned lane = key & 0xfu;
        if (block == nullptr) {
            // 0x004E98FD -- cut the next sixty-four byte record and clear it.
            const unsigned taken = nfs_mix_map->field_68;
            block = nfs_mix_map->field_128 + (taken << 6);
            nfs_mix_map->field_68 = taken + 1;
            // 0x004E9915 -- sixteen words cleared. The original writes them
            // out one by one; a loop here would become a call to memset,
            // which it never makes, so the fill goes through core/fill.h.
            ::nfs::FillWords(block, 0, 16);
            MixMapCallbacks::Slots().publishBlock(key, reinterpret_cast<unsigned*>(block));
        }
        return block + lane * 4u;
    }

    return reinterpret_cast<void*>(NFS_COPY_LOCATION(bss_00914414).Address());
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004e9780, nfs::audio::NFSMixMap_GetObjectPtr);
NFS_DIAGNOSTIC_CODE(0x004e9780, nfs::audio::NFSMixMap_GetObjectPtr);
