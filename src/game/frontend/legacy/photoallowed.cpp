#include "game/runtime/flow/manager.h"
#include "game/frontend/screens/modal_presentation_state.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/sim/registered_interface.h"
#include "game/frontend/packages/package_manager.h"
#include "game/sim/world.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
bool Test_525b20(unsigned char allow);;
using Test_525b20Fn = bool(unsigned char allow);;
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::camera {
bool NFS_THISCALL HasPositive_4684d0(void* self);
}  // namespace nfs::camera
namespace nfs::frontend {
bool NFS_THISCALL NameExists_516b50(void* self, const char* name);
bool ScreenIsUp_569bb0();
long double NFS_THISCALL RemainingTime_5fe090(void* self);
void* NFS_THISCALL FindByName_5b5b70(void* self, const char* name);
}  // namespace nfs::frontend
namespace nfs::race {
void* NFS_THISCALL FindRecordByPairValue_5e8b20(void* self, const void* wanted);
}  // namespace nfs::race



// 0x00542670, 537 bytes, cdecl, bare `ret` -- three stack words. The
// `push ecx` at 0x00542670 is a local slot, taken back by the `pop ecx` at
// 0x005426E5, 0x00542833 and 0x00542887; the words are read at [esp+0x14]
// (the first, at 0x005426FD), [esp+0x18] (the second, at 0x00542872) and
// [esp+0x10] (the third, a byte, at 0x005426BE). Eight callers.
//
// The answer is a byte, and almost every path answers no. The one yes comes
// out of the tail at 0x00542872: `neg al; sbb eax,eax; inc eax` is
// 0x00525B20's answer turned round -- one when it said zero.
//
// The refusals, in the order the original asks them:
//   0x00542671 -- the word at 0x00925E90 must be six.
//   0x0054267A -- the photo screen must not already be up. Which of the two
//     lookups asks that depends on the counter at 0x0091D218: positive takes
//     the field table (0x00591D90), otherwise the registry at +0xD8 of the
//     host's own first word (0x005B5B70). The name is pushed once, before the
//     branch, and both take it off with their `ret 0x4`.
//   0x005426B1 -- the byte +0x1E of the screen state, but only when the third
//     word is zero as well.
//   0x005426C6 -- 0x00569BB0 answering yes.
//   0x005426CF -- the fade screen being present.
//
// Past those the body walks objects, and a null anywhere along the walk drops
// it into the tail rather than into a refusal. The two walks are picked by
// the word +0x1960 of 0x0091E000: one at 0x00542734 and the other at
// 0x00542835.
//
// The comparison at 0x00542748 is `fcomp ds:0x890968` -- zero -- read with
// mask 0x41 and `jnp`. Of the four outcomes only "less" and "equal" leave one
// bit of the pair set, so only they have odd parity and only they take the
// jump to the refusal; "greater" and "unordered" fall through. That is
// `if (left <= 0.0f) refuse;` written out, unordered included, because `<=`
// is false on a NaN in C++ too. The value comes back in st(0) at full width,
// and the signature says `long double` so that nothing rounds it on the way
// into the comparison the way the original does not.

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

constexpr auto kMode = NFS_DATA_LOCATION(publishedGameFlow, 0x20);
constexpr auto kFieldCount = NFS_DATA_LOCATION(bss_0091D218);
constexpr auto kHost = NFS_DATA_LOCATION(publishedFrontendController);
constexpr auto kScreenState = NFS_DATA_LOCATION(bss_0091CB20);
constexpr auto kSession = [] { return ::nfs::race::PublishedRaceStatus::Address(); };
constexpr auto kSlots = [] { return ::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset); };
constexpr auto kWorld = NFS_DATA_LOCATION(bss_0091CF90);
constexpr auto kSuppress = [] { return NFS_ADDR(::nfs::frontend::PendingInGameDialogRequest()); };
constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);

// 0x005B5B70: thiscall, one stack word, `ret 0x4`. Ours:
// nfs::frontend::FindByName_5b5b70.
using FindFn = void* NFS_THISCALL(void* registry, const char* name);
// 0x00569BB0: cdecl, no arguments. Ours: nfs::frontend::ScreenIsUp_569bb0.
using UpFn = bool();
// 0x00516B50: thiscall, one stack word, `ret 0x4`. Ours:
// nfs::frontend::NameExists_516b50.
using ExistsFn = bool NFS_THISCALL(void* host, const char* name);
// 0x005E8B20: thiscall, one stack word, `ret 0x4`. Ours:
// nfs::race::FindRecordByPairValue_5e8b20.
using RecordFn = void* NFS_THISCALL(void* session, const void* wanted);
// 0x004684D0: thiscall, no stack words. Ours:
// nfs::camera::HasPositive_4684d0.
using PositiveFn = bool NFS_THISCALL(void* self);
// 0x005FE090: thiscall, no stack words, and the answer stays in st(0). Ours:
// nfs::frontend::RemainingTime_5fe090.
using RemainingFn = long double NFS_THISCALL(void* session);
// 0x006E8DF0: cdecl, no arguments, the word at 0x00988E04. Ours:
// nfs::sim::SimulationWorld::UserMode.
// 0x0041EBA0: thiscall, no stack words, bare `ret`. Still the original's.
using OwnerFn = void* NFS_THISCALL(void* self);
// 0x00525B20: cdecl, one stack word. Ours: nfs::frontend::Test_525b20.
// Only al is the answer: the `setne al` path at 0x00525B45 leaves the upper
// bytes of the count at 0x0091CAE4 in eax, and 0x0054287F reads al alone.
using TestFn = bool (unsigned char allow);

// A real table: two dereferences, and the object goes in ecx.
inline void* SlotPointer(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    void* const entry = *reinterpret_cast<void**>(table + offset);
    return reinterpret_cast<void* NFS_THISCALL (*)(void*)>(entry)(object);
}

inline unsigned char SlotByte(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    void* const entry = *reinterpret_cast<void**>(table + offset);
    return reinterpret_cast<unsigned char NFS_THISCALL (*)(void*)>(entry)(
        object);
}

// 0x00542761 and 0x005427B3: the same four bytes, asked the same way.
__attribute__((always_inline)) inline bool AnyFlagRaised(void* record) {
    return At<unsigned char>(record, 0x1e) != 0u ||
           At<unsigned char>(record, 0x1d) != 0u ||
           At<unsigned char>(record, 0x1c) != 0u ||
           At<unsigned char>(record, 0x21) != 0u;
}

}  // namespace

unsigned char AskPhotoAllowed_542670(int slot, unsigned char allow,
                                     unsigned char forced) {
    if (Global<int>(NFS_LOCATION_ADDRESS(kMode)) != 6) {
        return 0u;
    }

    // "InGamePhotoMaster.fng", pushed once at 0x00542681 for whichever of the
    // two lookups runs.
    const char* const photo = reinterpret_cast<const char*>(NFS_AT(rdata_00897420));
    void* found = nullptr;
    if (Global<int>(NFS_LOCATION_ADDRESS(kFieldCount)) > 0) {
        found = ::nfs::frontend::FEPackageManager::Current()->FindPackage(photo);
    } else {
        void* const registry =
            &At<unsigned char>(At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kHost)), 0x0), 0xd8);
        found = ::nfs::Named<FindFn>(&::nfs::frontend::FindByName_5b5b70)(registry, photo);
    }
    if (found != nullptr) {
        return 0u;
    }

    if (At<unsigned char>(Global<void*>(NFS_LOCATION_ADDRESS(kScreenState)), 0x1e) != 0u &&
        forced == 0u) {
        return 0u;
    }
    if (::nfs::Named<UpFn>(&::nfs::frontend::ScreenIsUp_569bb0)()) {
        return 0u;
    }
    if (::nfs::Named<ExistsFn>(&::nfs::frontend::NameExists_516b50)(
            Global<void*>(NFS_LOCATION_ADDRESS(kHost)),
            reinterpret_cast<const char*>(
                NFS_AT(rdata_0089E3A8)))) {  // "FadeScreenNoLoadingBar.fng"
        return 0u;
    }

    // From here a null drops through to the tail; only an explicit test
    // refuses.
    bool refuse = false;
    void* const session = Global<void*>(NFS_LOCATION_ADDRESS(kSession));
    if (session != nullptr) {
        void* const holder =
            Global<void**>(NFS_LOCATION_ADDRESS(kSlots))[static_cast<unsigned>(slot)];
        void* const key = SlotPointer(holder, 0x4);

        void* record = nullptr;
        if (key != nullptr) {
            record = ::nfs::Named<RecordFn>(&::nfs::race::FindRecordByPairValue_5e8b20)(
                Global<void*>(NFS_LOCATION_ADDRESS(kSession)), key);
        }

        if (At<int>(Global<void*>(NFS_LOCATION_ADDRESS(kSession)), 0x1960) == 1) {
            bool settled = false;
            if (::nfs::Named<PositiveFn>(&::nfs::camera::HasPositive_4684d0)(
                    Global<void*>(NFS_LOCATION_ADDRESS(kSession)))) {
                const long double remaining =
                    ::nfs::Named<RemainingFn>(&::nfs::frontend::RemainingTime_5fe090)(
                        Global<void*>(NFS_LOCATION_ADDRESS(kSession)));
                if (remaining <= Global<float>(NFS_LOCATION_ADDRESS(kZero))) {
                    refuse = true;
                    settled = true;
                }
            }

            if (!settled && record != nullptr) {
                bool reachedFlags = true;
                if (AnyFlagRaised(record)) {
                    // 0x0054277D: the other slot is asked the same question.
                    if (::nfs::sim::SimulationWorld::UserMode() != 1u) {
                        refuse = true;
                        settled = true;
                        reachedFlags = false;
                    } else {
                        const unsigned other = slot == 1 ? 0u : 1u;
                        void* const peerHolder = Global<void**>(NFS_LOCATION_ADDRESS(kSlots))[other];
                        void* const peerKey = SlotPointer(peerHolder, 0x4);
                        void* peer = nullptr;
                        if (peerKey != nullptr) {
                            peer = ::nfs::Named<RecordFn>(&::nfs::race::FindRecordByPairValue_5e8b20)(
                                Global<void*>(NFS_LOCATION_ADDRESS(kSession)), peerKey);
                        }
                        if (peer != nullptr && AnyFlagRaised(peer)) {
                            refuse = true;
                            settled = true;
                            reachedFlags = false;
                        }
                    }
                }

                if (!settled && reachedFlags) {
                    // 0x005427CF.
                    const unsigned flags =
                        At<unsigned>(Global<void*>(NFS_LOCATION_ADDRESS(kWorld)), 0x12c);
                    if (((flags >> 3) & 1u) != 0u ||
                        ((flags >> 6) & 1u) != 0u) {
                        void* const owner =
                            ::nfs::CodeAt<OwnerFn>(0x0041eba0u)(record);
                        void* const first = SlotPointer(owner, 0x20);
                        void* const second = SlotPointer(first, 0x20);
                        if (second != nullptr) {
                            void* fetched = nullptr;
                            if (static_cast<::nfs::sim::RegisteredInterface*>(second)->FindAndPublishKey(
                                sim::RegisteredInterface::Key<sim::RegisteredInterface::Kind::Countdown>(), &fetched) != 0u) {
                                if (SlotByte(fetched, 0x8) != 0u &&
                                    Global<unsigned char>(NFS_LOCATION_ADDRESS(kSuppress)) == 0u) {
                                    refuse = true;
                                }
                            }
                        }
                    }
                }
            }
        } else if (key != nullptr) {
            // 0x00542835.
            void* fetched = nullptr;
            if (static_cast<::nfs::sim::RegisteredInterface*>(key)->FindAndPublishKey(
                ::nfs::CodeAddress(0x004040e0u), &fetched) != 0u) {
                void* const first = SlotPointer(fetched, 0xac);
                if (first != nullptr) {
                    void* const second = SlotPointer(first, 0xa0);
                    if (second != nullptr && SlotByte(second, 0x74) != 0u) {
                        refuse = true;
                    }
                }
            }
        }
    }

    if (refuse) {
        return 0u;
    }

    // 0x00542872: the only yes.
    return (::nfs::Named<::nfs::frontend::Test_525b20Fn>(&::nfs::frontend::Test_525b20)(allow) & 0xffu) != 0u ? 0u
                                                                     : 1u;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00542670, nfs::frontend::AskPhotoAllowed_542670);
NFS_DIAGNOSTIC_CODE(0x00542670, nfs::frontend::AskPhotoAllowed_542670);
