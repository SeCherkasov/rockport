#include "game/audio/controllers/sound_controller.h"
#include "game/audio/controllers/sound_object_base.h"
#include "game/audio/controllers/object_position_sound_controller.h"
#include "game/audio/effects/sfxobj_woosh.h"
#include "game/audio/effects/sfxobj_speech.h"
#include "game/audio/streams/sfxobj_momentstrm.h"
#include "core/original.h"
#include "game/audio/music/pursuit_music_construction.h"
#include "game/audio/streams/voice_stream_workspace.h"
#include "core/hook.h"
#include "game/audio/legacy/audiomem.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL Destroy_4e3f00(void* self);
void NFS_THISCALL Destroy_4e5440(void* self);
void NFS_THISCALL Destroy_4e6150(void* self);
void NFS_THISCALL Destroy_4f5bc0(void* self);
void NFS_THISCALL Destroy_4f6290(void* self);
void NFS_THISCALL Destroy_70c380(void* self);
void NFS_THISCALL Destroy_70c3f0(void* self);
void NFS_THISCALL DestructAndRetire_4f5410(void* self);
void NFS_THISCALL Destruct_4f6750(void* self);
void NFS_THISCALL Destruct_709a30(void* self);
}  // namespace nfs::audio
namespace nfs::shape32 {
void NFS_THISCALL ReleaseWordVector(void* self);
}  // namespace nfs::shape32



// The audio subsystem's deleting destructors: ninety copies of the same four
// lines, one per class.
//
// MSVC emits one of these for every class whose objects are deleted through a
// base pointer, and puts it in the vtable next to the destructor proper. The
// argument is the flag the delete-expression passes: bit 0 set means "and free
// the storage", clear means "the caller owns the memory". Every one of the
// ninety returns the object, which is what the vtable slot's signature says
// even though nothing reads it back.
//
// They are transcribed rather than folded because they are ninety distinct
// entry points in ninety distinct vtables, and each one has to keep its own
// address. The only thing that varies between them is the destructor called on
// the first line; the free is the audio pool's in all ninety.
//
// Every one was matched against the original byte for byte before being
// written here: the shape is thirty-two bytes with two relative calls in it,
//
//   push esi / mov esi,ecx / call <dtor> / test byte [esp+8],1 / je +11 /
//   push esi / mov ecx,0x912840 / call 0x004AC0E0 / mov eax,esi / pop esi /
//   ret 4
//
// and a candidate that differed anywhere outside the two rel32 fields was
// dropped rather than assumed. Thirteen other thirty-two-byte functions in the
// image start with the same three bytes and are not this; none of them is here.
//
// The destructors themselves stay the original's. They are called through
// OriginalAt with the address spelled out, so that `make abi` keeps watching
// for the day one of them becomes ours — at that moment the call would stop
// reaching the original and start looping back into our own replacement.


namespace nfs::shape34 {
// audio/eaxsound2helpers5.cpp: three destructors of one shape -- an
// announcement and a registry, between the three vtables of the class and its
// two bases. They were reached here by address until that batch went in; the
// address carries our own jump now, and an OriginalAt on it would come back to
// this file instead of reaching the original.
void NFS_THISCALL Destroy_4f66a0(void* self);
void NFS_THISCALL Destroy_4f7230(void* self);
}  // namespace nfs::shape34

namespace nfs::audio {
namespace {

using DtorFn = void NFS_THISCALL(void*);

// The body all ninety share. The destructor runs first, and the storage goes
// back only if the caller asked for it; the object is returned either way.
template <class Object, class Destructor>
inline void* Delete(Object* self, unsigned flags, Destructor dtor) {
    dtor(self);
    if ((flags & 1) != 0) {
        Free(self);
    }
    return self;
}

void* DeleteSoundObject(void* self, unsigned flags) {
    static_cast<SoundObjectBase*>(self)->RestoreDispatch();
    if ((flags & 1u) != 0) {
        Free(self);
    }
    return self;
}

}  // namespace

// 0x004E1250
void* NFS_THISCALL Delete_4e1250(void* self, unsigned flags) {
    return DeleteSoundObject(self, flags);
}

// 0x004E5750
void* NFS_THISCALL Delete_4e5750(void* self, unsigned flags) {
    return DeleteSoundObject(self, flags);
}

// 0x004E6310
void* NFS_THISCALL Delete_4e6310(void* self, unsigned flags) {
    return DeleteSoundObject(self, flags);
}

// 0x004E6510
void* NFS_THISCALL Delete_4e6510(void* self, unsigned flags) {
    return DeleteSoundObject(self, flags);
}

// 0x004E6CA0
void* NFS_THISCALL Delete_4e6ca0(void* self, unsigned flags) {
    return Delete(self, flags, DestroyObjectPositionController);
}

// 0x004E6DF0
void* NFS_THISCALL Delete_4e6df0(void* self, unsigned flags) {
    return Delete(self, flags, DestroyRegisteredSourceController);
}

// 0x004E83C0
void* NFS_THISCALL Delete_4e83c0(void* self, unsigned flags) {
    return Delete(self, flags, DestroyObjectPositionController);
}

// 0x004E85F0
void* NFS_THISCALL Delete_4e85f0(void* self, unsigned flags) {
    return Delete(self, flags, DestroyRegisteredSourceController);
}

// 0x004E9080
void* NFS_THISCALL Delete_4e9080(void* self, unsigned flags) {
    return DeleteSoundObject(self, flags);
}

// 0x004EA500
void* NFS_THISCALL Delete_4ea500(void* self, unsigned flags) {
    return Delete(self, flags, ::nfs::Named<DtorFn>(&::nfs::audio::Destroy_4e3f00));
}

// 0x004EB9B0
void* NFS_THISCALL Delete_4eb9b0(void* self, unsigned flags) {
    return Delete(self, flags, ::nfs::Named<DtorFn>(&::nfs::audio::Destroy_4e5440));
}

// 0x004EBBF0
void* NFS_THISCALL Delete_4ebbf0(void* self, unsigned flags) {
    return DeleteSoundObject(self, flags);
}

// 0x004EBC40
void* NFS_THISCALL Delete_4ebc40(void* self, unsigned flags) {
    return DeleteSoundObject(self, flags);
}

// 0x004EBCD0
void* NFS_THISCALL Delete_4ebcd0(void* self, unsigned flags) {
    return Delete(self, flags, ::nfs::Named<DtorFn>(&::nfs::audio::Destroy_4e6150));
}

// 0x004EBCF0
void* NFS_THISCALL Delete_4ebcf0(void* self, unsigned flags) {
    return DeleteSoundObject(self, flags);
}

// 0x004F1680
void* NFS_THISCALL Delete_4f1680(void* self, unsigned flags) {
    VoiceStreamWorkspace::Destroy(static_cast<VoiceStreamWorkspace*>(self));
    if ((flags & 1) != 0) {
        Free(self);
    }
    return self;
}



// 0x004F51B0
void* NFS_THISCALL Delete_4f51b0(void* self, unsigned flags) {
    return Delete(static_cast<SoundController*>(self), flags, &SoundController::DestroyEntry);
}

// 0x004F51E0
void* NFS_THISCALL Delete_4f51e0(void* self, unsigned flags) {
    return Delete(static_cast<SoundController*>(self), flags, &SoundController::DestroyEntry);
}

// 0x004F7860
void* NFS_THISCALL Delete_4f7860(void* self, unsigned flags) {
    return Delete(static_cast<SoundController*>(self), flags, &SoundController::DestroyEntry);
}

// 0x004F7920
void* NFS_THISCALL Delete_4f7920(void* self, unsigned flags) {
    return Delete(static_cast<SoundController*>(self), flags, &SoundController::DestroyEntry);
}

// 0x004F79D0
void* NFS_THISCALL Delete_4f79d0(void* self, unsigned flags) {
    return Delete(self, flags, ::nfs::Named<DtorFn>(&::nfs::audio::DestructAndRetire_4f5410));
}


// 0x004F7AF0


// 0x004F7BD0





// 0x004F7D60

// 0x004F7E10
void* NFS_THISCALL Delete_4f7e10(void* self, unsigned flags) {
    return Delete(self, flags, ::nfs::Named<DtorFn>(&::nfs::audio::Destroy_4f5bc0));
}





// 0x004F81C0
void* NFS_THISCALL Delete_4f81c0(void* self, unsigned flags) {
    return Delete(self, flags, ::nfs::Named<DtorFn>(&::nfs::audio::Destroy_4f6290));
}

// 0x004F8230
void* NFS_THISCALL Delete_4f8230(void* self, unsigned flags) {
    return Delete(self, flags, SFXObj_Woosh::Destroy);
}

// 0x004F82C0
void* NFS_THISCALL Delete_4f82c0(void* self, unsigned flags) {
    return Delete(static_cast<SoundController*>(self), flags, &SoundController::DestroyEntry);
}

// 0x004F8330
void* NFS_THISCALL Delete_4f8330(void* self, unsigned flags) {
    return Delete(self, flags, SFXObj_Speech::Destroy);
}

// 0x004F83C0
void* NFS_THISCALL Delete_4f83c0(void* self, unsigned flags) {
    return Delete(static_cast<SoundController*>(self), flags, &SoundController::DestroyEntry);
}

// 0x004F8450
void* NFS_THISCALL Delete_4f8450(void* self, unsigned flags) {
    return Delete(self, flags, ::nfs::shape34::Destroy_4f66a0);
}

// 0x004F84E0
void* NFS_THISCALL Delete_4f84e0(void* self, unsigned flags) {
    return Delete(self, flags, ::nfs::Named<DtorFn>(&::nfs::audio::Destruct_4f6750));
}



// 0x004F8730
void* NFS_THISCALL Delete_4f8730(void* self, unsigned flags) {
    return Delete(self, flags, CodeAt<DtorFn>(0x004f6b10));
}



// 0x004F8C80
void* NFS_THISCALL Delete_4f8c80(void* self, unsigned flags) {
    return Delete(self, flags, ::nfs::shape34::Destroy_4f7230);
}

// 0x004F8D30
void* NFS_THISCALL Delete_4f8d30(void* self, unsigned flags) {
    return Delete(self, flags, &::nfs::audio::SFXObj_MomentStrm::Destroy);
}

// 0x004F8DE0
void* NFS_THISCALL Delete_4f8de0(void* self, unsigned flags) {
    return Delete(static_cast<SoundController*>(self), flags, &SoundController::DestroyEntry);
}


// 0x004F9D30
void* NFS_THISCALL Delete_4f9d30(void* self, unsigned flags) {
    PursuitMusicConstruction::Destroy(static_cast<SFXObj_PFEATrax*>(self));
    if ((flags & 1) != 0) {
        Free(self);
    }
    return self;
}

// 0x00704610
void* NFS_THISCALL Delete_704610(void* self, unsigned flags) {
    return DeleteSoundObject(self, flags);
}

// 0x0070C470
void* NFS_THISCALL Delete_70c470(void* self, unsigned flags) {
    return Delete(self, flags, ::nfs::Named<DtorFn>(&::nfs::audio::Destruct_709a30));
}

// 0x0070E450
void* NFS_THISCALL Delete_70e450(void* self, unsigned flags) {
    return Delete(self, flags, ::nfs::Named<DtorFn>(&::nfs::audio::Destroy_70c380));
}

// 0x0070E470
void* NFS_THISCALL Delete_70e470(void* self, unsigned flags) {
    return Delete(self, flags, ::nfs::Named<DtorFn>(&::nfs::audio::Destroy_70c3f0));
}

// 0x0070F7E0
void* NFS_THISCALL Delete_70f7e0(void* self, unsigned flags) {
    return Delete(self, flags, CodeAt<DtorFn>(0x0070f7b0));
}



// 0x00713970
void* NFS_THISCALL Delete_713970(void* self, unsigned flags) {
    return Delete(self, flags, ::nfs::Named<DtorFn>(&::nfs::shape32::ReleaseWordVector));
}

// 0x007146F0
void* NFS_THISCALL Delete_7146f0(void* self, unsigned flags) {
    return Delete(self, flags, ::nfs::Named<DtorFn>(&::nfs::shape32::ReleaseWordVector));
}

// 0x00714A80
void* NFS_THISCALL Delete_714a80(void* self, unsigned flags) {
    return Delete(self, flags, ::nfs::Named<DtorFn>(&::nfs::shape32::ReleaseWordVector));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004e1250, nfs::audio::Delete_4e1250);
NFS_DIAGNOSTIC_CODE(0x004e1250, nfs::audio::Delete_4e1250);
NFS_BIND_CODE(0x004e5750, nfs::audio::Delete_4e5750);
NFS_DIAGNOSTIC_CODE(0x004e5750, nfs::audio::Delete_4e5750);
NFS_BIND_CODE(0x004e6310, nfs::audio::Delete_4e6310);
NFS_DIAGNOSTIC_CODE(0x004e6310, nfs::audio::Delete_4e6310);
NFS_BIND_CODE(0x004e6510, nfs::audio::Delete_4e6510);
NFS_DIAGNOSTIC_CODE(0x004e6510, nfs::audio::Delete_4e6510);
NFS_BIND_CODE(0x004e6ca0, nfs::audio::Delete_4e6ca0);
NFS_DIAGNOSTIC_CODE(0x004e6ca0, nfs::audio::Delete_4e6ca0);
NFS_BIND_CODE(0x004e6df0, nfs::audio::Delete_4e6df0);
NFS_DIAGNOSTIC_CODE(0x004e6df0, nfs::audio::Delete_4e6df0);
NFS_BIND_CODE(0x004e83c0, nfs::audio::Delete_4e83c0);
NFS_DIAGNOSTIC_CODE(0x004e83c0, nfs::audio::Delete_4e83c0);
NFS_BIND_CODE(0x004e85f0, nfs::audio::Delete_4e85f0);
NFS_DIAGNOSTIC_CODE(0x004e85f0, nfs::audio::Delete_4e85f0);
NFS_BIND_CODE(0x004e9080, nfs::audio::Delete_4e9080);
NFS_DIAGNOSTIC_CODE(0x004e9080, nfs::audio::Delete_4e9080);
NFS_BIND_CODE(0x004ea500, nfs::audio::Delete_4ea500);
NFS_DIAGNOSTIC_CODE(0x004ea500, nfs::audio::Delete_4ea500);
NFS_BIND_CODE(0x004eb9b0, nfs::audio::Delete_4eb9b0);
NFS_DIAGNOSTIC_CODE(0x004eb9b0, nfs::audio::Delete_4eb9b0);
NFS_BIND_CODE(0x004ebbf0, nfs::audio::Delete_4ebbf0);
NFS_DIAGNOSTIC_CODE(0x004ebbf0, nfs::audio::Delete_4ebbf0);
NFS_BIND_CODE(0x004ebc40, nfs::audio::Delete_4ebc40);
NFS_DIAGNOSTIC_CODE(0x004ebc40, nfs::audio::Delete_4ebc40);
NFS_BIND_CODE(0x004ebcd0, nfs::audio::Delete_4ebcd0);
NFS_DIAGNOSTIC_CODE(0x004ebcd0, nfs::audio::Delete_4ebcd0);
NFS_BIND_CODE(0x004ebcf0, nfs::audio::Delete_4ebcf0);
NFS_DIAGNOSTIC_CODE(0x004ebcf0, nfs::audio::Delete_4ebcf0);
NFS_BIND_CODE(0x004f1680, nfs::audio::Delete_4f1680);
NFS_DIAGNOSTIC_CODE(0x004f1680, nfs::audio::Delete_4f1680);
NFS_BIND_CODE(0x004f51b0, nfs::audio::Delete_4f51b0);
NFS_DIAGNOSTIC_CODE(0x004f51b0, nfs::audio::Delete_4f51b0);
NFS_BIND_CODE(0x004f51e0, nfs::audio::Delete_4f51e0);
NFS_DIAGNOSTIC_CODE(0x004f51e0, nfs::audio::Delete_4f51e0);
NFS_BIND_CODE(0x004f7860, nfs::audio::Delete_4f7860);
NFS_DIAGNOSTIC_CODE(0x004f7860, nfs::audio::Delete_4f7860);
NFS_BIND_CODE(0x004f7920, nfs::audio::Delete_4f7920);
NFS_DIAGNOSTIC_CODE(0x004f7920, nfs::audio::Delete_4f7920);
NFS_BIND_CODE(0x004f79d0, nfs::audio::Delete_4f79d0);
NFS_DIAGNOSTIC_CODE(0x004f79d0, nfs::audio::Delete_4f79d0);
NFS_BIND_CODE(0x004f7e10, nfs::audio::Delete_4f7e10);
NFS_DIAGNOSTIC_CODE(0x004f7e10, nfs::audio::Delete_4f7e10);
NFS_BIND_CODE(0x004f81c0, nfs::audio::Delete_4f81c0);
NFS_DIAGNOSTIC_CODE(0x004f81c0, nfs::audio::Delete_4f81c0);
NFS_BIND_CODE(0x004f8230, nfs::audio::Delete_4f8230);
NFS_DIAGNOSTIC_CODE(0x004f8230, nfs::audio::Delete_4f8230);
NFS_BIND_CODE(0x004f82c0, nfs::audio::Delete_4f82c0);
NFS_DIAGNOSTIC_CODE(0x004f82c0, nfs::audio::Delete_4f82c0);
NFS_BIND_CODE(0x004f8330, nfs::audio::Delete_4f8330);
NFS_DIAGNOSTIC_CODE(0x004f8330, nfs::audio::Delete_4f8330);
NFS_BIND_CODE(0x004f83c0, nfs::audio::Delete_4f83c0);
NFS_DIAGNOSTIC_CODE(0x004f83c0, nfs::audio::Delete_4f83c0);
NFS_BIND_CODE(0x004f8450, nfs::audio::Delete_4f8450);
NFS_DIAGNOSTIC_CODE(0x004f8450, nfs::audio::Delete_4f8450);
NFS_BIND_CODE(0x004f84e0, nfs::audio::Delete_4f84e0);
NFS_DIAGNOSTIC_CODE(0x004f84e0, nfs::audio::Delete_4f84e0);
NFS_BIND_CODE(0x004f8730, nfs::audio::Delete_4f8730);
NFS_DIAGNOSTIC_CODE(0x004f8730, nfs::audio::Delete_4f8730);
NFS_BIND_CODE(0x004f8c80, nfs::audio::Delete_4f8c80);
NFS_DIAGNOSTIC_CODE(0x004f8c80, nfs::audio::Delete_4f8c80);
NFS_BIND_CODE(0x004f8d30, nfs::audio::Delete_4f8d30);
NFS_DIAGNOSTIC_CODE(0x004f8d30, nfs::audio::Delete_4f8d30);
NFS_BIND_CODE(0x004f8de0, nfs::audio::Delete_4f8de0);
NFS_DIAGNOSTIC_CODE(0x004f8de0, nfs::audio::Delete_4f8de0);
NFS_BIND_CODE(0x004f9d30, nfs::audio::Delete_4f9d30);
NFS_DIAGNOSTIC_CODE(0x004f9d30, nfs::audio::Delete_4f9d30);
NFS_BIND_CODE(0x00704610, nfs::audio::Delete_704610);
NFS_DIAGNOSTIC_CODE(0x00704610, nfs::audio::Delete_704610);
NFS_BIND_CODE(0x0070c470, nfs::audio::Delete_70c470);
NFS_DIAGNOSTIC_CODE(0x0070c470, nfs::audio::Delete_70c470);
NFS_BIND_CODE(0x0070e450, nfs::audio::Delete_70e450);
NFS_DIAGNOSTIC_CODE(0x0070e450, nfs::audio::Delete_70e450);
NFS_BIND_CODE(0x0070e470, nfs::audio::Delete_70e470);
NFS_DIAGNOSTIC_CODE(0x0070e470, nfs::audio::Delete_70e470);
NFS_BIND_CODE(0x0070f7e0, nfs::audio::Delete_70f7e0);
NFS_DIAGNOSTIC_CODE(0x0070f7e0, nfs::audio::Delete_70f7e0);
NFS_BIND_CODE(0x00713970, nfs::audio::Delete_713970);
NFS_DIAGNOSTIC_CODE(0x00713970, nfs::audio::Delete_713970);
NFS_BIND_CODE(0x007146f0, nfs::audio::Delete_7146f0);
NFS_DIAGNOSTIC_CODE(0x007146f0, nfs::audio::Delete_7146f0);
NFS_BIND_CODE(0x00714a80, nfs::audio::Delete_714a80);
NFS_DIAGNOSTIC_CODE(0x00714a80, nfs::audio::Delete_714a80);

namespace nfs::audio {

__attribute__((naked, noipa)) void* NFS_THISCALL DeleteSharedSpeechHashMapFromInterface(void*, unsigned) {
    asm volatile("subl $0x850, %%ecx\n\tjmp %P0"
                 : : "i"(&Delete_70e450) : "memory");
}

}  // namespace nfs::audio

namespace nfs::audio {

__attribute__((naked, noipa)) void* NFS_THISCALL DeleteSharedSpeechTreeFromInterface(void*, unsigned) {
    asm volatile("subl $0xc70, %%ecx\n\tjmp %P0"
                 : : "i"(&Delete_70e470) : "memory");
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0070c370, nfs::audio::DeleteSharedSpeechHashMapFromInterface);
NFS_DIAGNOSTIC_CODE(0x0070c370, nfs::audio::DeleteSharedSpeechHashMapFromInterface);
NFS_BIND_CODE(0x0070c3e0, nfs::audio::DeleteSharedSpeechTreeFromInterface);
NFS_DIAGNOSTIC_CODE(0x0070c3e0, nfs::audio::DeleteSharedSpeechTreeFromInterface);
