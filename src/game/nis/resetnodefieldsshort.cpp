#include "core/field.h"
#include "game/math/vectors/vector_constants.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/speech/speech_target_state.h"
#include "core/original_data/shared/objects.h"

// ResetNodeFieldsShort, zSpeech.obj.

namespace nfs::sweep03 {

namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}
}  // namespace

// ---------------------------------------------------------------------------
// POD constructors that share one vtable-const/global-triad idiom: fields
// 0x1c/0x20/0x24 are copied from the same three globals in every one of them.

namespace {
void CopyGlobalTriad(void* self) {
    At<unsigned>(self, 0x1C) = ::nfs::math::vectorConstants.ZeroVectorBits(0);
    At<unsigned>(self, 0x20) = ::nfs::math::vectorConstants.ZeroVectorBits(1);
    At<unsigned>(self, 0x24) = ::nfs::math::vectorConstants.ZeroVectorBits(2);
}
}  // namespace

// 0x00700320: subset of the same block.
void NFS_THISCALL ResetNodeFieldsShort(void* self) {
    auto* const object = static_cast<::nfs::audio::SpeechTargetState*>(self);
    object->hasTarget = 0;
    object->unk_34 = 0;
    At<unsigned>(self, 0x30) = 0;
    At<unsigned>(self, 0x2C) = 0;
    CopyGlobalTriad(self);
    At<unsigned>(self, 0x28) = 0;
    object->targetUpdated = 0;
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x00700320, nfs::sweep03::ResetNodeFieldsShort);
NFS_DIAGNOSTIC_CODE(0x00700320, nfs::sweep03::ResetNodeFieldsShort);
