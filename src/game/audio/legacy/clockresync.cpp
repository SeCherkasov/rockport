#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/streams/stream_voice_status.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/playback/av_player.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int QueryOrZero_81e5ee();
int VoiceState_81cb91(int handle, int* state);
void NFS_THISCALL Advance_7f8286(void* self);
}  // namespace nfs::audio



// 0x007F8139: how far the clock at +0x5C has run since the base at +0x4C, with
// the base pulled back towards the voice's own position when the two have
// drifted far enough apart.
//
// The answer is the elapsed count and nothing else; the resynchronisation is a
// side effect and is skipped on three separate refusals, each of which leaves
// through the same exit with the elapsed count already worked out. That is why
// it is computed once at the top and again at the bottom: the bottom one is a
// different number, because the base has moved underneath it.
//
// The fields of the object:
//   +0x00  a record whose word at +0x0C names the stream;
//   +0x4C  the base the answer is measured from;
//   +0x50  the last voice position the resynchronisation acted on;
//   +0x54  nought turns the whole resynchronisation off;
//   +0x58  the drift carried between calls;
//   +0x5C  the clock. 0x007F8286 is the only thing that touches it: it reads
//          the counter through the import at 0x008903E8, scales the step by
//          the divisor at +0x10 and adds it to the sixty-four bit count at
//          +0x08. What is read back here is the low word of that count.
//
// Everything between the lock at 0x0081BCCB and its release at 0x0081BCD9 is
// two questions to the sound library, and the second is asked with an answer
// of the first: 0x0081CCAA fills three words about the stream, and its second
// word is the voice handle 0x0081CB91 is given. 0x0081CB91's second word is a
// position in milliseconds, which is what the drift is measured in.

namespace nfs::audio {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

// 0x007F8286, thiscall with a bare `ret` and no stack words -- not ours.
using AdvanceClockFn = void NFS_THISCALL(void* clock);

// 0x0081CCAA and 0x0081CB91 -- ours, in `streams/stream_voice_status.cpp` and
// `audio/deviceprops.cpp`. Both clear their answer before anything else, so a
// refusal still leaves a defined block behind.
using VoiceStateFn = int(int handle, int* state);

// 0x0081E5EE -- ours, in `audio/devicetables.cpp`: nought while the library is
// down, and otherwise the tail call at 0x008225E1.
using QueryFn = int();

}  // namespace

// 0x007F8139, body 166 bytes, thiscall (`ecx` read into esi before anything is
// written) with a bare `ret` and no stack words, answer in eax.
//
// The drift term is written the way the original computes it, which is not the
// way it reads: `held - held/8` is the carried drift decayed by an eighth, and
// what is added to it is the gap between the voice's position and our own
// elapsed count. The divide is signed on both sides -- `cdq; idiv` -- and so
// is the one by minus eight at the end, so a negative drift pulls the base the
// other way.
int NFS_THISCALL ElapsedTicks_7f8139(void* self) {
    auto* const obj = static_cast<::nfs::video::AvPlayer*>(self);
    void* const clock = obj->clock;
    ::nfs::Named<AdvanceClockFn>(&::nfs::audio::Advance_7f8286)(clock);

    // Both of these are kept for the bottom of the body: the original saves
    // them at 0x007F815A and 0x007F815D precisely because the divides below
    // take ebx apart.
    const int ticks = At<int>(clock, 0x8);
    const int elapsed = ticks - obj->field_4c;

    if (obj->field_54 == 0) {
        return elapsed;
    }

    ::nfs::audio::AudioLibraryMutex::Enter();

    int info[3];
    ::nfs::audio::StreamVoiceStatus::Query(
        At<int>(obj->soundReader, 0xc), info);

    int state[4];
    ::nfs::Named<VoiceStateFn>(&::nfs::audio::VoiceState_81cb91)(info[1], state);

    (void)::nfs::audio::AudioLibraryMutex::Leave();

    const int position = state[1] - ::nfs::Named<QueryFn>(&::nfs::audio::QueryOrZero_81e5ee)();
    if (position <= At<int>(self, 0x50)) {
        return elapsed;
    }
    At<int>(self, 0x50) = position;

    const int held = At<int>(self, 0x58);
    const int drift = held - held / 8 - elapsed + position;
    At<int>(self, 0x58) = drift;

    // `mov ecx,eax; neg ecx; cmp eax,ecx; jle` -- the larger of the value and
    // its negation, which is its magnitude everywhere but at the smallest
    // negative word, where negation is itself.
    const int magnitude = drift > -drift ? drift : -drift;
    if (magnitude <= 0x108) {
        return elapsed;
    }

    At<int>(self, 0x58) = 0;
    obj->field_4c += drift / -8;
    return ticks - obj->field_4c;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x007f8139, nfs::audio::ElapsedTicks_7f8139);
NFS_DIAGNOSTIC_CODE(0x007f8139, nfs::audio::ElapsedTicks_7f8139);
