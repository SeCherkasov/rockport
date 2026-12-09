#include "game/audio/effects/sfx_object.h"
#include "game/audio/banks/sound_load_record.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
// The native eight-word packet stays borrowed on the caller's stack. Only
// the low byte of the eighth word participates in the request.
struct __attribute__((may_alias)) SfxAssetPostArguments {
    unsigned keyLow;
    unsigned keyHigh;
    unsigned keyHash;
    unsigned name;
    unsigned folder;
    int state;
    unsigned wanted;
    unsigned char placement;
    unsigned char unknown_1d[3];
};
static_assert(sizeof(SfxAssetPostArguments) == 32);
static_assert(offsetof(SfxAssetPostArguments, placement) == 28);
namespace {
// Posting observes a different view of the sound-source prefix from the
// intrusive control-list methods; the byte at +0x22 is not a whole link word.
struct __attribute__((may_alias)) AssetPostOwner {
    unsigned char unknown_00[0x34];
    unsigned assetTag;
};
struct __attribute__((may_alias)) AssetPostSource {
    unsigned char unknown_00[0x14];
    AssetPostOwner* owner;
    unsigned char unknown_18[0xa];
    unsigned char replyMode;
};
static_assert(offsetof(AssetPostSource, owner) == 0x14);
static_assert(offsetof(AssetPostSource, replyMode) == 0x22);
static_assert(offsetof(AssetPostOwner, assetTag) == 0x34);
} // namespace
void NFS_THISCALL QueueFileLoad_4ce960(void*, void*, int);

unsigned SFXObj::BuildAssetPost(void* self,
    const volatile SfxAssetPostArguments* arguments, SoundLoadRequest* request) {
    request->description.Initialize();
    auto* const source = static_cast<volatile AssetPostSource*>(self);
    // Native holds owner and word4 before these first two publications. The
    // publications may themselves alias owner/tag storage or incoming words.
    AssetPostOwner* const owner = source->owner;
    const unsigned name = arguments->name;
    auto* const fields = static_cast<volatile SoundLoadRequest*>(request);
    fields->assetTag = 0;
    fields->asset = self;
    const unsigned tag = static_cast<volatile AssetPostOwner*>(owner)->assetTag;
    fields->description.name = reinterpret_cast<const char*>(name);
    fields->description.keyLow = arguments->keyLow;
    fields->description.keyHigh = arguments->keyHigh;
    fields->description.keyHash = arguments->keyHash;
    fields->description.folder = arguments->folder;
    fields->description.state = arguments->state;
    const unsigned char placement = arguments->placement;
    fields->assetTag = tag;
    fields->placement = placement;
    if (tag == 0 && source->replyMode == 2) fields->asset = nullptr;
    // Read after every request publication and the conditional detach, even
    // when the request aliases this borrowed stack word.
    return arguments->wanted;
}

void* NFS_THISCALL SFXObj::PostAsset(void*, unsigned, unsigned, unsigned,
    unsigned, unsigned, unsigned, unsigned, unsigned char) {
    asm volatile(
        "sub $40,%%esp\n\t.cfi_adjust_cfa_offset 40\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-48\n\tmov %%ecx,%%esi\n\t"
        // Original request lives at S-40; saved ESI at S-44. Worker packets
        // are below a private gap and never replace these native byte homes.
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "lea 100(%%esp),%%edx\n\tlea 144(%%esp),%%eax\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[build]\n\t"
        "add $108,%%esp\n\t.cfi_adjust_cfa_offset -108\n\t"
        // Queue owns RET8; it is an accepted void boundary. Keep whatever
        // full physical EAX it emits, rather than inventing a typed reply.
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tlea 8(%%esp),%%ecx\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tlea %[queue],%%ecx\n\t"
        "call %P[enqueue]\n\t.cfi_adjust_cfa_offset -8\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "add $40,%%esp\n\t.cfi_adjust_cfa_offset -40\n\tret $32"
        :: [build] "i"(&BuildAssetPost), [enqueue] "i"(&QueueFileLoad_4ce960),
           [queue] "m"(*reinterpret_cast<unsigned*>(NFS_AT(bss_00912270)))
        : "memory", "cc");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x004e52c0, nfs::audio::SFXObj::PostAsset);
NFS_DIAGNOSTIC_CODE(0x004e52c0, nfs::audio::SFXObj::PostAsset);
