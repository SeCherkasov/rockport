#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/widgets/feobject.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// RefreshTrackedEntry, zFe.obj.

namespace nfs::sweep07 {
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

}  // namespace nfs::sweep07

// Already ours, reached by name. The six live in nfs::unknown
// (frontend/nodewalk.cpp), so that is where they are declared: the mangled name
// carries the namespace, and a declaration in ours would name a function that
// nothing defines.
namespace nfs::frontend {
void* NFS_THISCALL LookupName(void* self, const char* name);
void* NFS_THISCALL FindByMatcher(void* self, const void* key);
}  // namespace nfs::frontend

namespace nfs::sweep07 {using ::nfs::frontend::FindByMatcher;
using ::nfs::frontend::LookupName;
}  // namespace nfs::sweep07

namespace nfs::sweep07 {
// 0x005392B0 / 0x00539380. `kind` (the one stack argument) selects a matcher
// hash out of a fixed 4-entry table -- the original neither declares nor
// checks that `kind` stays inside it. When `kind == 1` the function is a
// no-op. Otherwise it looks the object's +0x10 name up in the 0x91CADC
// registry, matches it, and if the matched record's +0x54 chases to a
// record whose +0x30 already carries this instantiation's hash and whose
// +0x10 <= +0xc (already caught up), it returns early. Otherwise it repeats
// the same lookup and, this time, activates the KindHash entry through
// FindEntryByKey/MakeEntryCurrent -- the same pair frontend/nodewalk.cpp's
// SelectEntryByKey already wraps, inlined here because the object the
// lookup starts from is not `self` by the time this runs (the second
// FindByMatcher's result replaces it, exactly as in the original).
template <unsigned KindHash>
void NFS_THISCALL RefreshTrackedEntry(void* self, unsigned kind) {
    if (kind == 1u) {
        return;
    }

    // The original lays the four words out at [esp+0x8..0x14] and reads
    // `[esp+edi*4+0x4]`, which is one slot lower: kind 2 takes 0xFD943F3F,
    // kind 3 takes 0xFD943F40, kind 4 takes 0xFD943F41. Indexed by `kind`
    // straight, kind 4 would read one word past the array.
    static const unsigned kMatcherKeys[4] = {0x0u, 0xfd943f3fu, 0xfd943f40u,
                                              0xfd943f41u};
    const unsigned matcherKey = kMatcherKeys[kind - 1u];

    void* const name = At<void*>(self, 0x10);
    if (name != nullptr) {
        void* const found = LookupName(NFS_OBJ(publishedFrontendController),
                                       static_cast<const char*>(name));
        if (found != nullptr) {
            void* const matched =
                FindByMatcher(found, reinterpret_cast<const void*>(matcherKey));
            if (matched != nullptr) {
                void* const record = At<void*>(matched, 0x54);
                if (record != nullptr && At<unsigned>(record, 0x30) == KindHash &&
                    At<int>(record, 0x10) <= At<int>(record, 0xc)) {
                    return;
                }
            }
        }
    }

    void* const name2 = At<void*>(self, 0x10);
    if (name2 == nullptr) {
        return;
    }
    void* const found2 = LookupName(NFS_OBJ(publishedFrontendController),
                                    static_cast<const char*>(name2));
    if (found2 == nullptr) {
        return;
    }
    void* const target =
        FindByMatcher(found2, reinterpret_cast<const void*>(matcherKey));
    if (target == nullptr) {
        return;
    }
    void* const entry =
        static_cast<::nfs::frontend::FEObject*>(target)->FindScript(reinterpret_cast<const void*>(KindHash));
    if (entry == nullptr) {
        return;
    }
    static_cast<::nfs::frontend::FEObject*>(target)->MakeScriptCurrent(entry, 0);
    At<unsigned>(entry, 0x10) = 0;
}

}  // namespace nfs::sweep07

NFS_BIND_CODE(0x005392b0, nfs::sweep07::RefreshTrackedEntry<0x0016a259u>);
NFS_DIAGNOSTIC_CODE(0x005392b0, nfs::sweep07::RefreshTrackedEntry<0x0016a259u>);
NFS_BIND_CODE(0x00539380, nfs::sweep07::RefreshTrackedEntry<0x001ca7c0u>);
NFS_DIAGNOSTIC_CODE(0x00539380, nfs::sweep07::RefreshTrackedEntry<0x001ca7c0u>);
