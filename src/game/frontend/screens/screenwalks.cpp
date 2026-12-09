#include "core/hook.h"
#include "game/frontend/packages/package_manager.h"
#include "core/original.h"
#include "game/frontend/widgets/option_rows.h"
#include "game/frontend/packages/fepackage.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.


// Two walks over a screen's children. Neither shares the other's prologue --
// one starts from a name, the other from `this` -- but both end the same way:
// by handing every child they picked to something in nodewalk.cpp.

namespace nfs::frontend {


namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00515E90. Look an object up by name, then find the one child of it whose
// +0x10 is the key, and attach that child.
//
// The lookup is the push-once idiom nodewalk.cpp's LookupName uses on its
// first branch: the name is pushed, 0x00572070 returns without touching the
// stack, and the word still sitting there is what 0x00591D90 takes. Unlike
// LookupName there is no second branch here and no test of 0x0091D218 at all
// -- this one always goes to that table.
//
// The scan is worth reading twice, because it looks like a search and is not
// one: a match does not leave the loop. The counter runs the array at +0x90
// to its end whatever it finds, and the answer is therefore the LAST child
// that matched, not the first. The count at +0x94 is unsigned -- the original
// leaves on `jbe` -- so an empty array is the same exit as no match.
void SelectAttachedByKey_515e90(const char* name, const void* key) {

    using LookupFn = void* NFS_THISCALL(void*, const char*);

    void* const table = FEPackageManager::Current();
    void* const owner = ::nfs::CodeAt<LookupFn>(0x00591d90u)(table, name);
    if (owner == nullptr) {
        return;
    }

    const unsigned count = At<unsigned>(owner, 0x94);
    if (count == 0) {
        return;
    }

    void* const* child = At<void* const*>(owner, 0x90);
    void* chosen = nullptr;
    unsigned remaining = count;
    do {
        void* const item = *child;
        if (At<const void*>(item, 0x10) == key) {
            chosen = item;
        }
        ++child;
        --remaining;
    } while (remaining != 0);

    if (chosen == nullptr) {
        return;
    }
    FEPackage::SetAttachedObject(static_cast<FEPackage*>(owner),
                                 static_cast<FEObject*>(chosen), 1);
}

// Physical row-script entry: ECX=row, one key word, RET4.
void NFS_THISCALL SelectInEveryChild_586760(void* self, const void* key) {
    static_cast<OptionRow*>(self)->SelectScript(reinterpret_cast<unsigned>(key));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00515e90, nfs::frontend::SelectAttachedByKey_515e90);
NFS_DIAGNOSTIC_CODE(0x00515e90, nfs::frontend::SelectAttachedByKey_515e90);
NFS_BIND_CODE(0x00586760, nfs::frontend::SelectInEveryChild_586760);
NFS_DIAGNOSTIC_CODE(0x00586760, nfs::frontend::SelectInEveryChild_586760);
