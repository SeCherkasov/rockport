#include "game/audio/mixer/nfsmixmap.h"
#include "game/audio/mixer/nfsmixmapstate.h"
#include "core/hook.h"

namespace nfs::audio {
namespace {
constexpr unsigned kStateMap = 4;
constexpr unsigned kChildMap = 0x50;

unsigned ReadWord(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile unsigned*>(
        reinterpret_cast<unsigned>(base) + offset);
}
NFSMixMap* Map(unsigned word) { return reinterpret_cast<NFSMixMap*>(word); }

struct ImmediateMapSelection {
    NFSMixMap* selected;
    NFSMixMap* child;
};

class MapLink final {
public:
    explicit MapLink(NFSMixMap* map) : map_(map) {}
    NFSMixMap* Child() const { return Map(ReadWord(map_, kChildMap)); }
    ImmediateMapSelection SelectImmediate() const {
        NFSMixMap* const child = Child();
        return {child != nullptr ? child : map_, child};
    }
private:
    NFSMixMap* const map_;
};

unsigned long long Reply(NFSMixMap* selected, const void* outgoingThis) {
    return (static_cast<unsigned long long>(reinterpret_cast<unsigned>(outgoingThis)) << 32) |
        reinterpret_cast<unsigned>(selected);
}

// The native state dispatch has three different outgoing ECX values. Carry
// that physical reply beside the selected map while keeping the policy in C++.
unsigned long long NFS_THISCALL ResolveRequestIncoming(
    NFSMixMapState* self, const volatile unsigned* incoming) {
    const unsigned request = incoming[0];
    const unsigned selection = (request >> 20) & 0xfu;
    NFSMixMap* const head = Map(ReadWord(self, kStateMap));
    if (selection == 0) {
        return Reply(NFSMixMap::FindTerminalMap(head), nullptr);
    }
    if (selection == 2) {
        const ImmediateMapSelection immediate = MapLink(head).SelectImmediate();
        return Reply(immediate.selected, immediate.child);
    }
    return Reply(head, self);
}
}  // namespace

__attribute__((noipa))
NFSMixMap* NFS_THISCALL NFSMixMap::FindTerminalMap(NFSMixMap* self) {
    NFSMixMap* node = self;
    NFSMixMap* child = MapLink(node).Child();
    while (child != nullptr) {
        // Keep the original recursive visit, null-reply arm and link reloads.
        // Flattening this to one traversal would change the native evaluation.
        if (FindTerminalMap(child) == nullptr) return MapLink(node).Child();
        node = MapLink(node).Child();
        child = MapLink(node).Child();
    }
    return node;
}

NFSMixMap* NFS_THISCALL NFSMixMap::SelectChildMap(NFSMixMap* self) {
    return MapLink(self).SelectImmediate().selected;
}

NFSMixMap* NFS_THISCALL NFSMixMapState::ResolveRequestMap(
    NFSMixMapState* self, unsigned request) {
    return Map(static_cast<unsigned>(ResolveRequestIncoming(self, &request)));
}

// Native terminal traversal preserves EDX and exits with ECX=0. Its helper
// retains the recursive algorithm; only the physical register boundary is asm.
__attribute__((naked)) NFSMixMap* NFS_THISCALL TerminalMapEntry(NFSMixMap*) {
    asm volatile("push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_rel_offset 2,0\n\tcall %P0\n\tpop %%edx\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 2\n\t"
                 "mov $0,%%ecx\n\tret"
                 :: "i"(&NFSMixMap::FindTerminalMap));
    __builtin_unreachable();
}

__attribute__((naked)) NFSMixMap* NFS_THISCALL ChildMapEntry(NFSMixMap*) {
    asm volatile("push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_rel_offset 2,0\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t.cfi_rel_offset 1,0\n\t"
                 "call %P0\n\tpop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
                 ".cfi_restore 1\n\tpop %%edx\n\t.cfi_adjust_cfa_offset -4\n\t"
                 ".cfi_restore 2\n\tret"
                 :: "i"(&NFSMixMap::SelectChildMap));
    __builtin_unreachable();
}

__attribute__((naked)) NFSMixMap* NFS_THISCALL ResolveRequestMapEntry(
    NFSMixMapState*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%edx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t.cfi_rel_offset 2,0\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tmov %%edx,%%ecx\n\t"
                 "pop %%edx\n\t.cfi_adjust_cfa_offset -4\n\t"
                 ".cfi_restore 2\n\tret $4"
                 :: "i"(&ResolveRequestIncoming));
    __builtin_unreachable();
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004e3090, nfs::audio::TerminalMapEntry);
NFS_DIAGNOSTIC_CODE(0x004e3090, nfs::audio::TerminalMapEntry);
NFS_BIND_CODE(0x004e30c0, nfs::audio::ChildMapEntry);
NFS_DIAGNOSTIC_CODE(0x004e30c0, nfs::audio::ChildMapEntry);
NFS_BIND_CODE(0x004e3da0, nfs::audio::ResolveRequestMapEntry);
NFS_DIAGNOSTIC_CODE(0x004e3da0, nfs::audio::ResolveRequestMapEntry);
