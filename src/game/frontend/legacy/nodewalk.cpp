#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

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


// Select the matching script and optionally clear its time a second time.
void SelectEntryByKey(void* self, const void* key, char alsoClear) {
    if (self == nullptr) {
        return;
    }
    void* const entry = static_cast<FEObject*>(self)->FindScript(key);
    if (entry == nullptr) {
        return;
    }
    static_cast<FEObject*>(self)->MakeScriptCurrent(entry, 0);
    if (alsoClear != 0) {
        At<int>(entry, 0x10) = 0;
    }
}

void FEObject::SelectScriptByHash(FEObject* object, unsigned hash, unsigned char resetTime) {
    SelectEntryByKey(object, reinterpret_cast<const void*>(hash), static_cast<char>(resetTime));
}

// Sets three bits in a node's flags and recurses into its children, but only
// for a node whose +0x18 is 5. The child count at +0x60 is signed and the
// walk is skipped when it is not positive; the children are a chain at +0x64
// stepping by +0x4, walked exactly that many times without checking for null.
void MarkSubtree(void* node) {
    if (node == nullptr) {
        return;
    }
    At<unsigned>(node, 0x1c) |= 0x2400001u;
    if (At<int>(node, 0x18) != 5) {
        return;
    }
    void* child = At<void*>(node, 0x64);
    int remaining = At<int>(node, 0x60);
    if (remaining <= 0) {
        return;
    }
    do {
        MarkSubtree(child);
        child = At<void*>(child, 0x4);
    } while (--remaining != 0);
}

// The same walk with the flags moved the other way, and one extra condition:
// a node that already carries 0x40 is left alone, itself and its children
// both. Note which bit goes where — 0x2400001 is set above, 0x2400000 is set
// here and bit 0 is cleared, so the two are not each other's inverse.
//
// The original keeps the flag word in ecx and never once touches edx, and its
// caller at 0x0052F350 relies on that: it holds the node it is walking in edx
// across the call and steps to the next one with `mov edx,[edx+4]` on the very
// next instruction. GCC has no reason to leave edx alone -- it takes it for
// the flag word -- so the body goes behind a thunk that stands on edx and puts
// it back. The sister walk MarkSubtree needs no thunk: its original writes edx
// itself, at 0x00514C78.
void ClearSubtreeBody(void* node) {
    if (node == nullptr) {
        return;
    }
    unsigned flags = At<unsigned>(node, 0x1c);
    if ((flags & 0x40u) != 0) {
        return;
    }
    flags &= ~1u;
    flags |= 0x2400000u;
    At<unsigned>(node, 0x1c) = flags;
    if (At<int>(node, 0x18) != 5) {
        return;
    }
    void* child = At<void*>(node, 0x64);
    int remaining = At<int>(node, 0x60);
    if (remaining <= 0) {
        return;
    }
    do {
        ClearSubtreeBody(child);
        child = At<void*>(child, 0x4);
    } while (--remaining != 0);
}

NFS_KEEP_EDX_CDECL(1, ClearSubtree, (void*), ClearSubtreeBody)

void FEObject::HideTree(FEObject* object) {
    MarkSubtree(object);
}

void FEObject::ShowTree(FEObject* object) {
    ClearSubtreeBody(object);
}

void* NFS_THISCALL LookupName(void* self, const char* name) {
    return ScreenPackageStack::FindPackage(static_cast<ScreenPackageStack*>(self), name);
}

void* NFS_THISCALL FindByMatcher(void* self, const void* key);

// The package comes from the current screen stack. The hash is an
// opaque word, including zero; only a missing name or package ends the search early.
FEObject* FEPackage::FindCurrentObjectByHash(const char* name, unsigned hash) {
    if (name == nullptr) {
        return nullptr;
    }
    FEPackage* const owner = ScreenPackageStack::FindCurrentPackage(name);
    if (owner == nullptr) {
        return nullptr;
    }
    return owner->FindObjectByHash(hash);
}

FEObject* FEPackage::FindObjectByHash(unsigned hash) {
    return static_cast<FEObject*>(FindByMatcher(this, reinterpret_cast<const void*>(hash)));
}

FEObject* FEPackage::FindCurrentObjectByHash(const char* name, unsigned hash, FEObjectKind kind) {
    FEObject* const object = FindCurrentObjectByHash(name, hash);
    return object != nullptr && object->kind == static_cast<unsigned>(kind) ? object : nullptr;
}

void* SelectByName(const char* name, const void* key) {
    return FEPackage::FindCurrentObjectByHash(name, reinterpret_cast<unsigned>(key));
}

// 0x005B8550. Search a registry by key. The function itself never touches
// ecx: it builds a 12-byte matcher {vtable 0x008A2CA8, key, result = 0} on
// its stack and calls 0x005B1560, which reads ecx as ITS this -- the caller's
// object rides through untouched, the same register pass-through make livein
// exists for. 0x005B1560 walks the list at [this+0x4C] and the matcher's
// virtual fills the result slot; its boolean answer is dropped here. The
// original wraps the call in an EH frame (handler 0x00873F48) that this
// replacement does not reproduce -- the matcher's virtual compares and never
// throws, but it is a difference and it is stated.
void* NFS_THISCALL FindByMatcher(void* self, const void* key) {
    struct Matcher {
        unsigned vtable;
        const void* key;
        void* found;
    };
    Matcher matcher = {NFS_AT(rdata_008A2CA4, 0x4), key, nullptr};
    static_cast<FEPackage*>(self)->VisitObjects(&matcher);
    return matcher.found;
}

// The static object at 0x009B4C08 and the guard bit that says whether its
// constructor has run. The guard is READ as a byte and WRITTEN as a word —
// the other three bytes of that word belong to other guards, and writing the
// whole word is how the original leaves them: untouched, because the or only
// sets bit zero.
void* SingletonAt9b4c08() {
    if ((Global<unsigned char>(NFS_AT(bss_009B5580)) & 1u) == 0) {
        NFS_OBJ(bss_009B5580) |= 1u;
        ::nfs::CodeAt<void NFS_THISCALL(void*)>(0x0078c5c0u)(
            reinterpret_cast<void*>(NFS_AT_INT(bss_009B4C08)));
    }
    return reinterpret_cast<void*>(NFS_AT_INT(bss_009B4C08));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00514d10, nfs::frontend::SelectEntryByKey);
NFS_DIAGNOSTIC_CODE(0x00514d10, nfs::frontend::SelectEntryByKey);
NFS_BIND_CODE(0x00514c70, nfs::frontend::MarkSubtree);
NFS_DIAGNOSTIC_CODE(0x00514c70, nfs::frontend::MarkSubtree);
NFS_BIND_CODE(0x00514cc0, nfs::frontend::ClearSubtree);
NFS_DIAGNOSTIC_CODE(0x00514cc0, nfs::frontend::ClearSubtree);
NFS_BIND_CODE(0x00516af0, nfs::frontend::LookupName);
NFS_DIAGNOSTIC_CODE(0x00516af0, nfs::frontend::LookupName);
NFS_BIND_CODE(0x00524850, nfs::frontend::SelectByName);
NFS_DIAGNOSTIC_CODE(0x00524850, nfs::frontend::SelectByName);
NFS_BIND_CODE(0x005b8550, nfs::frontend::FindByMatcher);
NFS_DIAGNOSTIC_CODE(0x005b8550, nfs::frontend::FindByMatcher);
NFS_BIND_CODE(0x0078c730, nfs::frontend::SingletonAt9b4c08);
NFS_DIAGNOSTIC_CODE(0x0078c730, nfs::frontend::SingletonAt9b4c08);
