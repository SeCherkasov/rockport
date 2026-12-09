#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/pursuit_speech_receivers.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double RandomScaled(float scale);
}  // namespace nfs::math
namespace nfs::nis {
}  // namespace nfs::nis



// LostSuspect, zSpeech.obj.

namespace nfs::sweepK {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}


inline unsigned Sink(unsigned size, const void* record, unsigned descriptor,
                     unsigned tag, void* owner) {
    return reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        size, reinterpret_cast<const void*>(record),
        static_cast<unsigned>(descriptor), static_cast<unsigned>(tag), reinterpret_cast<void*>(owner)));
}

// The pursuit context, a pointer held at 0x00993CC8. Some of the originals
// test it for null before dereferencing it and some do not; the difference is
// kept as it stands, because a body that dereferences a null here is a body
// that only runs when the pointer is live.
inline unsigned char* Context() {
    return *reinterpret_cast<unsigned char**>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
}

// The test three of these share with eleven of nis/sinkfeeders.cpp and with
// nis/reportpair.cpp: the counter at +0x104 against the signed byte at
// +0xB0 of the record at +0x184 and, only when the counter is the smaller,
// the float at +0x140 against the one at +0x94 of that record.
//
// The float half is `fcomp` then `test ah,0x1`, which reads C0 alone. C0 is
// set both when the left side is the smaller and when the pair is unordered,
// and the `je` that follows takes the true branch in neither case, so `>=` is
// the operator that carries both.
inline bool Ready(unsigned char* context) {
    unsigned char* const record = At<unsigned char*>(context, 0x184);
    if (At<int>(context, 0x104) >= At<signed char>(record, 0xb0)) {
        return true;
    }
    return At<float>(context, 0x140) >= At<float>(record, 0x94);
}
using RandomScaledFn = long double(float upperBound);


// `push 0x40C00000 / call 0x0045DA70 / fadd ds:0x008959E4 / call 0x007C4B80`,
// the pair 0x0071D8F0 and 0x0071D960 both open with when their argument is
// not positive. 0x008959E4 holds 3.0 and 0x40C00000 is 6.0, and nothing
// narrows the sum on the way to the truncation, so it stays wide here too.
inline int RandomThreeToNine() {
    return ::nfs::math::IntegerConversion::ToInt32(
        ::nfs::Named<RandomScaledFn>(&::nfs::math::RandomScaled)(6.0f) + 3.0f);
}

}  // namespace

unsigned LostSuspect_71d960(int delay) {
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    if (delay <= 0) {
        delay = RandomThreeToNine();
    }
    unsigned record[2];
    record[0] = static_cast<unsigned>(delay);
    record[1] = Ready(context) ? 2u : 1u;
    Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_LostSuspect)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_LostSuspect>()), nullptr);
    return record[0];
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x0071d960, nfs::sweepK::LostSuspect_71d960);
NFS_DIAGNOSTIC_CODE(0x0071d960, nfs::sweepK::LostSuspect_71d960);
