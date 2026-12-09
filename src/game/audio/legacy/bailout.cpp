#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/pursuit_speech_receivers.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double RandomScaled(float scale);
}  // namespace nfs::math
namespace nfs::nis {
}  // namespace nfs::nis



// Bailout, zSpeech.obj.


namespace nfs::sweepK {

namespace {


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

// ---------------------------------------------------------------------------
// 0x0071D8F0  "AnytimeEvents_Bailout" and
// 0x0071D960  "AnytimeEvents_LostSuspect". cdecl, bare `ret`, one stack
// argument each; both called from 0x0071F6E0. Two dwords, and both answer the
// first of the two -- a delay in whole units, the argument when it is
// positive and a random three-to-nine when it is not.
//
// They differ in the second field only: a constant 0x10 for the first, and the
// shared readiness test for the second. Both answer zero when the context is
// not live, and neither passes an owner.
unsigned Bailout_71d8f0(int delay) {
    if (Context() == nullptr) {
        return 0;
    }
    if (delay <= 0) {
        delay = RandomThreeToNine();
    }
    unsigned record[2];
    record[0] = static_cast<unsigned>(delay);
    record[1] = 0x10;
    Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_Bailout)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_Bailout>()), nullptr);
    return record[0];
}

}  // namespace nfs::sweepK


NFS_BIND_CODE(0x0071d8f0, nfs::sweepK::Bailout_71d8f0);
NFS_DIAGNOSTIC_CODE(0x0071d8f0, nfs::sweepK::Bailout_71d8f0);
