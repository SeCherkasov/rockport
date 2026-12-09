#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/registry/audio_group_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Preserve the original forward DWORD stores, including overlapping records.
void CopyWords(void* destination, const void* source, unsigned words) {
    volatile unsigned* out = static_cast<volatile unsigned*>(destination);
    const unsigned* in = static_cast<const unsigned*>(source);
    while (words != 0) {
        *out = *in;
        ++out;
        ++in;
        --words;
    }
}
} // namespace

// Current-group lookup returns the raw record base, not its key field.
void* AudioGroupRegistry::FindCommandInCurrentGroup(unsigned key, unsigned mask) {
    void* const head = Global<void*>(::nfs::audio::ActiveBankAddress());
    unsigned char* const records =
        static_cast<unsigned char*>(At<void*>(head, 0x18));
    int slot = static_cast<int>(*(records + 0xf)) - 1;
    if (slot < 0) {
        return nullptr;
    }
    const unsigned wanted = key & mask;
    const unsigned short* const order =
        static_cast<const unsigned short*>(At<void*>(head, 0x24));
    do {
        const unsigned index = order[slot];
        unsigned char* const record = records + index * 4;
        if ((At<unsigned>(record, 0xc) & mask & 0xffffffu) == wanted) {
            return record;
        }
        --slot;
    } while (slot >= 0);
    return nullptr;
}

// Every in-arena slot advances the cursor by its observed record byte count.
void AudioGroupRegistry::AdvanceArenaCursor(unsigned char*& cursor,
                                          unsigned char* limit,
                                          unsigned char* slot) {
    for (int block = 4; block != 0; --block) {
        for (int step = 0; step != 4; ++step) {
            unsigned char* const held =
                *reinterpret_cast<unsigned char**>(slot + step * 4 - 4);
            if (held >= cursor && held < limit) {
                cursor += static_cast<unsigned>(At<unsigned char>(held, 0xf)) *
                              12u +
                          0x14u;
            }
        }
        slot += 0x10;
    }
}

void AudioGroupRegistry::CopyAndTagArenaRecord(unsigned char* cursor, void* record,
                                             unsigned needed) {
    CopyWords(cursor, record, needed / 4u);
    const unsigned word = At<unsigned>(cursor, 0x10);
    // The DWORD copy can alias the singleton's pointer representation.
    void* current;
    __builtin_memcpy(&current,
                     reinterpret_cast<const unsigned char*>(::nfs::audio::ActiveBankAddress()),
                     sizeof current);
    const unsigned mixed =
        ((At<unsigned>(current, 0x14) << 18) ^ word) & 0x1c0000u;
    At<unsigned>(cursor, 0x10) = word ^ mixed;
}

void* AudioGroupRegistry::CopyRecordToCurrentArena(void* record) {
    const unsigned needed =
        static_cast<unsigned>(At<unsigned char>(record, 0xf)) * 12u + 0x14u;
    unsigned char* const head =
        static_cast<unsigned char*>(Global<void*>(::nfs::audio::ActiveBankAddress()));
    unsigned char* cursor = head + 0x100;
    unsigned char* const limit = head + 0x1100;
    AdvanceArenaCursor(cursor, limit, head + 0xc4);
    if (cursor + needed >= limit) {
        return nullptr;
    }
    CopyAndTagArenaRecord(cursor, record, needed);
    return cursor;
}

} // namespace nfs::audio

NFS_BIND_CODE(0x0082bfd0, nfs::audio::AudioGroupRegistry::FindCommandInCurrentGroup);
NFS_DIAGNOSTIC_CODE(0x0082bfd0, nfs::audio::AudioGroupRegistry::FindCommandInCurrentGroup);
NFS_BIND_CODE(0x0082c1d0, nfs::audio::AudioGroupRegistry::CopyRecordToCurrentArena);
NFS_DIAGNOSTIC_CODE(0x0082c1d0, nfs::audio::AudioGroupRegistry::CopyRecordToCurrentArena);
