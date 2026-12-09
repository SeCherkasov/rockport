#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/device/audio_settings_page_storage.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/voices/voice_description_table.h"
#include "game/audio/device/sound_callback_registry.h"
#include "game/audio/nodes/audio_node_list.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/streams/stream_callback_registry.h"
#include "game/audio/streams/voice_stream_service.h"
#include "game/audio/voices/stream_voice_pool.h"
#include "game/thread/cooperative_timers.h"
#include "game/runtime/library_shutdown_registry.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int Unlink_822454(void* record);
}  // namespace nfs::audio
namespace nfs::file {
}  // namespace nfs::file



// Declared here because the definitions live in a sibling file of the
// same wave; the original calls these by address, and hooking them
// would send an OriginalAt call back to us.
namespace nfs::audio {
int Emit_81f294(void* self, int index);
}  // namespace nfs::audio

// 0x00819000..0x00826000 восстановлено в audio/movevoicetoidle.cpp. Оригинал
// зовёт
// эти адреса по месту, и OriginalAt по подменённому адресу ушёл бы не в
// оригинал, а обратно к нам -- см. правило 3 и `make abi`.
namespace nfs::sweep16 {
void BroadcastLevel_82235b(int index);
}  // namespace nfs::sweep16

// A slice of the audio middleware that sits above 0x00819000.
//
// Most of it is the property layer of one device object: a caller asks for a
// field, the library reads the whole 0xCC-byte settings block out of the
// driver with 0x0081E639, changes one field in it and pushes it back with
// 0x0081E6AE. The same block is read by the getters and never kept anywhere,
// which is why every one of these functions carries its own copy on the
// stack. Around that layer sit the small pieces the property functions lean
// on: the initialised flag at 0x009C2188, the callback table at 0x009C21AC
// with its signed-byte count at 0x009C218B, and the handle table reached
// through 0x0081C131.
//
// Error numbers are the library's own and are all negative: -5 for an
// argument that has to be zero and is not, -8 for a handle that resolves to
// nothing, -10 for a call made before the library came up.
//
// Two of the things this file reaches are ours already and are called by
// name; the declarations are the definitions' copied word for word so that a
// signature drifting apart is a build error rather than a wrong call.
// Everything else is still the game's and is reached by address.


namespace nfs::audio {
unsigned TableWord_81c131(int index);
int ValidateHandle_81f7cb(int handle);
}  // namespace nfs::audio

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

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The original rounds with fistp, so the current rounding mode decides. A
// cast would truncate instead, which is a different answer on every half.
inline int RoundToInt(float value) {
    int result;
    __asm__ volatile("fistpl %0" : "=m"(result) : "t"(value) : "st");
    return result;
}

// True once the library has come up. Everything that talks to the driver
// tests it first and answers -10 while it is clear.
inline bool LibraryUp() {
    return Global<uint8_t>(NFS_ADDR(::nfs::audio::AudioCallbackState().library.ready)) != 0;
}

}  // namespace

// ------------------------------------------------------------- counters ----

// 0x0081AB00. A counter that is raised and handed back, and that starts over
// at one rather than wrapping into the negatives: the jns is on the result of
// the increment, so only the step that turns the sign bit on resets it.
int BumpCounter_81ab00() {
    int& counter = Global<int>(NFS_AT(bss_009C1AB4));
    const int raised = counter + 1;
    counter = raised;
    if (raised < 0) {
        counter = 1;
    }
    return counter;
}

// ------------------------------------------------------- device queries ----

// 0x0081B1CE. The guard in front of 0x0081F9FB, whose two arguments pass
// straight through -- in the original as a tail jump, which is why nothing is
// popped between them.
int OpenDevice_81b1ce(void* first, int second) {
    if (!LibraryUp()) {
        return -10;
    }
    return ::nfs::CodeAt<int(void*, int)>(0x0081f9fbu)(first, second);
}

// 0x0081B1E7. The driver's error number to the library's own. Everything the
// table does not name comes back as -6, and the two arms that would answer -6
// and -2 twice are the same arms reached from either side of the -9 split.
int MapError_81b1e7(int code) {
    if (code > -9) {
        if (code == -8) {
            return -10;
        }
        if (code == -7) {
            return -11;
        }
        if (code == -6) {
            return -2;
        }
        if (code == 0) {
            return 0;
        }
        return -6;
    }
    if (code == -9) {
        return -2;
    }
    if (code == -19) {
        return -1;
    }
    if (code == -18) {
        return -7;
    }
    if (code == -15) {
        return -8;
    }
    if (code == -14) {
        return -4;
    }
    if (code == -10) {
        return -9;
    }
    return -6;
}

// 0x0081C3B6. How many of the handle slots at 0x009C1B68 are taken. The
// length is the unsigned byte at 0x009C205E, the same one 0x0081C131 bounds
// its index against.
int CountLiveHandles_81c3b6() {
    void** const slots = ::nfs::OpaqueAt<void*>(NFS_AT(bss_009C1B68));
    const int length = Global<uint8_t>(NFS_ADDR(AudioSettingsState().page.format.streamSlotLimit));
    int taken = 0;
    for (int index = 0; index < length; ++index) {
        if (slots[index] != nullptr) {
            ++taken;
        }
    }
    return taken;
}

// ------------------------------------------------------------ flag reads ----

// 0x0081B92F. Whether the library came up, as one or zero rather than as the
// byte itself: the compare is against one, not against zero.
int LibraryUp_81b92f() {
    return Global<uint8_t>(NFS_ADDR(::nfs::audio::AudioCallbackState().library.ready)) == 1 ? 1 : 0;
}

// 0x0081D51C. The byte at 0x009C1BF3 inverted, once the library is up.
int FlagClear_81d51c() {
    if (!LibraryUp()) {
        return -10;
    }
    return NFS_OBJ(bss_009C1BF3) == 0 ? 1 : 0;
}

// 0x0081B94B. Two globals written together, both reachable through the
// getter that follows the original.
int StorePair_81b94b(int reserved, unsigned first, unsigned second) {
    if (reserved != 0) {
        return -5;
    }
    Global<unsigned>(NFS_AT(bss_009C1B50)) = first;
    NFS_OBJ(bss_009C1AF8) = second;
    return 0;
}

// ------------------------------------------------------------ arithmetic ----

// 0x0081C0CF. The byte count of one buffer's worth of samples, from the four
// bytes of a format record: a word of frames at +0, a channel count at +2 and
// a format code at +3. Every code but two scales the frame count by a fixed
// eighth-fraction; 0x10 and 0x17 ignore the frame count altogether and answer
// eight bytes per channel. An unknown code multiplies by zero, which is the
// fall-through the original relies on rather than a branch of its own.
int FrameBytes_81c0cf(const void* format) {
    const unsigned char* const bytes =
        static_cast<const unsigned char*>(format);
    const unsigned channels = bytes[2];
    const unsigned frames = *reinterpret_cast<const unsigned short*>(bytes);
    const unsigned char code = bytes[3];

    unsigned scale = 0u;
    if (code == 0x0a) {
        scale = 0x88u;
    } else if (code == 0x04) {
        scale = 0x33u;
    } else if (code == 0x16) {
        scale = 0x66u;
    } else if (code == 0x09) {
        scale = 0x100u;
    } else if (code == 0x08) {
        scale = 0x200u;
    } else if (code == 0x10 || code == 0x17) {
        return static_cast<int>(channels) << 3;
    }
    return static_cast<int>(frames * channels * scale) >> 8;
}

// 0x0081C620. Eight bytes the other way round. The last byte read is the one
// the first store overwrote when the two buffers are the same object, so the
// reads and the stores have to stay interleaved in the order they stand.
void ReverseEight_81c620(void* destination, const void* source) {
    unsigned char* const out = static_cast<unsigned char*>(destination);
    const unsigned char* const in =
        static_cast<const unsigned char*>(source);
    out[0] = in[7];
    out[1] = in[6];
    out[2] = in[5];
    out[3] = in[4];
    out[4] = in[3];
    out[5] = in[2];
    out[6] = in[1];
    out[7] = in[0];
}

// 0x0081D535. Where one voice's block sits: a base handed out by 0x0081DAFD
// plus a fixed stride into the table whose length lives at 0x0090BD18.
unsigned VoiceBlock_81d535(int voice, int which) {
    const unsigned base =
        ::nfs::audio::StreamCallbackRegistry::StorageBytes(which);
    const unsigned offset =
        (Global<unsigned>(NFS_ADDR(AudioVoiceLaneState().channelCount)) + static_cast<unsigned>(voice) * 10u) *
            4u +
        0x214u;
    return base + offset;
}

// 0x0081D55B. The two blocks that belong to one voice added together. The
// arguments the first call was given are left in place and become the last
// two of the second call, which is why the original pops nothing between
// them.
unsigned VoicePair_81d55b(int voice, int which) {
    const unsigned first = VoiceBlock_81d535(voice, which);
    const unsigned second =
        CodeAt<unsigned(int, int, int, int, int)>(0x00862b2fu)(
            voice + 2, 1, 1, voice, which);
    return second + first;
}

// -------------------------------------------------------- voice queries ----

// 0x0081C345. Whether the stream behind a voice has fallen far enough behind
// to be given up on. The elapsed time is held to 0x3D0900 before being scaled
// by a thousand, so the multiply stays inside thirty-two bits; the division
// and the comparison against the deadline at +0x20 are both unsigned. A
// deadline that is already negative answers one without asking the driver at
// all, and every path that decides nothing is wrong clears it.
int StreamStalled_81c345(void* voice) {
    unsigned char* const stream = At<unsigned char*>(voice, 0x138);
    if (stream == nullptr) {
        return 0;
    }
    if (At<int>(stream, 0x10) == 0) {
        return 0;
    }
    const int deadline = At<int>(stream, 0x20);
    if (deadline < 0) {
        return 1;
    }
    if (deadline == 0) {
        return 0;
    }

    unsigned elapsed =
        CodeAt<unsigned(void*)>(0x00862b9bu)(At<void*>(voice, 0));
    if (elapsed > 0x3d0900u) {
        elapsed = 0x3d0900u;
    }
    const unsigned scaled = elapsed * 0x3e8u / At<unsigned>(stream, 0x10);
    if (scaled < At<unsigned>(stream, 0x20)) {
        if (CodeAt<int(void*)>(0x00862ba4u)(At<void*>(voice, 0)) != 2) {
            if (At<int>(voice, 0x134) > 0) {
                return 1;
            }
            if (CodeAt<int(void*)>(0x00862ba4u)(At<void*>(voice, 0)) != 0) {
                return 1;
            }
        }
    }
    At<int>(stream, 0x20) = 0;
    return 0;
}

// 0x0081CB91. The state of one voice: a kind in the first word of the answer
// and three positions after it, all in milliseconds.
//
// The rate the positions are scaled by comes from a different field of the
// handle depending on whether the record is the handle's own -- +0x14 when it
// is, +0x18 when it is not -- and the three sample counts are unsigned, which
// is what the sign test and the added 2^32 in front of each fild are for.
//
// The scale is kept twice: the first position is multiplied by the extended
// value still on the stack, the other two by the float it was rounded to on
// the way to memory. That is a rounding step apart, so the two are spelled
// apart here as well.
int VoiceState_81cb91(int handle, int* state) {
    state[0] = 0;
    state[1] = 0;
    state[2] = 0;
    state[3] = 0;
    if (!LibraryUp()) {
        return -10;
    }
    if (handle < 0) {
        return -8;
    }
    void* const entry = reinterpret_cast<void*>(
        ::nfs::audio::TableWord_81c131(handle & 0xff));
    if (entry == nullptr) {
        return -8;
    }
    void* const record = ::nfs::audio::StreamVoicePool::Find(handle);
    if (record == nullptr) {
        state[0] = 3;
        return 0;
    }
    if (At<unsigned char>(record, 0x24) == 0) {
        state[0] = 0;
        return 0;
    }

    int rate;
    if (At<void*>(entry, 0x120) == record) {
        state[0] = 2;
        rate = At<unsigned short>(entry, 0x14);
    } else {
        state[0] = 1;
        rate = At<unsigned short>(entry, 0x18);
    }

    const long double exact =
        static_cast<long double>(Constant(NFS_AT_INT(sharedMillisecondsPerSecond))) /
        static_cast<long double>(rate);
    const float scale = static_cast<float>(exact);

    const unsigned played = At<unsigned>(record, 0x14);
    const unsigned total = At<unsigned>(record, 0x18);
    const unsigned pending = At<unsigned>(record, 0x1c);

    state[1] =
        RoundToInt(static_cast<float>(static_cast<long double>(played) * exact));
    state[2] = RoundToInt(static_cast<float>(
        static_cast<long double>(total - played) * scale));
    state[3] = RoundToInt(
        static_cast<float>(static_cast<long double>(pending) * scale));
    return 0;
}

// 0x0081CB57. Five arguments through to 0x0081C930, which wants seven.
int Play_81cb57(int first, int second, int third, int fourth, int fifth) {
    return VoiceStreamService::Open(reinterpret_cast<const signed char*>(first),
        second, third, reinterpret_cast<void*>(fourth), fifth, nullptr, 0);
}

// 0x0081CFCC. One of a voice's per-channel values written, and then handed on
// to every voice chained behind this one.
//
// The value arrives as an integer and is stored as a fraction of 127. The
// chain is the word list at +4 of the handle's record inside the table at
// 0x009C21F4, whose entries are 0x90 bytes; each word there names another
// record whose own value array lives at +0x64. The list is walked two bytes
// at a time and its length is the byte at +0x16 of the handle, re-read on
// every step.
int SetChannelValue_81cfcc(int handle, int channel, int value) {
    if (!LibraryUp()) {
        return -10;
    }
    void* const entry =
        reinterpret_cast<void*>(::nfs::audio::TableWord_81c131(handle));
    if (entry == nullptr) {
        return -8;
    }
    At<float*>(entry, 0x104)[channel] =
        static_cast<float>(value) * Constant(NFS_AT_INT(earlySharedFloatOneOver127));

    const int slot = ::nfs::audio::ValidateHandle_81f7cb(At<int>(entry, 0x4));
    if (slot < 0) {
        return 0;
    }
    if (At<unsigned char>(entry, 0x16) != 0) {
        unsigned offset = static_cast<unsigned>(slot) * 0x90u + 4u;
        int done = 0;
        do {
            unsigned char* const table = Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable()));
            const int target = *reinterpret_cast<short*>(table + offset);
            const float* const source = At<float*>(entry, 0x104);
            float* const destination = *reinterpret_cast<float**>(
                table + static_cast<unsigned>(target) * 0x90u + 0x64u);
            ++done;
            offset += 2u;
            destination[channel] = source[channel];
        } while (done < static_cast<int>(At<unsigned char>(entry, 0x16)));
    }
    ::nfs::audio::VoiceDescriptionTable::SetGroupSlotLevel(At<int>(entry, 0x4), channel,
                                                 value);
    return 0;
}

// 0x0081BE9F. Six blocks of 0x24 bytes starting 0x148 into the object, each
// unlinked from the list at 0x009C1B5C unless the float at its +0x14 is zero.
// The comparison is unordered-aware and a NaN unlinks, which is what the
// parity test on the status word says.
void UnlinkAll_81be9f(void* self) {
    unsigned char* block = static_cast<unsigned char*>(self) + 0x148;
    void* const list = ::nfs::OpaqueAt<void>(NFS_AT(bss_009C1B5C));
    for (int left = 6; left != 0; --left) {
        if (At<float>(block, 0x14) != Constant(NFS_AT_INT(sharedFloatZero))) {
            ::nfs::audio::AudioNodeList::Unlink(list, block);
        }
        block += 0x24;
    }
}

// ---------------------------------------------------------- object state ----

// ------------------------------------------------------------ one-time up ----

// 0x0081D73E. The profiling slot for this subsystem, claimed once, and the
// registrar asked to hold onto 0x00822356 every time. The two addresses in
// the middle are code: 0x0081D738 is the five-byte relay the slot is named
// for and 0x0081D73D the bare ret beside it, which is what the hook at
// 0x009C20E0 gets when nothing else has claimed it.
int Register_81d73e() {
    const bool claimed = Global<int>(NFS_AT(bss_009C1C3C)) != 0;
    Global<unsigned>(NFS_ADDR(AudioSettingsState().page.extension.callbackWord)) = CodeAddress(0x0081d73du);
    if (!claimed) {
        ::nfs::thread::CooperativeTimers::Register(&SoundCallbackRegistry::Pump, 0, 1u, 0u);
        Global<int>(NFS_AT(bss_009C1C3C)) = 1;
    }
    ::nfs::runtime::LibraryShutdownRegistry::Register(
        CodeAddress<::nfs::runtime::LibraryShutdownRegistry::Callback*>(0x00822356u));
    return 0;
}

// 0x0081D785. The pair of lock thunks installed, and only if the first of
// them is not already there. 0x0081BCCB calls through 0x0090BCE8 and
// 0x0081BCD9 jumps through 0x0090BCEC, so this is what those two end up in.
int InstallLock_81d785() {
    if (Global<unsigned>(NFS_ADDR(AudioVoiceLaneState().enterHook)) != reinterpret_cast<unsigned>(&AudioLibraryMutex::RegistryEnter)) {
        Global<unsigned>(NFS_ADDR(AudioVoiceLaneState().enterHook)) = reinterpret_cast<unsigned>(&AudioLibraryMutex::RegistryEnter);
        Global<unsigned>(NFS_ADDR(AudioVoiceLaneState().leaveHook)) = CodeAddress(0x0081d780u);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// Bodies for addresses this module already reaches by address from elsewhere.
//
// Every one of the twelve below is either the target of an OriginalAt in src/
// or the Target parameter of a shape template that resolves to one, so none
// of them may be replaced: the call would come back to us instead of reaching
// the original. They are written out so that the call sites can be turned
// into calls by name later, in one place, when nothing is moving.
// ---------------------------------------------------------------------------

// 0x0081B190. The current speaker count, or the sign that one of two flags is
// standing in the way. A zero byte at 0x009C1AC0 answers one rather than
// zero; anything else is sign-extended.
int SpeakerCount_81b190() {
    if (!LibraryUp()) {
        return -10;
    }
    if (NFS_OBJ(bss_009C1BF3) != 0) {
        return 0;
    }
    const signed char count = Global<signed char>(NFS_AT(bss_009C1AC0));
    if (count == 0) {
        return 1;
    }
    return count;
}

// 0x0081B93C. The library shut down and the first of the pair 0x0081B94B
// writes cleared behind it. Whatever 0x0081E6EB answers is dropped.
int Shutdown_81b93c() {
    ::nfs::audio::AudioLibraryLifecycle::Shutdown();
    Global<unsigned>(NFS_AT(bss_009C1B50)) = 0;
    return 0;
}

// 0x0081BAE3. One voice's payload handed to 0x00862B53. The handle is
// resolved first and what goes out is the word at its front, not the handle.
int Submit_81bae3(int handle, void* payload) {
    if (!LibraryUp()) {
        return -10;
    }
    void* const entry =
        reinterpret_cast<void*>(::nfs::audio::TableWord_81c131(handle));
    if (entry == nullptr) {
        return -8;
    }
    CodeAt<void(void*, void*)>(0x00862b53u)(At<void*>(entry, 0), payload);
    return 0;
}

// 0x0081C4B0. Four arguments through to 0x0081C3D6, which wants five.
int Start_81c4b0(int first, int second, int third, int fourth) {
    if (!LibraryUp()) {
        return -10;
    }
    return ::nfs::audio::StreamVoicePool::Start(first, second, third, fourth, 0);
}

// 0x0081CD54. The same target with the last two arguments folded into one sum
// and the pair of trailing flags spelled out.
int StartAt_81cd54(int first, int second, int third, int fourth) {
    return ::nfs::audio::StreamVoicePool::Start(first, second, third + fourth, 0,
                                             1);
}

// 0x0081CD74. A voice's field at +0x20 set under the library's lock, from the
// low word of the second argument sign-extended. A handle that resolves to
// nothing leaves the -8 the answer started at.
int SetSigned20_81cd74(int handle, int value) {
    if (!LibraryUp()) {
        return -10;
    }
    int answer = -8;
    ::nfs::audio::AudioLibraryMutex::Enter();
    void* const record = ::nfs::audio::StreamVoicePool::Find(handle);
    if (record != nullptr) {
        At<int>(record, 0x20) = static_cast<short>(value);
        answer = 0;
    }
    ::nfs::audio::AudioLibraryMutex::Leave();
    return answer;
}

// 0x0081D06C. The byte at +0xF0 of a handle, and the driver told.
int SetByte_f0_81d06c(int handle, int value) {
    if (!LibraryUp()) {
        return -10;
    }
    void* const entry =
        reinterpret_cast<void*>(::nfs::audio::TableWord_81c131(handle));
    if (entry == nullptr) {
        return -8;
    }
    At<unsigned char>(entry, 0xf0) = static_cast<unsigned char>(value);
    ::nfs::audio::VoiceDescriptionTable::SetGroupMemberByte(At<int>(entry, 0x4), value);
    return 0;
}

// 0x0081D0A3. The word at +0xF8, held to 0x4000. The driver is given the held
// value in full width while the field keeps only its low half.
int SetWord_f8_81d0a3(int handle, int value) {
    if (!LibraryUp()) {
        return -10;
    }
    void* const entry =
        reinterpret_cast<void*>(::nfs::audio::TableWord_81c131(handle));
    if (entry == nullptr) {
        return -8;
    }
    int held = value;
    if (held > 0x4000) {
        held = 0x4000;
    }
    At<unsigned short>(entry, 0xf8) = static_cast<unsigned short>(held);
    ::nfs::audio::VoiceDescriptionTable::SetGroupBalance(At<int>(entry, 0x4), held);
    return 0;
}

// 0x0081D0E6. The word at +0xFA, held into 0x800..0x2000. The clamp runs
// before the handle is resolved, which is the order the original wrote it in
// and is visible in the answer only through which register survives.
int SetWord_fa_81d0e6(int handle, int value) {
    if (!LibraryUp()) {
        return -10;
    }
    int held = value;
    if (held > 0x2000) {
        held = 0x2000;
    } else if (held < 0x800) {
        held = 0x800;
    }
    void* const entry =
        reinterpret_cast<void*>(::nfs::audio::TableWord_81c131(handle));
    if (entry == nullptr) {
        return -8;
    }
    At<unsigned short>(entry, 0xfa) = static_cast<unsigned short>(held);
    ::nfs::audio::VoiceDescriptionTable::SetGroupRate(At<int>(entry, 0x4), held);
    return 0;
}

// 0x0081D135. The word at +0x100, with no clamp at all.
int SetWord_100_81d135(int handle, int value) {
    if (!LibraryUp()) {
        return -10;
    }
    void* const entry =
        reinterpret_cast<void*>(::nfs::audio::TableWord_81c131(handle));
    if (entry == nullptr) {
        return -8;
    }
    At<unsigned short>(entry, 0x100) = static_cast<unsigned short>(value);
    ::nfs::audio::VoiceDescriptionTable::DispatchGroupArgument(At<int>(entry, 0x4), value);
    return 0;
}

// 0x0081D7A4. One handle's update pushed out. Bit 2 of the flags byte at
// +0x24 of its entry in the table at 0x009C21F4 decides whether it goes to
// every listener or only to the first one.
void Broadcast_81d7a4(int handle) {
    ::nfs::sweep16::BroadcastLevel_82235b(handle);
    unsigned char* const table = Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable()));
    if ((table[static_cast<unsigned>(handle) * 0x90u + 0x24u] & 0x4u) == 0) {
        ::nfs::audio::VoiceDescriptionTable::PushScaledSlot(handle, 0);
        return;
    }
    const int listeners = Global<int>(NFS_ADDR(AudioVoiceLaneState().channelCount));
    if (listeners <= 0) {
        return;
    }
    int index = 0;
    do {
        ::nfs::audio::VoiceDescriptionTable::PushScaledSlot(handle, index);
        ++index;
    } while (index < Global<int>(NFS_ADDR(AudioVoiceLaneState().channelCount)));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081ab00, nfs::audio::BumpCounter_81ab00);
NFS_DIAGNOSTIC_CODE(0x0081ab00, nfs::audio::BumpCounter_81ab00);
NFS_BIND_CODE(0x0081b190, nfs::audio::SpeakerCount_81b190);
NFS_DIAGNOSTIC_CODE(0x0081b190, nfs::audio::SpeakerCount_81b190);
NFS_BIND_CODE(0x0081b1ce, nfs::audio::OpenDevice_81b1ce);
NFS_DIAGNOSTIC_CODE(0x0081b1ce, nfs::audio::OpenDevice_81b1ce);
NFS_BIND_CODE(0x0081b1e7, nfs::audio::MapError_81b1e7);
NFS_DIAGNOSTIC_CODE(0x0081b1e7, nfs::audio::MapError_81b1e7);
NFS_BIND_CODE(0x0081b92f, nfs::audio::LibraryUp_81b92f);
NFS_DIAGNOSTIC_CODE(0x0081b92f, nfs::audio::LibraryUp_81b92f);
NFS_BIND_CODE(0x0081b93c, nfs::audio::Shutdown_81b93c);
NFS_DIAGNOSTIC_CODE(0x0081b93c, nfs::audio::Shutdown_81b93c);
NFS_BIND_CODE(0x0081b94b, nfs::audio::StorePair_81b94b);
NFS_DIAGNOSTIC_CODE(0x0081b94b, nfs::audio::StorePair_81b94b);
NFS_BIND_CODE(0x0081bae3, nfs::audio::Submit_81bae3);
NFS_DIAGNOSTIC_CODE(0x0081bae3, nfs::audio::Submit_81bae3);
NFS_BIND_CODE(0x0081be9f, nfs::audio::UnlinkAll_81be9f);
NFS_DIAGNOSTIC_CODE(0x0081be9f, nfs::audio::UnlinkAll_81be9f);
NFS_BIND_CODE(0x0081c0cf, nfs::audio::FrameBytes_81c0cf);
NFS_DIAGNOSTIC_CODE(0x0081c0cf, nfs::audio::FrameBytes_81c0cf);
NFS_BIND_CODE(0x0081c345, nfs::audio::StreamStalled_81c345);
NFS_DIAGNOSTIC_CODE(0x0081c345, nfs::audio::StreamStalled_81c345);
NFS_BIND_CODE(0x0081c3b6, nfs::audio::CountLiveHandles_81c3b6);
NFS_DIAGNOSTIC_CODE(0x0081c3b6, nfs::audio::CountLiveHandles_81c3b6);
NFS_BIND_CODE(0x0081c4b0, nfs::audio::Start_81c4b0);
NFS_DIAGNOSTIC_CODE(0x0081c4b0, nfs::audio::Start_81c4b0);
NFS_BIND_CODE(0x0081c620, nfs::audio::ReverseEight_81c620);
NFS_DIAGNOSTIC_CODE(0x0081c620, nfs::audio::ReverseEight_81c620);
NFS_BIND_CODE(0x0081cb57, nfs::audio::Play_81cb57);
NFS_DIAGNOSTIC_CODE(0x0081cb57, nfs::audio::Play_81cb57);
NFS_BIND_CODE(0x0081cb91, nfs::audio::VoiceState_81cb91);
NFS_DIAGNOSTIC_CODE(0x0081cb91, nfs::audio::VoiceState_81cb91);
NFS_BIND_CODE(0x0081cd54, nfs::audio::StartAt_81cd54);
NFS_DIAGNOSTIC_CODE(0x0081cd54, nfs::audio::StartAt_81cd54);
NFS_BIND_CODE(0x0081cd74, nfs::audio::SetSigned20_81cd74);
NFS_DIAGNOSTIC_CODE(0x0081cd74, nfs::audio::SetSigned20_81cd74);
NFS_BIND_CODE(0x0081cfcc, nfs::audio::SetChannelValue_81cfcc);
NFS_DIAGNOSTIC_CODE(0x0081cfcc, nfs::audio::SetChannelValue_81cfcc);
NFS_BIND_CODE(0x0081d06c, nfs::audio::SetByte_f0_81d06c);
NFS_DIAGNOSTIC_CODE(0x0081d06c, nfs::audio::SetByte_f0_81d06c);
NFS_BIND_CODE(0x0081d0e6, nfs::audio::SetWord_fa_81d0e6);
NFS_DIAGNOSTIC_CODE(0x0081d0e6, nfs::audio::SetWord_fa_81d0e6);
NFS_BIND_CODE(0x0081d135, nfs::audio::SetWord_100_81d135);
NFS_DIAGNOSTIC_CODE(0x0081d135, nfs::audio::SetWord_100_81d135);
NFS_BIND_CODE(0x0081d51c, nfs::audio::FlagClear_81d51c);
NFS_DIAGNOSTIC_CODE(0x0081d51c, nfs::audio::FlagClear_81d51c);
NFS_BIND_CODE(0x0081d535, nfs::audio::VoiceBlock_81d535);
NFS_DIAGNOSTIC_CODE(0x0081d535, nfs::audio::VoiceBlock_81d535);
NFS_BIND_CODE(0x0081d55b, nfs::audio::VoicePair_81d55b);
NFS_DIAGNOSTIC_CODE(0x0081d55b, nfs::audio::VoicePair_81d55b);
NFS_BIND_CODE(0x0081d73e, nfs::audio::Register_81d73e);
NFS_DIAGNOSTIC_CODE(0x0081d73e, nfs::audio::Register_81d73e);
NFS_BIND_CODE(0x0081d785, nfs::audio::InstallLock_81d785);
NFS_DIAGNOSTIC_CODE(0x0081d785, nfs::audio::InstallLock_81d785);
