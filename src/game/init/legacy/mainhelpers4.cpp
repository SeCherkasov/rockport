#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/message/sequencer/event_sequencer.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::init {
}  // namespace nfs::init
namespace nfs::sweep01 {
void* NFS_THISCALL EqualRange_643730(void* self, void** result, const unsigned* key);
}  // namespace nfs::sweep01



// ByKey, Construct, Destroy, EraseKey and others, zMain.obj.

namespace nfs::init {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00644B90, 46 bytes. EventSequencer::System constructor tail: the first
// two words go to +0x0 and +0x4, +0xC is cleared, and InternalReset
// (0x00644480, thiscall, `ret 0x8`) gets the third and fourth. Thiscall,
// `ret 0x10`; answers `this`.
using Reset644b90Fn = void NFS_THISCALL(void* self, unsigned unused,
                                        unsigned marker);

void* NFS_THISCALL Construct_644b90(void* self, unsigned first,
                                    unsigned second, unsigned unused,
                                    unsigned marker) {
    At<unsigned>(self, 0x0) = first;
    At<unsigned>(self, 0x4) = second;
    At<unsigned>(self, 0xc) = 0u;
    static_cast<message::EventSequencerSystem*>(self)->Reset(marker);
    return self;
}

}  // namespace nfs::init

namespace nfs::init {
// 0x006454A0, 40 bytes. With a key table at +0x1C, turns `key` into its
// index there (0x006454D0, thiscall, `ret 0x4`) and hands the index to this
// object's slot 9 (thiscall, one word), answering what it answers; without a
// table answers 0. Thiscall, `ret 0x4`.
using Index6454a0Fn = int NFS_THISCALL(void* self, unsigned key);
using ByIndex6454a0Fn = unsigned NFS_THISCALL(void* self, int index);

unsigned NFS_THISCALL ByKey_6454a0(void* self, unsigned key) {
    void* const table = At<void*>(self, 0x1c);
    if (table == nullptr) {
        return 0;
    }
    ByIndex6454a0Fn* const slot =
        At<ByIndex6454a0Fn*>(*static_cast<void**>(self), 0x24);
    return slot(self, CodeAt<Index6454a0Fn>(0x006454d0u)(table, key));
}

}  // namespace nfs::init

namespace nfs::init {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00645BA0, 30 bytes. Passes a stimulus on to ProcessStimulus
// (0x00645A40, thiscall, `ret 0x10`) with the same `this` and the system
// at 0x00920458 in front of the three words. Thiscall, `ret 0xc`.
using Process645ba0Fn = bool NFS_THISCALL(void* self, unsigned system,
                                          unsigned first, unsigned second,
                                          unsigned third);

bool NFS_THISCALL Stimulate_645ba0(void* self, unsigned first,
                                   unsigned second, unsigned third) {
    return ::nfs::CodeAt<Process645ba0Fn>(0x00645a40u)(
        self, NFS_OBJ(bss_00920458), first, second, third);
}

}  // namespace nfs::init

namespace nfs::init {
namespace {// 0x00645A40, EventSequencer::System::ProcessStimulus: thiscall, four
// stack words, `ret 0x10`, answer in al.
using Stimulus6467b0Fn = unsigned char NFS_THISCALL(void* self, void* first,
                                                    void* second,
                                                    void* third, int kind);
// 0x00644480, EventSequencer::System::InternalReset: thiscall, two stack
// words, `ret 0x8`.
using Reset646910Fn = void NFS_THISCALL(void* self, unsigned first,
                                        unsigned second);

}  // namespace

// 0x00646910, 46 bytes. InternalReset (0x00644480) with the first two
// words, then ProcessStimulus (0x00645A40) with the word at 0x00920460,
// the first word, the third word and 2; answers its al. Thiscall, three
// stack words, `ret 0xc`.
unsigned char NFS_THISCALL Restart_646910(void* self, unsigned first,
                                          unsigned second, unsigned third) {
    static_cast<message::EventSequencerSystem*>(self)->Reset(second);
    return ::nfs::CodeAt<Stimulus6467b0Fn>(0x00645a40u)(
        self, Global<void*>(NFS_AT(bss_00920460)), reinterpret_cast<void*>(first),
        reinterpret_cast<void*>(third), 2);
}

}  // namespace nfs::init



namespace nfs::init {
// 0x00647600, 83 bytes. Counts the entries equal to `key`: the equal range
// of the tree (0x00643730, thiscall, `ret 0x8`, result pair on the stack)
// is measured by 0x00643880 (cdecl, three words: first, last, counter) and
// then erased (0x00646B20, thiscall, `ret 0xc`). The counter lives in the
// argument's own slot, zeroed at 0x00647628. Thiscall, `ret 0x4`; answers
// the count.
using Range647600Fn = void* NFS_THISCALL(void* self, void** result,
                                        const unsigned* key);
using Distance647600Fn = void(void* first, void* last, int* count);
using Erase647600Fn = void** NFS_THISCALL(void* self, void** result,
                                         void* first, void* last);

int NFS_THISCALL EraseKey_647600(void* self, const unsigned* key) {
    void* range[2];
    ::nfs::Named<Range647600Fn>(&::nfs::sweep01::EqualRange_643730)(self, range, key);
    void* const first = range[0];
    void* const last = range[1];
    int count = 0;
    ::nfs::CodeAt<Distance647600Fn>(0x00643880u)(first, last, &count);
    CodeAt<Erase647600Fn>(0x00646b20u)(self, range, first, last);
    return count;
}

}  // namespace nfs::init

namespace nfs::init {
// 0x00648F20, 22 bytes. Answers the float at 0x00892B64 for a zero
// argument, else the one at 0x008970F0 (a plain `fld DWORD` on both
// paths). Cdecl, one word, bare `ret`.
float Pick_648f20(unsigned which) {
    if (which == 0u) {
        return NFS_OBJ(sharedFloat0p02);
    }
    return NFS_OBJ(sharedFloatOneSixtieth);
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00644b90, nfs::init::Construct_644b90);
NFS_DIAGNOSTIC_CODE(0x00644b90, nfs::init::Construct_644b90);
NFS_BIND_CODE(0x006454a0, nfs::init::ByKey_6454a0);
NFS_DIAGNOSTIC_CODE(0x006454a0, nfs::init::ByKey_6454a0);
NFS_BIND_CODE(0x00645ba0, nfs::init::Stimulate_645ba0);
NFS_DIAGNOSTIC_CODE(0x00645ba0, nfs::init::Stimulate_645ba0);
NFS_BIND_CODE(0x00646910, nfs::init::Restart_646910);
NFS_DIAGNOSTIC_CODE(0x00646910, nfs::init::Restart_646910);
NFS_BIND_CODE(0x00647600, nfs::init::EraseKey_647600);
NFS_DIAGNOSTIC_CODE(0x00647600, nfs::init::EraseKey_647600);
NFS_BIND_CODE(0x00648f20, nfs::init::Pick_648f20);
NFS_DIAGNOSTIC_CODE(0x00648f20, nfs::init::Pick_648f20);
