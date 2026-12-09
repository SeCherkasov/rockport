#include "game/world/original_data/scenery_effect_slots.h"
#include "game/world/roads/current_track.h"
#include "game/world/streaming/track_streamer_sections.h"
#include "game/world/triggers/tunnel_zone_cache.h"
#include "game/world/streaming/streamed_record_ring.h"
#include "game/runtime/exit_registry.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include <cstdlib>

#include "game/world/roads/trackstreamersection.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/roads/trackstreamer.h"
#include "game/world/roads/trackstreamerqueuesafety.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::race {
}  // namespace nfs::race
namespace nfs::world {
long double NFS_THISCALL TopologyCoordinate_GetElevation([[maybe_unused]] void* self, const float* source, [[maybe_unused]] void* first, [[maybe_unused]] void* second, unsigned char* hit);
}  // namespace nfs::world



// One run of plain functions from 0x007265E0 to 0x00728410 -- the bookkeeping
// of the streaming heap and of the record sets that ride on it. Three data
// structures describe the original run; the skid-clan sweep is now owned by SkidClan.
//
// The first is the circular list at 0x009AA494. Its head word's own address is
// the sentinel, so an empty list holds itself; 0x009AA498 is the tail. Chunk
// records go on it in 0x00727110 and come off in 0x007270B0, and four lookups
// walk it. The separate skid-clan ring at 0x009AA480 is owned by SkidClan.
//
// The second is the block table of a stream heap: a doubly linked list of
// 0x30-byte descriptors at owner+0x28, each holding an address at +0x08, a
// size at +0x0C and a used flag at +0x10, with a spare list at owner+0x20 that
// freed descriptors go back to. 0x00727990 frees a block and coalesces it with
// either neighbour; 0x007276A0 and 0x007276E0 are the two ends of the spare
// list; 0x00727A90 and 0x00728410 are walks MSVC left standing after their
// bodies were optimised away.
//
// The third is the region table of the track streamer, records of 0x5C bytes
// with a count at +0x04, which src/game/world/streaming/streamer.cpp already describes.
//
// Where the far side is already ours it is called by name and the declaration
// below is the definition's head copied word for word, so that a convention
// drifting apart between the two links is a build error rather than a wrong
// call. Where the far side is still the game's, the address is used.

namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory

namespace nfs::str {
char* CopyBounded(char* dst, const char* src, int size);
unsigned Hash(const char* text);
}  // namespace nfs::str

namespace nfs::world {
unsigned CountNodes_727170(const void* key, const void* tag);
}  // namespace nfs::world

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& AtConst(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The originals spell their fills out inline: rep stosd over the whole words
// and rep stosb over the remainder. Written as a C loop the run would go to
// memset at -O3, and the original makes no call there, so the two string
// operations stand here exactly as they stand there.
inline void FillZero(void* destination, unsigned bytes) {
    unsigned char* out = static_cast<unsigned char*>(destination);
    unsigned words = bytes >> 2;
    unsigned tail = bytes & 3u;
    __asm__ volatile("rep stosl"
                     : "+D"(out), "+c"(words)
                     : "a"(0u)
                     : "memory");
    __asm__ volatile("rep stosb"
                     : "+D"(out), "+c"(tail)
                     : "a"(0u)
                     : "memory");
}

__attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
containers::RingLinks* NFS_THISCALL ReleaseStreamedRecords(void* storage) {
    return static_cast<containers::RingLinks*>(storage)->ClearRuntimeNodes();
}

void ReleaseStreamedRecordRing() { ReleaseStreamedRecords(StreamedRecordRing::Head()); }

int InitializeStreamedRecordRing() {
    containers::RingLinks::InitializeSentinel(StreamedRecordRing::Head());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseStreamedRecordRing);
}

// The object the current record set belongs to, if there is one.
const void* CurrentKey() {
    void* const owner = ::nfs::world::CurrentTrackRecord();
    if (owner == nullptr) {
        return nullptr;
    }
    const int key = At<short>(owner, 0x8a);
    return reinterpret_cast<const void*>(static_cast<unsigned>(key));
}

// The first record of a 0x30-byte run inside a chunk, and how many of them
// there are. Both handlers below spell this out the same way: the run starts
// at the sixteen-byte boundary at or after chunk+0x17, ends where the chunk
// ends, and the length between them is divided unsigned while the count is
// then tested signed.
struct RecordRun {
    unsigned char* first;
    int count;
};

RecordRun RunOfChunk(void* chunk) {
    const unsigned base = reinterpret_cast<unsigned>(chunk);
    const unsigned aligned = (base + 0x17u) & 0xfffffff0u;
    const unsigned span = base + 8u + At<unsigned>(chunk, 0x4) - aligned;

    RecordRun run;
    run.first = reinterpret_cast<unsigned char*>(aligned);
    run.count = static_cast<int>(span / 0x30u);
    return run;
}


}  // namespace

// ---------------------------------------------------------------------------
// Heap sift, bit set, named record head
// ---------------------------------------------------------------------------

// 0x007266D0. thiscall, `ret 0x8`.
//
// A bit set taking its storage from the caller: the number of bits goes to
// +0x00, the buffer to +0x04, and the buffer is cleared over `bits / 8` bytes.
// The original divides with `sar`, so a negative count would clear an enormous
// run rather than nothing; that is kept as written.
void NFS_THISCALL AttachBitset_7266d0(void* self, void* buffer, int bits) {
    At<int>(self, 0x0) = bits;
    At<void*>(self, 0x4) = buffer;
    FillZero(buffer, static_cast<unsigned>(bits >> 3));
}

// 0x00726700. thiscall, `ret 0x4`, and the object comes back in eax.
//
// The head of a named record: a counter at +0x30 and a forty-byte name field
// at +0x08 are cleared, then the name is copied in bounded by the field.
void* NFS_THISCALL InitNamed_726700(void* self, const char* name) {
    At<unsigned>(self, 0x30) = 0u;
    char* const field = &At<char>(self, 0x8);
    FillZero(field, 0x28u);
    nfs::str::CopyBounded(field, name, 0x28);
    return self;
}

// ---------------------------------------------------------------------------
// The record list at 0x009AA494
// ---------------------------------------------------------------------------

// 0x007270B0 and 0x00727110. cdecl, one stack argument, plain `ret`.
//
// The two halves of the chunk handler pair registered together at 0x00889D20:
// the first threads every 0x30-byte record of a 0x00034146 chunk onto the tail
// of the record list, the second takes them all off again. A chunk with any
// other tag is refused with a zero and nothing is touched -- that zero is what
// the loader reads to decide whether the chunk was consumed.
int LinkRecords_7270b0(void* chunk) {
    if (At<unsigned>(chunk, 0x0) != 0x34146u) {
        return 0;
    }

    const RecordRun run = RunOfChunk(chunk);
    unsigned char* node = run.first;
    for (int left = run.count; left > 0; --left) {
        StreamedRecordRing::Head()->LinkAtTail(node);
        node += 0x30;
    }

    attrib::GameplayManager::RespawnIcons();
    return 1;
}

// 0x00727110, the taking-off half. The records are unlinked where they stand;
// nothing is written into them, so the chunk can go back to the loader.
int UnlinkRecords_727110(void* chunk) {
    if (At<unsigned>(chunk, 0x0) != 0x34146u) {
        return 0;
    }

    const RecordRun run = RunOfChunk(chunk);
    unsigned char* node = run.first;
    for (int left = run.count; left > 0; --left) {
        void* const next = At<void*>(node, 0x0);
        void* const prev = At<void*>(node, 0x4);
        At<void*>(prev, 0x0) = next;
        At<void*>(next, 0x4) = prev;
        node += 0x30;
    }

    attrib::GameplayManager::RespawnIcons();
    return 1;
}

// 0x00727280. cdecl, three stack arguments, plain `ret`.
//
// The record list walked for the `index`-th node whose tag at +0x08 matches
// and whose owner at +0x24 is either unset or the one asked for. Note which
// side of that test carries the null: it is the record's own owner field that
// may be zero and then matches anything, not the argument -- 0x00727170 next
// door tests it the other way round, and the two must not be read as one.
void* FindNth_727280(const void* key, const void* tag, unsigned index) {
    auto* const head = StreamedRecordRing::Head();
    void* node = head->next;
    unsigned seen = 0u;
    while (node != head) {
        if (At<const void*>(node, 0x8) == tag) {
            const void* const owner = At<const void*>(node, 0x24);
            if (owner == nullptr || owner == key) {
                if (seen == index) {
                    return node;
                }
                ++seen;
            }
        }
        node = At<void*>(node, 0x0);
    }
    return nullptr;
}

// 0x007272D0. The same with the tag given as a name to hash.
void* FindNthByName_7272d0(const void* key, const char* name, unsigned index) {
    const unsigned tag = nfs::str::Hash(name);
    return FindNth_727280(key, reinterpret_cast<const void*>(tag), index);
}

// 0x00727300. The same with the owner taken from the current record set.
void* GetTrackPositionMarker(const void* tag, unsigned index) {
    return FindNth_727280(CurrentKey(), tag, index);
}

// 0x00727340. Both at once.
void* FindNthCurrentByName_727340(const char* name, unsigned index) {
    const unsigned tag = nfs::str::Hash(name);
    return FindNth_727280(CurrentKey(), reinterpret_cast<const void*>(tag),
                          index);
}

// 0x007271B0. cdecl, two stack arguments; the original replaces its second
// argument in place with the hash and tail jumps onto the count. That count,
// 0x00727170, is ours, so it is called by name -- a jump would land on our own
// first byte.
unsigned CountByName_7271b0(const void* key, const char* name) {
    const unsigned tag = nfs::str::Hash(name);
    return nfs::world::CountNodes_727170(key,
                                         reinterpret_cast<const void*>(tag));
}

// 0x007271D0. The count with the key taken from the current record set.
unsigned CountCurrent_7271d0(const void* tag) {
    return nfs::world::CountNodes_727170(CurrentKey(), tag);
}

// 0x00727200. Both at once. The original hashes before it reads the global,
// which is written out here so the order is not left to the compiler.
unsigned CountCurrentByName_727200(const char* name) {
    const unsigned tag = nfs::str::Hash(name);
    return nfs::world::CountNodes_727170(CurrentKey(),
                                         reinterpret_cast<const void*>(tag));
}

// ---------------------------------------------------------------------------
// The record set object
// ---------------------------------------------------------------------------

// 0x00727380. thiscall, plain `ret`, and the object comes back in eax.
//
// Everything from +0x00 to +0x48C goes to zero: three words by hand, 0x11D
// words by `rep stosd` and three more words by hand at the end, which together
// cover the range without a gap. Two globals go with it.
void* NFS_THISCALL Reset_727380(void* self) {
    FillZero(self, 0x48cu);
    TunnelZoneCache::Get().Clear();
    return self;
}

// 0x00727460. thiscall, `ret 0x4`.
//
// An index into the word table at +0x14 picks a six-byte record out of the
// array whose base is stored at 0x009A3A64. The base is the value there, not
// the address of it: `mov edx,ds:0x9A3A64` then `lea eax,[edx+ecx*2]`.
void* NFS_THISCALL RecordAt_727460(void* self, unsigned index) {
    const unsigned slot = At<unsigned short>(self, 0x14u + index * 2u);
    return reinterpret_cast<unsigned char*>(NFS_OBJ(sceneryRecordTable)) + slot * 6u;
}

// ---------------------------------------------------------------------------
// The block table of the stream heap
// ---------------------------------------------------------------------------

// 0x007276A0. thiscall, `ret 0x10`, and the descriptor comes back in eax.
//
// The first descriptor of the spare list at +0x20 is taken off it and filled
// in: an address at +0x08, a size at +0x0C, a one-byte tag at +0x10 and a
// bounded name in the 0x20 bytes from +0x11. The descriptor is not put onto
// any other list here -- that is the caller's next step.
void* NFS_THISCALL TakeSpare_7276a0(void* self, unsigned address, unsigned size,
                                    unsigned char tag, const char* name) {
    void* const node = At<void*>(self, 0x20);

    void* const next = At<void*>(node, 0x0);
    void* const prev = At<void*>(node, 0x4);
    At<void*>(prev, 0x0) = next;
    At<void*>(next, 0x4) = prev;

    At<unsigned>(node, 0x8) = address;
    At<unsigned>(node, 0xc) = size;
    At<unsigned char>(node, 0x10) = tag;
    nfs::str::CopyBounded(&At<char>(node, 0x11), name, 0x20);
    return node;
}

// 0x007276E0. thiscall, `ret 0x4`. A descriptor onto the back of the spare
// list. eax holds the sentinel on the way out, which is what the `lea` that
// computed it left there; no caller in the image looks at it.
void* NFS_THISCALL PutSpare_7276e0(void* self, void* node) {
    void* const spare = &At<unsigned char>(self, 0x20);
    void* const tail = At<void*>(self, 0x24);
    At<void*>(tail, 0x0) = node;
    At<void*>(spare, 0x4) = node;
    At<void*>(node, 0x4) = tail;
    At<void*>(node, 0x0) = spare;
    return spare;
}

// 0x00727B10. thiscall, `ret 0x8`.
//
// One step along the block list in either direction, with a null standing for
// "start from the end this direction begins at". The sentinel is turned into a
// null answer by `sete/dec/and` rather than a branch, which is the same thing
// written without one.
void* NFS_THISCALL Step_727b10(void* self, unsigned char forward, void* node) {
    void* const sentinel = &At<unsigned char>(self, 0x28);
    void* next;
    if (forward != 0u) {
        next = (node != nullptr) ? At<void*>(node, 0x0) : At<void*>(self, 0x28);
    } else {
        next = (node != nullptr) ? At<void*>(node, 0x4) : At<void*>(self, 0x2c);
    }
    return (next == sentinel) ? nullptr : next;
}

// 0x00728410. thiscall, plain `ret`.
//
// The same walk with the same empty body, one indirection further out: the
// list belongs to the object at +0x844. Every path leaves the sentinel in eax,
// the one that never enters the loop included, so that address is the answer.
void* NFS_THISCALL ListEnd_728410(void* self) {
    auto* const trackStreamer = static_cast<TrackStreamer*>(self);
    return &At<unsigned char>(trackStreamer->field_844, 0x28);
}

// ---------------------------------------------------------------------------
// The region table of the streamer
// ---------------------------------------------------------------------------

// 0x00727D00. thiscall, `ret 0x4`. A word into the first free slot of the four
// at +0x850; a full set drops the word without a word of complaint.
void NFS_THISCALL AddWord_727d00(void* self, unsigned short value) {
    unsigned short* const slots = &At<unsigned short>(self, 0x850);
    for (int i = 0; i < 4; ++i) {
        if (slots[i] == 0u) {
            slots[i] = value;
            return;
        }
    }
}

// 0x00727D30. thiscall, `ret 0x4`. The same four slots, one word taken out.
// The slot is widened with `movsx` before the comparison, so the argument is
// an int and a word of 0xFFFF matches -1 rather than 65535.
void NFS_THISCALL RemoveWord_727d30(void* self, int value) {
    short* const slots = &At<short>(self, 0x850);
    for (int i = 0; i < 4; ++i) {
        if (static_cast<int>(slots[i]) == value) {
            slots[i] = 0;
            return;
        }
    }
}

// ---------------------------------------------------------------------------
// Ground probes
// ---------------------------------------------------------------------------

// 0x00727060. thiscall, `ret 0x4`.
//
// A point is dropped straight down from a fixed height: the caller's two
// horizontal words go into a three-word vector whose third word is the
// constant 0x47C34F8D, and 0x00726F60 is asked about it with a one-byte
// answer slot. The float it hands back on the x87 stack is dropped, and the
// byte -- zero-extended -- is the answer.
//
// The two words are copied as words and not as floats: the original moves them
// with `mov`, which leaves a signalling NaN as it found it.
//
// The probe answers on the register stack and the original drops it with a
// bare `fstp st(0)` at 0x00727094. The declaration says `long double` for that
// reason: the answer is what 0x00726F60 leaves in st(0), and calling it `float`
// would ask GCC to round a value on its way to being thrown away.
unsigned NFS_THISCALL ProbeGround_727060(void* self, const float* source) {
    unsigned probe[3];
    probe[0] = AtConst<unsigned>(source, 0x0);
    probe[1] = AtConst<unsigned>(source, 0x4);
    probe[2] = 0x47c34f8du;

    unsigned char hit = 0u;
    static_cast<void>(
        ::nfs::Named<long double NFS_THISCALL(void*, const float*, void*,
                                               void*, unsigned char*)>(&::nfs::world::TopologyCoordinate_GetElevation)(self, reinterpret_cast<const float*>(probe), nullptr,
                         nullptr, &hit));
    return hit;
}

// 0x00726FE0. thiscall, `ret 0x10`.
//
// The same probe run down a column. The height it starts from is
// 0x47C34F80, every answer that is still below the current ceiling is written
// out and the ceiling drops to that answer less a constant and less the
// caller's step. The walk stops on the first answer at or above the ceiling,
// or when the caller's count is reached, and the number written out is what
// comes back.
//
// The answer never goes through four bytes before it is used. 0x00726F60
// leaves it on the register stack, and the original works with it there: the
// `fcom DWORD PTR [esp+0x18]` at 0x00727022 compares the wide value against
// the ceiling, and the two `fsub` at 0x00727038 and 0x0072703E take the
// constant and the caller's step off the wide value as well. Only two places
// round it: the store into the caller's array (`fld st(0); fstp DWORD PTR
// [ecx+esi*4]`) and the store of the new ceiling (`fstp DWORD PTR
// [esp+0x18]`). Both of those are stores into four-byte memory here too, so
// the rounding falls where the original puts it and nowhere else.
//
// The stop is `test ah,0x1` over `fcom` followed by `je` (0x00727028). That
// mask takes C0 alone, and C0 stands for both "below" and "unordered"; the
// jump out is taken when C0 is clear, that is on an ordered "at or above".
// An unordered pair therefore stays in the loop, and the condition that says
// so in C++ is the plain `depth >= ceiling` -- a negated `<` would answer the
// other way round on a NaN and leave the walk on the first one it met.
int NFS_THISCALL SampleColumn_726fe0(void* self, float* out, int count,
                                     const float* source, float step) {
    unsigned probe[3];
    probe[0] = AtConst<unsigned>(source, 0x0);
    probe[1] = AtConst<unsigned>(source, 0x4);
    probe[2] = 0x47c34f80u;

    int taken = 0;
    while (taken < count) {
        const long double depth =
            ::nfs::Named<long double NFS_THISCALL(void*, const float*, void*,
                                                   void*, unsigned char*)>(&::nfs::world::TopologyCoordinate_GetElevation)(self, reinterpret_cast<const float*>(probe),
                             nullptr, nullptr, nullptr);

        float ceiling;
        __builtin_memcpy(&ceiling, &probe[2], sizeof ceiling);
        if (depth >= ceiling) {
            break;
        }

        out[taken] = static_cast<float>(depth);
        ++taken;

        const float lowered =
            static_cast<float>(depth - Constant(NFS_AT(sharedUnitAndBaseInterface)) - step);
        __builtin_memcpy(&probe[2], &lowered, sizeof lowered);
    }
    return taken;
}

// ---------------------------------------------------------------------------
// Once not taken
// ---------------------------------------------------------------------------
//
// Six addresses of this run -- 0x007273C0, 0x00727EE0, 0x007283D0,
// 0x00727AB0, 0x00727B70 and 0x00727BC0 -- were once held back because
// files in the tree reached them through OriginalAt. All six are replaced
// now in world/ (unload.cpp, servicegamestate.cpp, trackstreamer.cpp,
// publishlargestweight.cpp, slotpoolgetslot.cpp), and none is reached
// through OriginalAt any more.
//
// 0x00726D20 and 0x00726F60 build objects in aligned frames and pass
// overlapping stack slots to game functions. The current implementations
// are in math/segmentcrossesface.cpp and world/groundprobe.cpp.

}  // namespace nfs::world

NFS_BIND_CODE(0x007266d0, nfs::world::AttachBitset_7266d0);
NFS_DIAGNOSTIC_CODE(0x007266d0, nfs::world::AttachBitset_7266d0);
NFS_BIND_CODE(0x00726700, nfs::world::InitNamed_726700);
NFS_DIAGNOSTIC_CODE(0x00726700, nfs::world::InitNamed_726700);
NFS_BIND_CODE(0x00726fe0, nfs::world::SampleColumn_726fe0);
NFS_DIAGNOSTIC_CODE(0x00726fe0, nfs::world::SampleColumn_726fe0);
NFS_BIND_CODE(0x00727060, nfs::world::ProbeGround_727060);
NFS_DIAGNOSTIC_CODE(0x00727060, nfs::world::ProbeGround_727060);
NFS_BIND_CODE(0x007270b0, nfs::world::LinkRecords_7270b0);
NFS_DIAGNOSTIC_CODE(0x007270b0, nfs::world::LinkRecords_7270b0);
NFS_BIND_CODE(0x00727110, nfs::world::UnlinkRecords_727110);
NFS_DIAGNOSTIC_CODE(0x00727110, nfs::world::UnlinkRecords_727110);
NFS_BIND_CODE(0x007271b0, nfs::world::CountByName_7271b0);
NFS_DIAGNOSTIC_CODE(0x007271b0, nfs::world::CountByName_7271b0);
NFS_BIND_CODE(0x007271d0, nfs::world::CountCurrent_7271d0);
NFS_DIAGNOSTIC_CODE(0x007271d0, nfs::world::CountCurrent_7271d0);
NFS_BIND_CODE(0x00727200, nfs::world::CountCurrentByName_727200);
NFS_DIAGNOSTIC_CODE(0x00727200, nfs::world::CountCurrentByName_727200);
NFS_BIND_CODE(0x00727280, nfs::world::FindNth_727280);
NFS_DIAGNOSTIC_CODE(0x00727280, nfs::world::FindNth_727280);
NFS_BIND_CODE(0x007272d0, nfs::world::FindNthByName_7272d0);
NFS_DIAGNOSTIC_CODE(0x007272d0, nfs::world::FindNthByName_7272d0);
NFS_BIND_CODE(0x00727300, nfs::world::GetTrackPositionMarker);
NFS_DIAGNOSTIC_CODE(0x00727300, nfs::world::GetTrackPositionMarker);
NFS_BIND_CODE(0x00727340, nfs::world::FindNthCurrentByName_727340);
NFS_DIAGNOSTIC_CODE(0x00727340, nfs::world::FindNthCurrentByName_727340);
NFS_BIND_CODE(0x00727380, nfs::world::Reset_727380);
NFS_DIAGNOSTIC_CODE(0x00727380, nfs::world::Reset_727380);
NFS_BIND_CODE(0x00727460, nfs::world::RecordAt_727460);
NFS_DIAGNOSTIC_CODE(0x00727460, nfs::world::RecordAt_727460);
NFS_BIND_CODE(0x007276a0, nfs::world::TakeSpare_7276a0);
NFS_DIAGNOSTIC_CODE(0x007276a0, nfs::world::TakeSpare_7276a0);
NFS_BIND_CODE(0x007276e0, nfs::world::PutSpare_7276e0);
NFS_DIAGNOSTIC_CODE(0x007276e0, nfs::world::PutSpare_7276e0);
NFS_BIND_CODE(0x00727b10, nfs::world::Step_727b10);
NFS_DIAGNOSTIC_CODE(0x00727b10, nfs::world::Step_727b10);
NFS_BIND_CODE(0x00727d00, nfs::world::AddWord_727d00);
NFS_DIAGNOSTIC_CODE(0x00727d00, nfs::world::AddWord_727d00);
NFS_BIND_CODE(0x00727d30, nfs::world::RemoveWord_727d30);
NFS_DIAGNOSTIC_CODE(0x00727d30, nfs::world::RemoveWord_727d30);
NFS_BIND_CODE(0x00728410, nfs::world::ListEnd_728410);
NFS_DIAGNOSTIC_CODE(0x00728410, nfs::world::ListEnd_728410);
NFS_BIND_CODE(0x0072e450, nfs::world::ReleaseStreamedRecords);
NFS_DIAGNOSTIC_CODE(0x0072e450, nfs::world::ReleaseStreamedRecords);
NFS_BIND_CODE(0x00889d00, nfs::world::InitializeStreamedRecordRing);
NFS_DIAGNOSTIC_CODE(0x00889d00, nfs::world::InitializeStreamedRecordRing);
