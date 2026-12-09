#include "game/audio/banks/aems_manager.h"
#include "game/audio/effects/sfx_object.h"
#include "core/hook.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
// These two virtual sites differ physically: the controls site puts its
// table in EAX; the links site puts it in EDX and retains the preceding EAX.
unsigned StopControl(SfxControlNode*, unsigned, unsigned)
    __attribute__((naked, noipa));
unsigned StopControl(SfxControlNode*, unsigned, unsigned) {
    asm volatile(
        "mov 4(%%esp),%%ecx\n\tcmpl $0,12(%%esp)\n\tjne 1f\n\t"
        "mov (%%ecx),%%eax\n\tjmp *44(%%eax)\n\t"
        "1: mov 8(%%esp),%%eax\n\tmov (%%ecx),%%edx\n\tjmp *44(%%edx)"
        ::: "memory", "cc");
}
void ClearParameters(SfxParameterBlock* block) {
    // Each write may change a node's next link or another saved native cell.
    auto* const output = static_cast<volatile SfxParameterBlock*>(block);
    for (unsigned index = 0; index != 16; ++index) output->words[index] = 0;
}
} // namespace

unsigned SFXObj::StopLists(SFXObj* self, SfxControlNode* node, unsigned reply) {
    // The entry captured controls before its two owner publications. Neither
    // a callback nor the reference release permits caching the node's fields.
    while (node != nullptr) {
        StopControl(node, reply, 0);
        auto* const current = static_cast<volatile SfxControlNode*>(node);
        SfxControlView* const view = current->view;
        if (view != nullptr) static_cast<volatile SfxControlView*>(view)->playbackState = 0;
        reply = reinterpret_cast<unsigned>(::nfs::audio::AemsManager::Global()->pending.RemoveAssetReferences(node));
        SfxParameterBlock* const block = current->parameters;
        if (block != nullptr) {
            ClearParameters(block);
            reply = 0;
        }
        node = current->next;
    }
    // The first list may have replaced the second head through a callback,
    // reference release or an aliased parameter-block publication.
    node = static_cast<volatile SFXObj*>(self)->links;
    while (node != nullptr) {
        reply = StopControl(node, reply, 1);
        auto* const current = static_cast<volatile SfxControlNode*>(node);
        SfxParameterBlock* const block = current->parameters;
        if (block != nullptr) {
            ClearParameters(block);
            reply = 0;
        }
        node = current->next;
    }
    return reply;
}

unsigned NFS_THISCALL SFXObj::StopAll(SFXObj*) {
    asm volatile(
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-12\n\tmov %%ecx,%%ebp\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-16\n\tmov 36(%%ebp),%%esi\n\txor %%ebx,%%ebx\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-20\n\t"
        "mov %%ebx,28(%%ebp)\n\tmov %%bl,56(%%ebp)\n\t"
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[lists]\n\t"
        "add $108,%%esp\n\t.cfi_adjust_cfa_offset -108\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "pop %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\tmov $1,%%al\n\t"
        "pop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\tret"
        :: [lists] "i"(&StopLists) : "memory", "cc");
}

namespace {
struct __attribute__((may_alias)) WorldSoundRecord {
    unsigned char unknown_00[0x24];
    int enabled;
};
struct __attribute__((may_alias)) WorldSoundState {
    unsigned char unknown_00[0x24];
    WorldSoundRecord* record;
};
int ClampParameter(int value, int maximum) {
    return value < 0 ? 0 : (value > maximum ? maximum : value);
}
} // namespace
int PitchMultiplier_4ea620(unsigned cents);
int NFS_THISCALL Guarded_83179c(void* handle, void* command);

unsigned SFXObj::RefreshParameters(SFXObj* self) {
    auto* const owner = static_cast<volatile SFXObj*>(self);
    SfxControlView* view = owner->view;
    int value = view != nullptr
        ? (static_cast<volatile SfxControlView*>(view)->packedLevels >> 16) & 0x7fff : 0;
    SfxUpdateBlock* block = owner->updateBlock;
    static_cast<volatile SfxUpdateBlock*>(block)->gain = ClampParameter(value, 0x7fff);

    // The gain publication can replace either the packed view or the block;
    // pitch's accepted provider may replace them again before its publication.
    view = owner->view;
    value = view != nullptr ? PitchMultiplier_4ea620(
        static_cast<volatile SfxControlView*>(view)->packedPitchDistance & 0xffffu) : 0;
    block = owner->updateBlock;
    static_cast<volatile SfxUpdateBlock*>(block)->pitch = ClampParameter(value, 0x4000);

    view = owner->view;
    value = 0;
    if (view != nullptr) {
        auto* const world = *reinterpret_cast<WorldSoundState* volatile*>(NFS_AT(bss_00911FA8));
        WorldSoundRecord* const record = static_cast<volatile WorldSoundState*>(world)->record;
        const int enabled = static_cast<volatile WorldSoundRecord*>(record)->enabled;
        // Native reads this word after the world gate, including gate==0.
        const unsigned packed = static_cast<volatile SfxControlView*>(view)->packedLevels;
        value = enabled != 0 ? static_cast<int>(packed & 0xffffu) : 0;
    }
    block = owner->updateBlock;
    static_cast<volatile SfxUpdateBlock*>(block)->gatedLevel = ClampParameter(value, 0xffff);

    view = owner->view;
    value = view != nullptr
        ? (static_cast<volatile SfxControlView*>(view)->packedPitchDistance >> 16) & 0x7fff : 0;
    block = owner->updateBlock;
    value = ClampParameter(value, 0x61a8);
    static_cast<volatile SfxUpdateBlock*>(block)->distance = value;

    // Even the distance store may replace the packet. Its handle and +4
    // command pointer belong to the same final held block, not an earlier one.
    block = owner->updateBlock;
    void* const handle = static_cast<volatile SfxUpdateBlock*>(block)->handle;
    if (handle != nullptr) {
        return static_cast<unsigned>(Guarded_83179c(handle,
            reinterpret_cast<unsigned char*>(block) + 4));
    }
    return static_cast<unsigned>(value);
}

unsigned NFS_THISCALL SFXObj::UpdateParameters(SFXObj*) {
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov %%ecx,%%esi\n\tmov 40(%%esi),%%eax\n\ttest %%eax,%%eax\n\tje 1f\n\t"
        "mov 20(%%esi),%%eax\n\tmov 68(%%eax),%%ecx\n\tmov (%%ecx),%%eax\n\tcall *4(%%eax)\n\t"
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[refresh]\n\t"
        "add $100,%%esp\n\t.cfi_adjust_cfa_offset -100\n\t"
        "1: pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
        :: [refresh] "i"(&RefreshParameters) : "memory", "cc");
}

namespace {
struct __attribute__((may_alias)) WorldSoundAttributes {
    unsigned char unknown_00[0x70];
    int secondaryMode;
    unsigned char unknown_74[0x20];
    attrib::CollectionHandle* collection;
};
static_assert(offsetof(WorldSoundAttributes, collection) == 0x94);
const unsigned* LookupWorldSlot(attrib::CollectionHandle* collection, int index) {
    void* value = attrib::GetValuePtr(collection, 0x9849f8dfu, index);
    if (value == nullptr) value = attrib::DefaultValuePtr(16);
    return static_cast<const unsigned*>(value);
}
} // namespace
namespace {
// Do not turn the borrowed quad into four C++ call arguments: native holds
// word0 before the constants, then interleaves each later read with its store.
unsigned PostAttributeWords(SFXObj*, const unsigned*, unsigned)
    __attribute__((naked, noipa));
unsigned PostAttributeWords(SFXObj*, const unsigned*, unsigned) {
    asm volatile(
        "mov 8(%%esp),%%eax\n\tmov (%%eax),%%edx\n\t"
        // A normally aligned C++ caller supplies this private helper frame.
        "sub $12,%%esp\n\t.cfi_adjust_cfa_offset 12\n\t"
        "push $1\n\t.cfi_adjust_cfa_offset 4\n\tpush $-1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push $4\n\t.cfi_adjust_cfa_offset 4\n\tpush 36(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "sub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\tmov %%esp,%%ecx\n\t"
        "mov %%edx,(%%ecx)\n\tmov 4(%%eax),%%edx\n\tmov %%edx,4(%%ecx)\n\t"
        "mov 8(%%eax),%%edx\n\tmov %%edx,8(%%ecx)\n\t"
        "mov 12(%%eax),%%eax\n\tmov %%eax,12(%%ecx)\n\t"
        "mov 48(%%esp),%%ecx\n\tcall %P[post]\n\t.cfi_adjust_cfa_offset -32\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        :: [post] "i"(&SFXObj::PostAsset) : "memory", "cc");
}
} // namespace

unsigned SFXObj::PostWorldSlots(SFXObj* self, void* initialWorld) {
    auto* world = static_cast<volatile WorldSoundAttributes*>(initialWorld);
    const unsigned* value = LookupWorldSlot(world->collection, 1);
    PostAttributeWords(self, value, 4);

    // The first lookup/default/Post may replace the world or its collection.
    // Native leaves this fresh world pointer in EAX when the second slot is off.
    world = *reinterpret_cast<WorldSoundAttributes* volatile*>(NFS_AT(bss_00911FA8));
    if (world->secondaryMode != 1) return reinterpret_cast<unsigned>(world);
    value = LookupWorldSlot(world->collection, 0);
    return PostAttributeWords(self, value, 3);
}

unsigned NFS_THISCALL SFXObj::PostWorldAttributeSlots(SFXObj*) {
    asm volatile(
        "mov %[world],%%eax\n\tpush %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov %%ecx,%%esi\n\tsub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[slots]\n\tadd $104,%%esp\n\t.cfi_adjust_cfa_offset -104\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
        :: [world] "m"(*reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8))),
           [slots] "i"(&PostWorldSlots) : "memory", "cc");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x004f4af0, nfs::audio::SFXObj::StopAll);
NFS_DIAGNOSTIC_CODE(0x004f4af0, nfs::audio::SFXObj::StopAll);
NFS_BIND_CODE(0x004f10e0, nfs::audio::SFXObj::UpdateParameters);
NFS_DIAGNOSTIC_CODE(0x004f10e0, nfs::audio::SFXObj::UpdateParameters);
NFS_BIND_CODE(0x004e8b20, nfs::audio::SFXObj::PostWorldAttributeSlots);
NFS_DIAGNOSTIC_CODE(0x004e8b20, nfs::audio::SFXObj::PostWorldAttributeSlots);
