#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::audio {
struct SfxControlNode;
struct SfxAssetPostArguments;
struct SfxSetEntryKey;
struct SfxControlAllocation;
struct SoundLoadRequest;
struct SfxMixerOwner;
struct SfxUpdateBlock;
struct __attribute__((may_alias)) SfxControlView {
    unsigned packedLevels;
    unsigned packedPitchDistance;
    unsigned char unknown_08[0x34];
    unsigned playbackState;
};
struct __attribute__((may_alias)) SfxParameterBlock { unsigned words[16]; };
struct __attribute__((may_alias)) SfxControlNode {
    void* vtable;
    SfxControlNode* next;
    unsigned unknown_08;
    SfxParameterBlock* parameters;
    SfxControlView* view;
};
// Shared SFXObj prefix also present in EaxCar. This view does not impose a
// derived allocation size or change any derived owner's storage.
struct __attribute__((may_alias)) SFXObj {
    void* vtable;
    unsigned char unknown_04[0xc];
    SfxControlView* view;
    SfxMixerOwner* mixerOwner;
    unsigned unknown_18;
    void* activeRecord;
    SfxControlNode* links;
    SfxControlNode* controls;
    SfxUpdateBlock* updateBlock;
    unsigned char unknown_2c[0xc];
    unsigned char attached;

    static unsigned NFS_THISCALL StopAll(SFXObj*) __attribute__((naked, noipa));
    static unsigned NFS_THISCALL UpdateParameters(SFXObj*) __attribute__((naked, noipa));
    static unsigned NFS_THISCALL PostWorldAttributeSlots(SFXObj*) __attribute__((naked, noipa));
    static unsigned NFS_THISCALL InitializeControlVoice(SFXObj*) __attribute__((naked, noipa));
    static unsigned NFS_THISCALL LoadSoundSet(SFXObj*) __attribute__((naked, noipa));
    static void* NFS_THISCALL PostAsset(void*, unsigned keyLow, unsigned keyHigh,
        unsigned keyHash, unsigned name, unsigned folder, unsigned state,
        unsigned wanted, unsigned char placement) __attribute__((naked, noipa));
private:
    static unsigned ControlSetting(SFXObj*) __attribute__((noipa, force_align_arg_pointer));
    static unsigned InitializeControlWords(SfxControlAllocation*, unsigned)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned long long FirstVoiceBinding(SFXObj*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned long long NextVoiceBinding(SFXObj*, unsigned)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned BuildSetEntryKey(const char*, SfxSetEntryKey*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned BuildAssetPost(void*, const volatile SfxAssetPostArguments*, SoundLoadRequest*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned PostWorldSlots(SFXObj*, void* initialWorld)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned RefreshParameters(SFXObj*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned StopLists(SFXObj*, SfxControlNode*, unsigned incomingEax)
        __attribute__((noipa, force_align_arg_pointer));
};
// The update packet begins with the handle, then its borrowed command body.
struct __attribute__((may_alias)) SfxUpdateBlock {
    void* handle;
    unsigned unknown_04;
    int gain;
    int pitch;
    int gatedLevel;
    unsigned unknown_14;
    int distance;
};
struct __attribute__((may_alias)) SfxMixerOwner {
    unsigned char unknown_00[0x44];
    void* mixer;
};
static_assert(offsetof(SFXObj, view) == 0x10);
static_assert(offsetof(SFXObj, mixerOwner) == 0x14);
static_assert(offsetof(SFXObj, updateBlock) == 0x28);
static_assert(offsetof(SfxMixerOwner, mixer) == 0x44);
static_assert(offsetof(SfxUpdateBlock, gain) == 8);
static_assert(offsetof(SfxUpdateBlock, pitch) == 0xc);
static_assert(offsetof(SfxUpdateBlock, gatedLevel) == 0x10);
static_assert(offsetof(SfxUpdateBlock, distance) == 0x18);
static_assert(offsetof(SfxControlView, packedPitchDistance) == 4);
static_assert(offsetof(SFXObj, activeRecord) == 0x1c);
static_assert(offsetof(SFXObj, links) == 0x20);
static_assert(offsetof(SFXObj, controls) == 0x24);
static_assert(offsetof(SFXObj, attached) == 0x38);
static_assert(offsetof(SfxControlNode, next) == 4);
static_assert(offsetof(SfxControlNode, parameters) == 0xc);
static_assert(offsetof(SfxControlNode, view) == 0x10);
static_assert(offsetof(SfxControlView, playbackState) == 0x3c);
} // namespace nfs::audio
