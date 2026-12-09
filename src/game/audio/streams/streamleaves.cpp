#include "game/audio/device/sound_callback_registry.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/device/sound_device_settings.h"
#include "game/audio/speech/speech_cache_owner.h"
#include "game/memory/byte_memory.h"
#include "game/thread/system_mutex.h"
#include "core/hook.h"
#include "platform/win32/strmtrap.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio


// Plain leaves from the 0x004B0000-0x004B3200 block, twenty-four.
//
// Three unrelated families share the file because they share the address
// range MSVC gave them, not because they share a subject. The first is a
// handful of one-line stores and guarded forwards around the two objects at
// 0x009120C4 and 0x009120C8. The second is the object built at 0x009922C8 --
// its constructors, its comparators and the four thin wrappers over the
// sound library's entry points at 0x0081Bxxx-0x0081Dxxx. The third is the
// "STRM" family: ten accessors that each start by checking that the word the
// handle points at spells 0x4D525453 and give nothing back when it does not.
//
// Four of the bodies take their arguments in registers with no stack slot at
// all -- MSVC 7.1 handed them out itself, and the declarations say so with
// NFS_REGPARM3 and a placeholder for each register the body never reads.
// NFS_FASTCALL covers the one that takes ecx and edx and nothing else.

namespace nfs::memory {
void* NFS_THISCALL TakeChunks_465fd0(void* self, int count,
                                     void** last_out);
}  // namespace nfs::memory

namespace nfs::message {
unsigned* MAIEngineRev__GetKind(unsigned* out);
}  // namespace nfs::message

namespace nfs::memory {
void NFS_THISCALL Release_45f2e0(void* self, void* block);
}  // namespace nfs::memory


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

unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// The four bytes an STRM header starts with, in the order they lie in
// memory: 'S', 'T', 'R', 'M'.
const unsigned kStrmMagic = 0x4d525453u;

// Every accessor of the third family opens the same way: a handle that may be
// null points at a header whose first word must be the magic. Nothing else is
// read until both hold.
void* StrmHeader(void* handle) {
    if (handle == nullptr) {
        return nullptr;
    }
    void* const header = *static_cast<void**>(handle);
    if (*static_cast<unsigned*>(header) != kStrmMagic) {
        return nullptr;
    }
    return header;
}

// Still the game's. Signatures read off the call sites and the ret operands.

// 0x00465FD0 -- ret 0x08, the answer in eax.
int Append_465fd0(void* self, int count, int flags) {
    // The body is in src/game/memory/allocation/heapdebug.cpp, which reads the third slot as the place to
    // leave the last chunk rather than as flags. Same two stack words either
    // way; the call goes by name so it does not come back to us.
    return static_cast<int>(reinterpret_cast<unsigned>(
        memory::TakeChunks_465fd0(self, count,
                                   reinterpret_cast<void**>(flags))));
}

// 0x007EDB0E -- cdecl, two words on the stack, the second read as a byte.
int Notify_7edb0e(void* first, int second) {
    return ::nfs::CodeAt<int(void*, int)>(0x007edb0eu)(first, second);
}

// The sound library's own entry points, all cdecl, all cleaned by the caller.
int Enable_81b4ac(int channel) {
    return ::nfs::audio::SoundDeviceSettings::SetOutputMode(channel);
}



}  // namespace

// 0x004B0AF0. Two shapes in one: with the word at 0x008F86F8 clear it forgets
// the three words behind it and gives the mode straight back; with the word
// set it drives the library instead, mode 0 running the hook list between two
// channel calls and mode 1 taking channel 8. Every other mode does nothing at
// all, and all of them answer with the mode they were handed.
int NFS_STDCALL Select_4b0af0(int mode) {
    if (Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0) {
        Global<int>(NFS_ADDR(::nfs::audio::AudioGates().speechModuleEnabled)) = 0;
        Global<int>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled)) = 0;
        Global<int>(NFS_ADDR(::nfs::audio::AudioGates().streamedAudioMask)) = 0;
        return mode;
    }
    if (mode == 0) {
        Enable_81b4ac(1);
        SoundCallbackRegistry::Dispatch();
        Enable_81b4ac(0);
    } else if (mode == 1) {
        Enable_81b4ac(8);
    }
    return mode;
}

// 0x004B0B70. A jump table of four entries at 0x004B0B94 whose first two rows
// point at the same arm, so selectors 0 and 1 share an answer; the default
// arm and selector 3 share the other. The compare is unsigned, which is what
// sends every selector above three to the default.
int Constant_4b0b70(unsigned selector) {
    if (selector > 3u) {
        return 0x7fff;
    }
    if (selector == 2u) {
        return 0x5fb4;
    }
    if (selector == 3u) {
        return 0x7fff;
    }
    return 0x2ee0;
}

// 0x004B0CC0. No guard on this one -- the object at 0x009120C8 is taken as
// present and appended to with (1, 0).
int CallGlobal_4b0cc0() {
    return Append_465fd0(NFS_OBJ(bss_009120C8, .field_00), 1, 0);
}

// 0x004B0CD0. The same object, giving a block back. Both the object and the
// block have to be there; neither being there is not an error.
void ReleaseGlobal_4b0cd0(void* block) {
    void* const owner = NFS_OBJ(bss_009120C8, .field_00);
    if (owner == nullptr) {
        return;
    }
    if (block == nullptr) {
        return;
    }
    ::nfs::memory::Release_45f2e0(owner, block);
}

// 0x004B0D00. Count the slots of the array at this+0x24 that hold a pointer
// whose first word is not zero. The length comes from a byte in the record at
// this+0x1C, and the walk is a countdown, so a length of zero answers zero
// before the array is touched.
int NFS_THISCALL CountLive_4b0d00(void* self) {
    void* const record = At<void*>(self, 0x1c);
    int remaining = At<unsigned char>(record, 0x9);
    if (remaining <= 0) {
        return 0;
    }
    unsigned char* slot = Bytes(self, 0x24);
    int live = 0;
    do {
        void* const entry = *reinterpret_cast<void**>(slot);
        if (entry != nullptr && *static_cast<int*>(entry) != 0) {
            ++live;
        }
        slot += 4;
        --remaining;
    } while (remaining != 0);
    return live;
}

// 0x004B0D30. The object at 0x009120C4, appended to only while its two marks
// at +0x18 and +0x2C disagree; a full one answers zero without the call.
int CallGlobal_4b0d30() {
    void* const owner = NFS_OBJ(bss_009120C4);
    if (owner == nullptr) {
        return 0;
    }
    if (At<int>(owner, 0x18) == At<int>(owner, 0x2c)) {
        return 0;
    }
    return Append_465fd0(owner, 1, 0);
}

// 0x004B0D50. 0x004B0CD0 over the other object.
void ReleaseGlobal_4b0d50(void* block) {
    void* const owner = NFS_OBJ(bss_009120C4);
    if (owner == nullptr) {
        return;
    }
    if (block == nullptr) {
        return;
    }
    ::nfs::memory::Release_45f2e0(owner, block);
}

// 0x004B0E10. A comparator over one unsigned byte, and it is the SECOND
// operand that has to be the smaller for the answer to be one: sbb/neg turns
// the borrow of `cmp second, first` into 0 or 1, so the order sorts
// descending.
int Compare_4b0e10(void* first, void* second) {
    return At<unsigned char>(second, 0xe) < At<unsigned char>(first, 0xe) ? 1
                                                                          : 0;
}

// 0x004B0EE0. A message built from four words. The identifier is not a
// constant: the original opens four bytes of frame, hands their address to
// the cached hash of "MAIEngineRev" and copies what comes back into the first
// word. The 0x20 at +0x08 is the message's own size.
void* NFS_THISCALL MAIEngineRev_MAIEngineRev(void* self, int first, int second,
                                    int third, int fourth) {
    unsigned identifier;
    ::nfs::message::MAIEngineRev__GetKind(&identifier);
    At<unsigned>(self, 0x0) = identifier;
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<int>(self, 0x10) = first;
    At<int>(self, 0x14) = second;
    At<unsigned>(self, 0x8) = 0x20;
    At<int>(self, 0x18) = third;
    At<int>(self, 0x1c) = fourth;
    return self;
}

// 0x004B1C60. rep movsd with a byte tail into this+0x40, which is a forward
// copy of exactly count bytes. CopyBytes is ours and reaches the same bytes;
// it also handles an overlap the inlined form would smear, and the two part
// company only for a source that straddles this+0x40, which a caller handing
// over a payload does not do.
void NFS_THISCALL CopyInto_4b1c60(void* self, const void* source,
                                  unsigned count) {
    ::nfs::memory::Copy(Bytes(self, 0x40), source, count);
}

// 0x004B1C90. The same accessor called four times over, because the original
// inlined none of them. The object it hands back is appended to only when it
// exists and its two marks disagree; anything else answers with the word at
// 0x00911FBC.
int Call_4b1c90() {
    const auto* const cache = &::nfs::audio::SharedSpeechCache();
    if (SpeechCache::SamplePoolEntry(cache) == nullptr) {
        return Global<int>(NFS_AT(bss_00911FBC));
    }
    if (SpeechCache::SamplePoolEntry(cache) != nullptr) {
        void* const holder = SpeechCache::SamplePoolEntry(cache);
        if (At<int>(holder, 0x18) == At<int>(holder, 0x2c)) {
            return Global<int>(NFS_AT(bss_00911FBC));
        }
    }
    return Append_465fd0(SpeechCache::SamplePoolEntry(cache), 1, 0);
}

// 0x004B1CE0, and 0x004B1D00 byte for byte behind it. Give the block back to
// the current sample pool without checking the pool or the block.
void ReleaseFromGlobal_4b1ce0(void* block) {
    const auto* const cache = &::nfs::audio::SharedSpeechCache();
    ::nfs::memory::Release_45f2e0(SpeechCache::SamplePoolEntry(cache), block);
}

// 0x004B1D20. A three-key comparator whose answer is one byte wide -- two of
// the three arms leave the upper bytes of eax alone. The first key sorts the
// other way round from the two below it: the borrow of `cmp second, first`
// makes it descending, while the word at +0x10 and the half-word at +0x3C are
// both plain signed ascending compares.
bool Compare_4b1d20(void* first, void* second) {
    const unsigned char first_key = At<unsigned char>(first, 0x3b);
    const unsigned char second_key = At<unsigned char>(second, 0x3b);
    if (second_key != first_key) {
        return second_key < first_key;
    }
    const int first_word = At<int>(first, 0x10);
    const int second_word = At<int>(second, 0x10);
    if (first_word != second_word) {
        return first_word < second_word;
    }
    return At<short>(first, 0x3c) < At<short>(second, 0x3c);
}

// 0x004B1D80. Bump the byte at +0x3A and answer with what stood there: the
// caller at 0x00713FC2 stores al straight into its own frame.
unsigned char NFS_THISCALL Bump_4b1d80(void* self) {
    const unsigned char previous = At<unsigned char>(self, 0x3a);
    At<unsigned char>(self, 0x3a) = static_cast<unsigned char>(previous + 1);
    return previous;
}

// 0x004B1D90. Park an item in the array at this+0x1C. A slot of 0xFF means
// "next free", which is the byte at +0x3A and bumps it; any other slot is
// taken as given and the counter stays where it is. The item's own byte at
// +0x18 is raised either way, before the slot is even looked at.
void NFS_THISCALL StoreAt_4b1d90(void* self, void* item, unsigned char slot) {
    At<unsigned char>(item, 0x18) = 1;
    if (slot == 0xff) {
        const unsigned index = At<unsigned char>(self, 0x3a);
        At<void*>(self, 0x1c + index * 4) = item;
        ++At<unsigned char>(self, 0x3a);
        return;
    }
    At<void*>(self, 0x1c + slot * 4) = item;
}


// 0x004B24F0 and 0x004B2510. One call between the library's lock and its
// unlock, the constant being the whole difference between the two. The
// original leaves through the unlock as a tail jump, so the answer the caller
// sees is the unlock's own.
// 0x004B25A0. The STRM check with its handle in eax and its two answers on
// the stack; MSVC gave it no stack slot for the pointer at all. One means the
// handle was not an STRM handle, zero means both out-words were written --
// the handle into the second, the header into the first.
int NFS_REGPARM3 validatehandle(void* handle, int, int, void** header_out,
                                void** handle_out) {
    if (handle == nullptr) {
        return 1;
    }
    void* const header = *static_cast<void**>(handle);
    if (*static_cast<unsigned*>(header) != kStrmMagic) {
        return 1;
    }
    *handle_out = handle;
    *header_out = header;
    return 0;
}

// 0x004B25D0. Three registers in, nothing on the stack: the value in eax, the
// upper bound in edx, the lower in ecx. A lower bound above the upper is not
// an error, it is a range that wraps past zero, and then the answer is one
// outside [upper, lower) instead of inside [lower, upper).
int NFS_REGPARM3 InRange_4b25d0(unsigned value, unsigned upper,
                                unsigned lower) {
    if (lower > upper) {
        return (value >= lower || value < upper) ? 1 : 0;
    }
    return (value >= lower && value < upper) ? 1 : 0;
}

// 0x004B2700. The table at this+0x20, whose stride is 0x128 and whose length
// is the word at +0x24. Only the low byte of the key indexes it, but the
// whole key has to match the entry's first word, and an entry whose second
// word is zero counts as absent -- neg/sbb/and is the branchless way the
// original says so.
void* NFS_FASTCALL Lookup_4b2700(void* self, unsigned key) {
    const int index = static_cast<int>(key & 0xffu);
    if (index >= At<int>(self, 0x24)) {
        return nullptr;
    }
    unsigned char* const entry =
        static_cast<unsigned char*>(At<void*>(self, 0x20)) + index * 0x128;
    if (key != *reinterpret_cast<unsigned*>(entry)) {
        return nullptr;
    }
    return *reinterpret_cast<unsigned*>(entry + 4) != 0 ? entry : nullptr;
}

// 0x004B2730. Unlink a node from the list the object holds by three heads --
// first at +0x68, cursor at +0x6C, last at +0x70 -- and put it on the free
// chain at +0x74. The node arrives in eax and the object in ecx, with nothing
// on the stack and nothing in edx, which is why the middle argument is a
// placeholder. The cursor is the odd one out: it steps forward if it can and
// backward only when there is nothing ahead.
void NFS_REGPARM3 Unlink_4b2730(void* node, int, void* self) {
    if (node == At<void*>(self, 0x68)) {
        At<void*>(self, 0x68) = At<void*>(node, 0xc);
    } else {
        At<void*>(At<void*>(node, 0x8), 0xc) = At<void*>(node, 0xc);
    }
    if (node == At<void*>(self, 0x70)) {
        At<void*>(self, 0x70) = At<void*>(node, 0x8);
    } else {
        At<void*>(At<void*>(node, 0xc), 0x8) = At<void*>(node, 0x8);
    }
    if (node == At<void*>(self, 0x6c)) {
        void* next = At<void*>(node, 0xc);
        if (next == nullptr) {
            next = At<void*>(node, 0x8);
        }
        At<void*>(self, 0x6c) = next;
    }
    At<int>(node, 0x4) = 0;
    At<void*>(node, 0xc) = At<void*>(self, 0x74);
    At<void*>(self, 0x74) = node;
}

// 0x004B2790. Walk the table of {mask, want, answer} triples at this+0x28,
// whose length is the word at +0x2C, and give back the answer of the first
// triple whose mask leaves the probe equal to its want. The probe arrives as
// a pointer in eax and is read once; the object arrives in ecx. -2 stands for
// no match, and it is also what an empty table gives.
int NFS_REGPARM3 filterchunk(void* probe, int, void* self) {
    const int count = At<int>(self, 0x2c);
    const unsigned bits = *static_cast<unsigned*>(probe);
    if (count <= 0) {
        return -2;
    }
    unsigned char* entry = static_cast<unsigned char*>(At<void*>(self, 0x28));
    int index = 0;
    do {
        if ((*reinterpret_cast<unsigned*>(entry) & bits) ==
            *reinterpret_cast<unsigned*>(entry + 4)) {
            return *reinterpret_cast<int*>(entry + 8);
        }
        ++index;
        entry += 0xc;
    } while (index < count);
    return -2;
}

// 0x004B2B70. Address arithmetic and nothing else: a record of 0x128 bytes, a
// block of sixteen bytes inside it that starts 0x1D blocks in, and a triple
// of words inside that.
int Offset_4b2b70(int record, int triple, int block) {
    return record * 0x128 + ((block + 0x1d) << 4) + triple * 12;
}

// 0x004B2DA0. Write one {first, second, third} triple into the array at the
// header's +0x28, the index counting from one. Four things can stop it, and
// the third is the subtle one: when the index is exactly the count at +0x2C
// -- the flags of that very compare are still standing -- the triple is taken
// only if its first two words are both zero (`or ecx,esi; jne` at 0x004B2DD2
// refuses the rest), while any other index takes it whatever they hold.
// The third word has to be positive, -1 or -2, must not exceed the count at
// +0x34, and the word at +0x44 must be clear.
void StoreEntry_4b2da0(void* handle, int index, int first, int second,
                       int third) {
    if (handle == nullptr) {
        return;
    }
    void* const header = *static_cast<void**>(handle);
    if (*static_cast<unsigned*>(header) != kStrmMagic) {
        return;
    }
    if (index < 1) {
        return;
    }
    const int count = At<int>(header, 0x2c);
    if (index > count) {
        return;
    }
    if (index == count && (first | second) != 0) {
        return;
    }
    if (third < 1 && third != -1 && third != -2) {
        return;
    }
    if (third > At<int>(header, 0x34)) {
        return;
    }
    if (At<int>(header, 0x44) != 0) {
        return;
    }
    unsigned char* const slot =
        static_cast<unsigned char*>(At<void*>(header, 0x28)) + index * 12 - 12;
    *reinterpret_cast<int*>(slot) = first;
    *reinterpret_cast<int*>(slot + 4) = second;
    *reinterpret_cast<int*>(slot + 8) = third;
}

// 0x004B2E10. Two words into the header at +0x48 and +0x4C.
void StorePair_4b2e10(void* handle, int first, int second) {
    void* const header = StrmHeader(handle);
    if (header == nullptr) {
        return;
    }
    At<int>(header, 0x48) = first;
    At<int>(header, 0x4c) = second;
}

// 0x004B2E40. Record the word at +0x54 and, when it is not zero and the
// header is in state 1, hand two of the header's own words on to 0x007EDB0E.
// The original does that by rewriting its own two argument slots and jumping,
// which is a tail call with substituted arguments; the answer is dropped
// either way -- its one caller adds eight to the stack and returns without
// looking at eax.
void StoreThenNotify_4b2e40(void* handle, int value) {
    void* const header = StrmHeader(handle);
    if (header == nullptr) {
        return;
    }
    At<int>(header, 0x54) = value;
    if (value == 0) {
        return;
    }
    if (At<int>(header, 0x44) != 1) {
        return;
    }
    Notify_7edb0e(At<void*>(header, 0x184), At<int>(header, 0x4c));
}

// 0x004B2E80. The sixteen-byte record at the header's +0x30, the index
// counting from one and bounded by the count at +0x34.
void* EntryAt_4b2e80(void* handle, int index) {
    void* const header = StrmHeader(handle);
    if (header == nullptr) {
        return nullptr;
    }
    if (index < 1) {
        return nullptr;
    }
    if (index > At<int>(header, 0x34)) {
        return nullptr;
    }
    return static_cast<unsigned char*>(At<void*>(header, 0x30)) + index * 0x10 -
           0x10;
}

// 0x004B2EB0. The word behind the handle, not behind the header: the original
// keeps the handle in eax across the check and reads eax+4 from it.
unsigned Get_4b2eb0(void* handle) {
    if (StrmHeader(handle) == nullptr) {
        return 0;
    }
    return At<unsigned>(handle, 0x4);
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x004B3030. Take the block the cursor at +0x0C stands on and walk the
// cursor to the next block of the same group.
//
// The size lives in the low three bytes of the block's second word and is
// masked back into place before anything else happens; the group is the top
// byte, and the wanted group is the handle's own word at +0x04 shifted into
// that byte. Only the subtraction from the remaining count at +0x08 is done
// under the header's lock -- the walk that follows is not. A block whose
// first word is all ones is not a block but a wrap, and the walk carries on
// from the header's +0x3C instead. The answer is the block that was taken,
// which is read back from the frame slot the original parks it in.
void* Advance_4b3030(void* handle) {
    if (handle == nullptr) {
        return nullptr;
    }
    // Off unless nfsmw_decomp.cfg says `strmtrap`: reads and logs, and the
    // body carries on as before either way.
    const bool trap = ::nfs::StreamTrapOn();
    if (trap) {
        ::nfs::CheckAdvanceEntry(handle, __builtin_return_address(0));
    }
    unsigned char* const header =
        static_cast<unsigned char*>(*reinterpret_cast<void**>(handle));
    if (*reinterpret_cast<unsigned*>(header) != kStrmMagic) {
        return nullptr;
    }
    if (At<int>(handle, 0x8) == 0) {
        return nullptr;
    }
    unsigned char* const block =
        static_cast<unsigned char*>(At<void*>(handle, 0xc));
    const unsigned size = *reinterpret_cast<unsigned*>(block + 4) & 0xffffffu;
    *reinterpret_cast<unsigned*>(block + 4) = size;

    void* const lock = header + 4;
    ::nfs::thread::SystemMutex::Lock(lock);
    const int remaining = At<int>(handle, 0x8) - static_cast<int>(size);
    At<int>(handle, 0x8) = remaining;
    ::nfs::thread::SystemMutex::Unlock(lock);

    if (remaining > 0) {
        const unsigned wanted =
            static_cast<unsigned>(At<int>(handle, 0x4)) << 24;
        unsigned char* cursor = block + size;
        unsigned word = *reinterpret_cast<unsigned*>(cursor + 4);
        while ((word & 0xff000000u) != wanted) {
            if (*reinterpret_cast<int*>(cursor) == -1) {
                cursor = static_cast<unsigned char*>(
                    *reinterpret_cast<void**>(header + 0x3c));
            } else {
                cursor += word & 0xffffffu;
            }
            if (trap && (cursor < header ||
                         cursor >= At<unsigned char*>(header, 0x40))) {
                ::nfs::ReportWalkOutside(handle, cursor,
                                         __builtin_return_address(0));
            }
            word = *reinterpret_cast<unsigned*>(cursor + 4);
        }
        if (trap) {
            ::nfs::NoteCursorStored(handle, cursor);
        }
        At<void*>(handle, 0xc) = cursor;
    }
    return block;
}

// 0x004B30E0. The word at the handle's +0x08, the header only vouching for
// it.
unsigned Get_4b30e0(void* handle) {
    if (StrmHeader(handle) == nullptr) {
        return 0;
    }
    return At<unsigned>(handle, 0x8);
}

// 0x004B3100. The word at the header's +0x44.
unsigned Get_4b3100(void* handle) {
    void* const header = StrmHeader(handle);
    if (header == nullptr) {
        return 0;
    }
    return At<unsigned>(header, 0x44);
}

// 0x004B3120. True only when the header's +0x44 and the handle's +0x08 are
// both zero. The answer is one byte wide -- the null arm clears al alone.
bool Test_4b3120(void* handle) {
    void* const header = StrmHeader(handle);
    if (header == nullptr) {
        return false;
    }
    if (At<int>(header, 0x44) != 0) {
        return false;
    }
    if (At<int>(handle, 0x8) != 0) {
        return false;
    }
    return true;
}

// 0x004B3150. The distance between the header's +0x40 and +0x38.
int Span_4b3150(void* handle) {
    void* const header = StrmHeader(handle);
    if (header == nullptr) {
        return 0;
    }
    return At<int>(header, 0x40) - At<int>(header, 0x38);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004b0af0, nfs::audio::Select_4b0af0);
NFS_DIAGNOSTIC_CODE(0x004b0af0, nfs::audio::Select_4b0af0);
NFS_BIND_CODE(0x004b0b70, nfs::audio::Constant_4b0b70);
NFS_DIAGNOSTIC_CODE(0x004b0b70, nfs::audio::Constant_4b0b70);
NFS_BIND_CODE(0x004b0cc0, nfs::audio::CallGlobal_4b0cc0);
NFS_DIAGNOSTIC_CODE(0x004b0cc0, nfs::audio::CallGlobal_4b0cc0);
NFS_BIND_CODE(0x004b0cd0, nfs::audio::ReleaseGlobal_4b0cd0);
NFS_DIAGNOSTIC_CODE(0x004b0cd0, nfs::audio::ReleaseGlobal_4b0cd0);
NFS_BIND_CODE(0x004b0d00, nfs::audio::CountLive_4b0d00);
NFS_DIAGNOSTIC_CODE(0x004b0d00, nfs::audio::CountLive_4b0d00);
NFS_BIND_CODE(0x004b0d30, nfs::audio::CallGlobal_4b0d30);
NFS_DIAGNOSTIC_CODE(0x004b0d30, nfs::audio::CallGlobal_4b0d30);
NFS_BIND_CODE(0x004b0d50, nfs::audio::ReleaseGlobal_4b0d50);
NFS_DIAGNOSTIC_CODE(0x004b0d50, nfs::audio::ReleaseGlobal_4b0d50);
NFS_BIND_CODE(0x004b0e10, nfs::audio::Compare_4b0e10);
NFS_DIAGNOSTIC_CODE(0x004b0e10, nfs::audio::Compare_4b0e10);
NFS_BIND_CODE(0x004b0ee0, nfs::audio::MAIEngineRev_MAIEngineRev);
NFS_DIAGNOSTIC_CODE(0x004b0ee0, nfs::audio::MAIEngineRev_MAIEngineRev);
NFS_BIND_CODE(0x004b1c60, nfs::audio::CopyInto_4b1c60);
NFS_DIAGNOSTIC_CODE(0x004b1c60, nfs::audio::CopyInto_4b1c60);
NFS_BIND_CODE(0x004b1c90, nfs::audio::Call_4b1c90);
NFS_DIAGNOSTIC_CODE(0x004b1c90, nfs::audio::Call_4b1c90);
NFS_BIND_CODE(0x004b1ce0, nfs::audio::ReleaseFromGlobal_4b1ce0);
NFS_DIAGNOSTIC_CODE(0x004b1ce0, nfs::audio::ReleaseFromGlobal_4b1ce0);
NFS_BIND_CODE(0x004b1d00, nfs::audio::ReleaseFromGlobal_4b1ce0);
NFS_DIAGNOSTIC_CODE(0x004b1d00, nfs::audio::ReleaseFromGlobal_4b1ce0);
NFS_BIND_CODE(0x004b1d20, nfs::audio::Compare_4b1d20);
NFS_DIAGNOSTIC_CODE(0x004b1d20, nfs::audio::Compare_4b1d20);
NFS_BIND_CODE(0x004b1d80, nfs::audio::Bump_4b1d80);
NFS_DIAGNOSTIC_CODE(0x004b1d80, nfs::audio::Bump_4b1d80);
NFS_BIND_CODE(0x004b1d90, nfs::audio::StoreAt_4b1d90);
NFS_DIAGNOSTIC_CODE(0x004b1d90, nfs::audio::StoreAt_4b1d90);
NFS_BIND_CODE(0x004b25a0, nfs::audio::validatehandle);
NFS_DIAGNOSTIC_CODE(0x004b25a0, nfs::audio::validatehandle);
NFS_BIND_CODE(0x004b25d0, nfs::audio::InRange_4b25d0);
NFS_DIAGNOSTIC_CODE(0x004b25d0, nfs::audio::InRange_4b25d0);
NFS_BIND_CODE(0x004b2700, nfs::audio::Lookup_4b2700);
NFS_DIAGNOSTIC_CODE(0x004b2700, nfs::audio::Lookup_4b2700);
NFS_BIND_CODE(0x004b2730, nfs::audio::Unlink_4b2730);
NFS_DIAGNOSTIC_CODE(0x004b2730, nfs::audio::Unlink_4b2730);
NFS_BIND_CODE(0x004b2790, nfs::audio::filterchunk);
NFS_DIAGNOSTIC_CODE(0x004b2790, nfs::audio::filterchunk);
NFS_BIND_CODE(0x004b2b70, nfs::audio::Offset_4b2b70);
NFS_DIAGNOSTIC_CODE(0x004b2b70, nfs::audio::Offset_4b2b70);
NFS_BIND_CODE(0x004b2da0, nfs::audio::StoreEntry_4b2da0);
NFS_DIAGNOSTIC_CODE(0x004b2da0, nfs::audio::StoreEntry_4b2da0);
NFS_BIND_CODE(0x004b2e10, nfs::audio::StorePair_4b2e10);
NFS_DIAGNOSTIC_CODE(0x004b2e10, nfs::audio::StorePair_4b2e10);
NFS_BIND_CODE(0x004b2e40, nfs::audio::StoreThenNotify_4b2e40);
NFS_DIAGNOSTIC_CODE(0x004b2e40, nfs::audio::StoreThenNotify_4b2e40);
NFS_BIND_CODE(0x004b2e80, nfs::audio::EntryAt_4b2e80);
NFS_DIAGNOSTIC_CODE(0x004b2e80, nfs::audio::EntryAt_4b2e80);
NFS_BIND_CODE(0x004b2eb0, nfs::audio::Get_4b2eb0);
NFS_DIAGNOSTIC_CODE(0x004b2eb0, nfs::audio::Get_4b2eb0);
NFS_BIND_CODE(0x004b3030, nfs::audio::Advance_4b3030);
NFS_DIAGNOSTIC_CODE(0x004b3030, nfs::audio::Advance_4b3030);
NFS_BIND_CODE(0x004b30e0, nfs::audio::Get_4b30e0);
NFS_DIAGNOSTIC_CODE(0x004b30e0, nfs::audio::Get_4b30e0);
NFS_BIND_CODE(0x004b3100, nfs::audio::Get_4b3100);
NFS_DIAGNOSTIC_CODE(0x004b3100, nfs::audio::Get_4b3100);
NFS_BIND_CODE(0x004b3120, nfs::audio::Test_4b3120);
NFS_DIAGNOSTIC_CODE(0x004b3120, nfs::audio::Test_4b3120);
NFS_BIND_CODE(0x004b3150, nfs::audio::Span_4b3150);
NFS_DIAGNOSTIC_CODE(0x004b3150, nfs::audio::Span_4b3150);

// Three neighbours of this run live elsewhere: 0x004B12B0, which opens an
// SEH frame (push 0xFFFFFFFF / push 0x0086B40A / fs:0x0), in audio/fire.cpp;
// 0x004B2650, which takes its object in edi (both call sites, 0x004B2ED0 and
// 0x004B2F80, load it before the call), in audio/requestqueue2.cpp; and
// 0x004B26B0, with esi the node being linked and edi the list that takes it,
// in audio/requestqueue.cpp.
