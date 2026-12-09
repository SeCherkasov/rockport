#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/screens/screen_presence.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Seven accessors that all begin the same way: take a screen by name, then
// find one of its entries by key. The prologue is identical in every one of
// them --
//
//     mov eax,[esp+4] ; test ; je out
//     mov ecx,ds:0x91cadc ; push eax ; call 0x516af0
//     test eax,eax ; je out
//     mov ecx,[esp+8] ; push ecx ; mov ecx,eax ; call 0x5b8550
//
// -- and what differs is only what each one asks of the entry it found. The
// two lookups are src/game/frontend/legacy/nodewalk.cpp's LookupName (0x00516AF0)
// and FindByMatcher (0x005B8550); 0x00524850 in that same file is the pair on
// its own, with nothing asked afterwards.
//
// They are written out here rather than as calls to that pair, because the
// pair is not what the original calls: it calls the two helpers directly, and
// a call to 0x00524850 would be a helper the original does not have. That is
// exactly the difference make calls counts.
//
// Every one of them ends on a bare `ret`, so all seven are cdecl and the
// caller clears the stack.

namespace nfs::frontend {

void* NFS_THISCALL LookupName(void* self, const char* name);
void* NFS_THISCALL FindByMatcher(void* self, const void* key);

}  // namespace nfs::frontend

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

// The shared prologue. Null out of either lookup ends the whole thing, and
// both of the original's early exits land on the same `ret`.
void* EntryByNameAndKey(const char* screen, const void* key) {
    if (screen == nullptr) {
        return nullptr;
    }
    void* const owner =
        ::nfs::frontend::LookupName(NFS_OBJ(publishedFrontendController), screen);
    if (owner == nullptr) {
        return nullptr;
    }
    return ::nfs::frontend::FindByMatcher(owner, key);
}

}  // namespace

// Physical cdecl entries for the three kind-filtered lookups.
void* SelectNodeOfKind1_5251a0(const char* screen, const void* key) {
    return FEPackage::FindCurrentObjectByHash(screen, reinterpret_cast<unsigned>(key), FEObjectKind::Image);
}

void* SelectNodeOfKind2_5251e0(const char* screen, const void* key) {
    return FEPackage::FindCurrentObjectByHash(screen, reinterpret_cast<unsigned>(key), FEObjectKind::Text);
}

void* SelectNodeOfKind5_524880(const char* screen, const void* key) {
    return FEPackage::FindCurrentObjectByHash(screen, reinterpret_cast<unsigned>(key), FEObjectKind::Group);
}

// Whether the entry's current child (+0x54) is the one with this key. The
// answer is built in `al` alone -- `mov al,1` against `xor al,al` -- so the
// upper three bytes of eax are whatever the last lookup left there, and a
// `bool` return says exactly that much and no more.
bool CurrentChildHasKey_524a10(const char* screen, const void* key,
                               const void* childKey) {
    void* const entry = EntryByNameAndKey(screen, key);
    if (entry == nullptr) {
        return false;
    }
    void* const current = At<void*>(entry, 0x54);
    if (current == nullptr) {
        return false;
    }
    return At<const void*>(current, 0x30) == childKey;
}

// The same question with one more condition on the child that answered it:
// its +0x10 must not have run past +0xC. Both are read signed -- the original
// branches with `jg` -- and +0x10 is the field MakeEntryCurrent zeroes.
bool CurrentChildHasKeyInRange_524aa0(const char* screen, const void* key,
                                      const void* childKey) {
    void* const entry = EntryByNameAndKey(screen, key);
    if (entry == nullptr) {
        return false;
    }
    void* const current = At<void*>(entry, 0x54);
    if (current == nullptr) {
        return false;
    }
    if (At<const void*>(current, 0x30) != childKey) {
        return false;
    }
    return At<int>(current, 0x10) <= At<int>(current, 0xc);
}

// Store into +0x24 and mark the entry for redraw -- but only when the value
// is not the one already there, which is why the write and the flags go
// together and neither happens on its own.
//
// The bits are 0x2400000, the same two MarkSubtree sets in nodewalk.cpp
// without its bit zero. Only an entry of kind 1 is touched.
void SetKind1Field24_527ee0(const char* screen, const void* key,
                            unsigned value) {
    void* const entry = EntryByNameAndKey(screen, key);
    if (entry == nullptr || At<int>(entry, 0x18) != 1) {
        return;
    }
    if (At<unsigned>(entry, 0x24) == value) {
        return;
    }
    At<unsigned>(entry, 0x24) = value;
    At<unsigned>(entry, 0x1c) |= 0x2400000u;
}

// The prologue followed by nodewalk.cpp's other pair: find the child by key,
// make it current, and clear its +0x10 a second time when the flag says so.
// That is SelectEntryByKey (0x00514D10) done inline -- the original calls
// 0x005B1360 and 0x005B8400 itself and never goes through 0x00514D10.
//
// The flag arrives as a byte: the original reads it `mov al,[esp+0x18]`.
void SelectChildByKey_524920(const char* screen, const void* key,
                             const void* childKey, char alsoClear) {
    void* const entry = EntryByNameAndKey(screen, key);
    if (entry == nullptr) {
        return;
    }
    void* const child = static_cast<::nfs::frontend::FEObject*>(entry)->FindScript(childKey);
    if (child == nullptr) {
        return;
    }
    static_cast<::nfs::frontend::FEObject*>(entry)->MakeScriptCurrent(child, 0);
    if (alsoClear != 0) {
        At<int>(child, 0x10) = 0;
    }
}

void FEPackage::SelectCurrentObjectScript(const char* packageName, unsigned objectHash,
                                          unsigned scriptHash, unsigned char resetTime) {
    SelectChildByKey_524920(packageName, reinterpret_cast<const void*>(objectHash),
                            reinterpret_cast<const void*>(scriptHash),
                            static_cast<char>(resetTime));
}


namespace {
// Both public views use exactly one lookup, with the original branch policy.
FEPackage* FindScreenPresence(void* self, const char* name) {
    if (Global<int>(NFS_AT(bss_0091D218)) > 0) {
        return FEPackageManager::Current()->FindPackage(name);
    }
    FEngine* const engine = At<FEngine*>(self, 0);
    return engine->activePackages.FindByName(name);
}
}  // namespace

bool NFS_THISCALL NameExists_516b50(void* self, const char* name) {
    return FindScreenPresence(self, name) != nullptr;
}

// Native TEST EAX/SETNE AL preserves the lookup's upper 24 bits.
unsigned NFS_THISCALL ReadScreenPresenceWord(void* self, const char* name) {
    FEPackage* const found = FindScreenPresence(self, name);
    const unsigned word = reinterpret_cast<unsigned>(found);
    return (word & 0xffffff00u) | static_cast<unsigned>(found != nullptr);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005251a0, nfs::frontend::SelectNodeOfKind1_5251a0);
NFS_DIAGNOSTIC_CODE(0x005251a0, nfs::frontend::SelectNodeOfKind1_5251a0);
NFS_BIND_CODE(0x005251e0, nfs::frontend::SelectNodeOfKind2_5251e0);
NFS_DIAGNOSTIC_CODE(0x005251e0, nfs::frontend::SelectNodeOfKind2_5251e0);
NFS_BIND_CODE(0x00524880, nfs::frontend::SelectNodeOfKind5_524880);
NFS_DIAGNOSTIC_CODE(0x00524880, nfs::frontend::SelectNodeOfKind5_524880);
NFS_BIND_CODE(0x00524a10, nfs::frontend::CurrentChildHasKey_524a10);
NFS_DIAGNOSTIC_CODE(0x00524a10, nfs::frontend::CurrentChildHasKey_524a10);
NFS_BIND_CODE(0x00524aa0, nfs::frontend::CurrentChildHasKeyInRange_524aa0);
NFS_DIAGNOSTIC_CODE(0x00524aa0, nfs::frontend::CurrentChildHasKeyInRange_524aa0);
NFS_BIND_CODE(0x00527ee0, nfs::frontend::SetKind1Field24_527ee0);
NFS_DIAGNOSTIC_CODE(0x00527ee0, nfs::frontend::SetKind1Field24_527ee0);
NFS_BIND_CODE(0x00524920, nfs::frontend::SelectChildByKey_524920);
NFS_DIAGNOSTIC_CODE(0x00524920, nfs::frontend::SelectChildByKey_524920);
NFS_BIND_CODE(0x00516b50, nfs::frontend::ReadScreenPresenceWord);
NFS_DIAGNOSTIC_CODE(0x00516b50, nfs::frontend::ReadScreenPresenceWord);
