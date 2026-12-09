#include "core/field.h"
#include "platform/debug_break.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str



// RunTableEntryByHash, zAnim.obj.

namespace nfs::anim {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00460BF0 -- bStringHash. cdecl, one argument, `ret`.
using StringHashFn = unsigned(const char* text);
// 0x0045CD20 -- `int3; ret`. Two bytes; the assertion the original ends on.

// Slots of the table a menu-like object carries.
using CountFn = int NFS_THISCALL(void* self);            // +0x04
using InvokeFn = int NFS_THISCALL(void* self, int index); // +0x0C
using NameOfFn = const char* NFS_THISCALL(void* self, int index); // +0x10

}  // namespace

// ---------------------------------------------------------------------------
// 0x00448FB0 -- walk the registered tables, find the entry whose name hashes to
// the argument, run it, and answer what it answered.
//
// cdecl, one argument, `ret`. The list is intrusive and its link sits four
// bytes into the node: the head word at 0x0090DB24 holds `first + 4`, the next
// word at +0x04 of a node holds `next + 4`, and the walk stops when the node
// reaches `&head - 4`. Both conversions are written as a null check followed by
// `lea reg,[reg-4]`, and both are kept: the sentinel is an address the compiler
// is free to fold into a literal, so the base is pinned with a barrier.
//
// Each node's table is at +0x14 and answers three questions through its own
// vtable: how many entries (slot 1), what an entry is called (slot 4), and run
// entry n (slot 3). The count is asked again after the name matches, because
// running an entry can change it -- the original reloads both the table and the
// count across that call.
//
// When nothing matched, the original asks the first table for its entry zero,
// hits `int3` at 0x0045CD20, and answers 0. Both are reproduced: the break is
// the assertion, and the answer is what the callers read.
// ---------------------------------------------------------------------------
int RunTableEntryByHash_448fb0(unsigned wanted) {
    unsigned char* head = reinterpret_cast<unsigned char*>(NFS_AT(data_0090DB24));
    __asm__("" : "+r"(head));
    unsigned char* const stop = head - 4;

    void* link = Global<void*>(NFS_AT(data_0090DB24));
    unsigned char* node =
        link != nullptr ? static_cast<unsigned char*>(link) - 4 : nullptr;
    __asm__("" : "+r"(node));

    while (node != stop) {
        void* table = At<void*>(node, 0x14);
        if (table != nullptr) {
            void** slots = *reinterpret_cast<void***>(table);
            int count = reinterpret_cast<CountFn*>(slots[1])(table);
            for (int index = 0; index < count; ++index) {
                slots = *reinterpret_cast<void***>(table);
                const char* name =
                    reinterpret_cast<NameOfFn*>(slots[4])(table, index);
                if (wanted == ::nfs::Named<StringHashFn>(&::nfs::str::Hash)(name)) {
                    void* again = At<void*>(node, 0x14);
                    slots = *reinterpret_cast<void***>(again);
                    if (index < reinterpret_cast<CountFn*>(slots[1])(again)) {
                        slots = *reinterpret_cast<void***>(again);
                        const int answer =
                            reinterpret_cast<InvokeFn*>(slots[3])(again, index);
                        if (answer != 0) {
                            return answer;
                        }
                    }
                }
            }
        }
        link = At<void*>(node, 0x04);
        node = link != nullptr ? static_cast<unsigned char*>(link) - 4 : nullptr;
        __asm__("" : "+r"(node));
    }

    link = Global<void*>(NFS_AT(data_0090DB24));
    unsigned char* last =
        link != nullptr ? static_cast<unsigned char*>(link) - 4 : nullptr;
    __asm__("" : "+r"(last));
    void* table = At<void*>(last, 0x14);
    void** slots = *reinterpret_cast<void***>(table);
    if (reinterpret_cast<CountFn*>(slots[1])(table) > 0) {
        slots = *reinterpret_cast<void***>(table);
        reinterpret_cast<InvokeFn*>(slots[3])(table, 0);
    }
    ::nfs::platform::BreakIntoDebugger();
    return 0;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x00448fb0, nfs::anim::RunTableEntryByHash_448fb0);
NFS_DIAGNOSTIC_CODE(0x00448fb0, nfs::anim::RunTableEntryByHash_448fb0);
