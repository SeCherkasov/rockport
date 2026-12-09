#include "core/hook.h"
#include "game/audio/speech/speechvectorprefix.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// AssignInner, zSpeech.obj.

namespace nfs::sweepK {

// ---------------------------------------------------------------------------
// Not feeders. Two small bodies out of the same band, kept here rather than in
// a file of their own.
// ---------------------------------------------------------------------------

// 0x007139A0  Hands the sub-object four bytes into `this` and four bytes into
// the source to 0x00712040, and answers `this`. thiscall, `ret 0x4`, one stack
// argument; one caller, at 0x00714140.
//
// A null source is passed on as a null rather than as four
// (`xor eax,eax` at 0x007139BD against `add eax,0x4` at 0x007139AB), and both
// paths call the same target with the same `this` -- `lea ecx,[esi+0x4]`
// appears once on each. 0x00712040 is the original's: thiscall, one stack
// argument, `ret 0x4` at 0x00712173, and it answers its own `this`, which this
// body throws away in favour of `mov eax,esi`.
::nfs::audio::SpeechVectorOwnerPrefix* NFS_THISCALL AssignInner_7139a0(
    ::nfs::audio::SpeechVectorOwnerPrefix* self,
    const ::nfs::audio::SpeechVectorOwnerPrefix* source);

::nfs::audio::SpeechVectorOwnerPrefix* NFS_THISCALL AssignInner_7139a0(
    ::nfs::audio::SpeechVectorOwnerPrefix* self,
    const ::nfs::audio::SpeechVectorOwnerPrefix* source) {
    using Vector = ::nfs::audio::SpeechWordVectorPrefix;
    using AssignFn = Vector* NFS_THISCALL(Vector*, const Vector*);

    // 0x007139C3 forwards null to 0x00712040, which reads right+4.
    // An absent owner is not an empty vector and cannot be assigned.
    if (source == nullptr) return self;
    ::nfs::CodeAt<AssignFn>(0x00712040u)(
        &self->vector_04, &source->vector_04);
    return self;
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x007139a0, nfs::sweepK::AssignInner_7139a0);
NFS_DIAGNOSTIC_CODE(0x007139a0, nfs::sweepK::AssignInner_7139a0);
