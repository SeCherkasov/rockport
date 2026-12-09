#include "game/audio/mixer/voice_mixer.h"
#include "game/audio/memory/audio_record_arena.h"
#include "game/audio/streams/stream_effect_graph.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// One record is taken into a list, its trailing empty fields are trimmed, and
// the stream that follows it is walked past to find where the next record
// begins.

namespace nfs::audio {
namespace {

template <class T>
inline T Read(const void* base, int offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

template <class T>
inline void Write(void* base, int offset, T value) {
    __builtin_memcpy(static_cast<unsigned char*>(base) + offset, &value,
                     sizeof value);
}

template <class T>
inline T ReadAt(unsigned address) {
    unsigned where = address;
    __asm__("" : "+r"(where));
    T value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(where), sizeof value);
    return value;
}

template <class T>
inline void WriteAt(unsigned address, T value) {
    unsigned where = address;
    __asm__("" : "+r"(where));
    __builtin_memcpy(reinterpret_cast<void*>(where), &value, sizeof value);
}

using BigFn = int(const void*, int);

// How many bytes one item of the stream takes, by its first byte.
inline unsigned StepFor(unsigned char lead) {
    unsigned where = NFS_AT(data_0090C568);
    __asm__("" : "+r"(where));
    unsigned step;
    __builtin_memcpy(&step, reinterpret_cast<const void*>(where + lead * 4u),
                     sizeof step);
    return step;
}

}  // namespace

// 0x008215FC. cdecl with three stack arguments and a bare `ret`; it answers the
// record it made, or nothing when there was no room for one.
//
// The second argument names a list: its head is the entry of the table at
// 0x009C22FC, and an empty one first gets a thousand and twenty-four bytes hung
// on the *other* table, 0x009C22F4, at the same entry. That is what the
// original does with the two tables, and the one it tests is not the one it
// fills.
//
// The record itself is a hundred and thirty-two bytes; it goes on the head of
// the list and the fourteen words the third argument opens with are copied into
// it. Its fields are numbered by the byte at 0x009C2319, and the ones at the
// end that read as zero are cut off: what is left goes to both +0x44 and +0x48.
// The original asks 0x008244AC about the last field twice over before it starts
// cutting; that call only reads bytes, so the second answer is the first one
// again.
//
// What follows the fourteen words is a stream of items whose lengths the table
// at 0x0090C568 gives by their first byte. It is walked field by field -- as
// many items as the field at +0xC says, then twelve bytes for every count the
// field at +0x24 says -- so that where the last field starts (0x009C2304) and
// where the record ends (0x009C2300) can both be written down.
void* Enrol_8215fc(void* owner, int which, const void* source) {
    const int at = which * 4;

    unsigned char* const asked = ReadAt<unsigned char*>(NFS_AT(bss_009C22FC));
    if (Read<int>(asked, at) == 0) {
        void* const room = ::nfs::audio::AudioRecordArena::Allocate(0x400u);
        Write<void*>(ReadAt<unsigned char*>(NFS_AT(bss_009C22F4)), at, room);
    }

    unsigned char* const record =
        static_cast<unsigned char*>(::nfs::audio::AudioRecordArena::Allocate(0x84u));
    if (record == nullptr) {
        return nullptr;
    }

    unsigned char* const head = ReadAt<unsigned char*>(NFS_AT(bss_009C22FC)) + at;
    Write<void*>(record, 0, Read<void*>(head, 0));
    Write<void*>(head, 0, record);

    {
        const void* from = source;
        void* to = record + 4;
        unsigned words = 0xe;
        __asm__ volatile("rep movsl"
                         : "+S"(from), "+D"(to), "+c"(words)
                         :
                         : "memory");
    }

    const unsigned char* walk =
        static_cast<const unsigned char*>(source) + 0x38;

    int last = static_cast<int>(ReadAt<unsigned char>(NFS_AT(bss_009C2319))) - 1;
    int live;
    if (::nfs::CodeAt<BigFn>(0x008244acu)(record + last * 4 + 0x0c, 4) != 0) {
        live = ReadAt<unsigned char>(NFS_AT(bss_009C2319));
    } else if (::nfs::CodeAt<BigFn>(0x008244acu)(record + last * 4 + 0x0c, 4) !=
               0) {
        live = last + 1;
    } else {
        unsigned char* cut = record + last * 4 + 0x0c;
        do {
            cut -= 4;
            --last;
        } while (::nfs::CodeAt<BigFn>(0x008244acu)(cut, 4) == 0);
        live = last + 1;
    }

    Write<int>(record, 0x48, live);
    Write<int>(record, 0x44, live);

    if (last > 0) {
        unsigned char* field = record + 0x24;
        int left = last;
        do {
            int items = ::nfs::CodeAt<BigFn>(0x008244acu)(field - 0x18, 4);
            while (items > 0) {
                walk += StepFor(*walk);
                --items;
            }
            const int rows = ::nfs::CodeAt<BigFn>(0x008244acu)(field, 4);
            field += 4;
            --left;
            walk += rows * 12;
        } while (left != 0);
    }

    int items = ::nfs::CodeAt<BigFn>(0x008244acu)(record + last * 4 + 0x0c, 4);
    WriteAt<const unsigned char*>(NFS_AT(bss_009C2304), walk);
    while (items > 0) {
        walk += StepFor(*walk);
        --items;
    }
    WriteAt<const unsigned char*>(NFS_AT(bss_009C2300), walk);

    StreamEffectGraphBuilder::Build(reinterpret_cast<unsigned>(owner), source,
                                    which, reinterpret_cast<StreamEffectRecord*>(record));

    WriteAt<unsigned>(NFS_AT(bss_009C2320), reinterpret_cast<unsigned>(&VoiceMixer::Mix));
    Write<int>(ReadAt<unsigned char*>(NFS_AT(bss_009C2324)), at, 1);

    return record;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x008215fc, nfs::audio::Enrol_8215fc);
NFS_DIAGNOSTIC_CODE(0x008215fc, nfs::audio::Enrol_8215fc);
