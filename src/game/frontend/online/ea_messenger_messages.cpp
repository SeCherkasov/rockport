#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/online/online_contact_ui_state.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/engine/fengine.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/online/ea_messenger.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL AnnounceFour_572ed0(void* self);
void NFS_THISCALL SettleOptionRowWidgets_54bd20(void* self);
void* FieldOfNamed_591e90(const char* name);
void* SingletonAt9b4c08();
void ShowMessengerSearchError(const char*, unsigned);
}  // namespace nfs::frontend
namespace nfs::sweep48 {
void NFS_THISCALL ScrollThenApply_557280(void* self, int direction);
}  // namespace nfs::sweep48

namespace nfs::frontend {
using Edited514130Fn = const char* NFS_THISCALL(void* self);
using Length514130Fn = int(const char* text);
bool OnlineEAMessenger::ValidateSearch() {

    if (::nfs::CodeAt<Length514130Fn>(0x00460c50u)(
            ::nfs::CodeAt<Edited514130Fn>(0x00586550u)(this)) >= 3 &&
        *::nfs::CodeAt<Edited514130Fn>(0x00586550u)(this) != ' ') {
        return true;
    }
    ShowMessengerSearchError(reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)), 0xd1f8f281u);
    return false;

}

namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

using SelfFn = void NFS_THISCALL(void*);


using PopFn = void NFS_THISCALL(void*, int);

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

using ShowWithFn = void NFS_THISCALL(void*, const char*, void*, int, int);

using ByNameFn = void*(const char*);

using ByteArgFn = void NFS_THISCALL(void*, int);
using WordArgFn = void NFS_THISCALL(void*, void*);

using LiveFn = void*();


inline long double Wide(int value) { return value; }

inline void WalkRoomRows_561f30(unsigned key) {
    void* const room = Global<void*>(NFS_AT(publishedFrontendController));
    const unsigned head =
        reinterpret_cast<unsigned>(At<void*>(room, 0)) + 0xd8u;
    if (head == 0) {
        return;
    }
    void* entry = At<void*>(reinterpret_cast<void*>(head), 8);
    while (entry != nullptr) {
        static_cast<::nfs::frontend::FEngine*>(At<void*>(room, 0))->QueueMessage(
            reinterpret_cast<void*>(key), nullptr, entry, reinterpret_cast<void*>(0xffffffffu),
            nullptr);
        entry = At<void*>(entry, 4);
    }
}

}  // namespace

void OnlineEAMessenger::Notify(volatile unsigned* arguments) {
    auto* const fields = static_cast<volatile OnlineEAMessenger*>(this);
    void* const self = this;
    const unsigned message = arguments[0];

    if (message == 0xd15c04ecu) {
        ::nfs::frontend::ScreenPackageStack::PopAs<PopFn>(Global<void*>(NFS_AT(publishedFrontendController)), 1);
        return;
    }

    // While the byte at 0x0091D261 stands, only three of the messages are
    // looked at at all.
    if (Global<unsigned char>(NFS_AT(bss_0091D261)) != 0 && message != 0xc98356bau &&
        message != 0xe1fde1d1u && message != 0x4fbee42au) {
        return;
    }

    if (message == 0x0c407210u || message == 0x406415e3u) {
        if (::nfs::Named<ByNameFn>(&::nfs::frontend::FieldOfNamed_591e90)(Text(NFS_AT(friendDialoguePackageName))) !=
            nullptr) {
            return;
        }
        Invite(0);
        return;
    }

    if (message == 0x64u) {
        Invite(1);
        return;
    }

    if (message == 0x1c6d9c35u) {
        Search(reinterpret_cast<const char*>(&NFS_OBJ(bss_0091CA9C, .prefix)));
        fields->searchDialogOpen = 0;
        return;
    }

    if (message == 0x35f8620bu) {
        unsigned announce = 1;
        RebuildRoster(announce);
        ::nfs::Named<SelfFn>(&::nfs::frontend::AnnounceFour_572ed0)(self);
        return;
    }

    if (message == 0x4fbee42au) {
        fields->shownOnReturn = 1;
        fields->returnPending = 1;
        return;
    }

    if (message == 0x5073ef13u) {
        fields->category = __builtin_bit_cast(int, static_cast<unsigned>(fields->category) - 1u);
        if (fields->category < 0) {
            fields->category = 4;
        }
        unsigned announce = 1;
        RebuildRoster(announce);
        return;
    }

    if (message == 0x72619778u) {
        ::nfs::Named<ByteArgFn>(&::nfs::sweep48::ScrollThenApply_557280)(self, -1);
        return;
    }

    if (message == 0x7a548b3fu) {
        if (fields->visibleCount == 0) {
            return;
        }
        ::nfs::Named<SelfFn>(&::nfs::frontend::SettleOptionRowWidgets_54bd20)(self);
        return;
    }

    if (message == 0x911ab364u) {
        ::nfs::frontend::FEPackage::SelectCurrentObjectScript(fields->base.packageName, 0x47ff4e7cu, 0xde6eff34u, 1);
        fields->returnPending = 1;
        return;
    }

    if (message == 0x911c0a4bu) {
        ::nfs::Named<ByteArgFn>(&::nfs::sweep48::ScrollThenApply_557280)(self, 1);
        return;
    }

    if (message == 0x9803f6e2u) {
        ApplyMouseChoice();
        return;
    }

    if (message == 0xc519bfc3u) {
        // 0x00562104: mask 0x5 with `jnp`, so the branch that leaves is the
        // plain `less` and nothing else -- an unordered compare stays.
        const long double spread =
            Wide(Global<int>(NFS_AT(publishedWallClockTicks))) * Global<const float>(NFS_AT(sharedQuarterMillisecond)) -
            Wide(Global<int>(NFS_AT(bss_0091D4A8))) * Global<const float>(NFS_AT(sharedQuarterMillisecond));
        if (spread < Global<const float>(NFS_AT(data_008F42C0))) {
            return;
        }
        if (fields->searchDialogOpen != 0) {
            return;
        }
        fields->searchDialogOpen = 1;
        // 0x0056211D: the original writes over its own four incoming words and
        // jumps into 0x005257F0, which takes and clears the same four.
        arguments[3] = 0;
        arguments[2] = 0;
        arguments[1] = 0;
        arguments[0] = NFS_AT(rdata_0089F170);
        ::nfs::frontend::ScreenPackageStack::PushAs<ShowWithFn>(Global<void*>(NFS_AT(publishedFrontendController)),
            reinterpret_cast<const char*>(arguments[0]), reinterpret_cast<void*>(arguments[1]),
            arguments[2], arguments[3]);
        return;
    }

    if (message == 0xc9d30688u) {
        fields->searchDialogOpen = 0;
        return;
    }

    if (message == 0xd9feec59u) {
        const int next = __builtin_bit_cast(int, static_cast<unsigned>(fields->category) + 1u);
        fields->category = next;
        if (next > 4) {
            fields->category = 0;
        }
        unsigned announce = 1;
        RebuildRoster(announce);
        return;
    }

    if (message == 0xda5b8712u) {
        if (ValidateSearch()) {
            Search(base.GetEditedString());
        }
        fields->searchDialogOpen = 0;
        return;
    }

    if (message != 0xc98356bau) {
        return;
    }

    CountOnline();

    // 0x00562173: mask 0x41 with `jne` past the block, so the block belongs to
    // the ordered greater case.
    const long double age =
        Wide(__builtin_bit_cast(int, static_cast<unsigned>(Global<int>(NFS_AT(publishedWallClockTicks))) - static_cast<unsigned>(fields->refreshTick))) *
        Global<const float>(NFS_AT(sharedQuarterMillisecond));
    if (age > Global<const float>(NFS_AT(sharedGeneralHalf))) {
        if (At<int>(::nfs::Named<LiveFn>(&::nfs::frontend::SingletonAt9b4c08)(), 0xfc) == 1) {
            fields->refreshTick = Global<int>(NFS_AT(publishedWallClockTicks));
            ::nfs::Named<SelfFn>(&::nfs::frontend::SettleOptionRowWidgets_54bd20)(self);
        }
    }

    if (fields->refreshPending != 0) {
        Global<unsigned>(NFS_ADDR(::nfs::frontend::OnlineContactUiState::RefreshPending())) = 0;
        fields->refreshPending = 0;
    }
    if (Global<unsigned>(NFS_ADDR(::nfs::frontend::OnlineContactUiState::RefreshPending())) != 0) {
        unsigned announce = 1;
        RebuildRoster(announce);
        fields->refreshPending = 1;
    }
    if (fields->returnPending == 0) {
        return;
    }

    const unsigned char shown = fields->shownOnReturn;
    fields->returnPending = 0;
    void* const stack = Global<void*>(NFS_AT(publishedFrontendController));
    if (shown != 0) {
        const unsigned head =
            reinterpret_cast<unsigned>(At<void*>(stack, 0)) + 0xd8u;
        void* const first =
            head == 0 ? nullptr
                      : At<void*>(reinterpret_cast<void*>(head), 8);
        // 0x005621FB: the null of the failing branch is read through all the
        // same, so the barrier is the one the tree keeps for that.
        ::nfs::CodeAt<WordArgFn>(0x00525a70u)(
            stack, At<void*>(::nfs::Opaque(first), 0xc));
        WalkRoomRows_561f30(0xf764cbe7u);
    } else {
        ::nfs::frontend::ScreenPackageStack::PopAs<PopFn>(stack, 1);
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(Global<void*>(NFS_AT(publishedFrontendController))), 0x0b1fb0b6u,
            Text(NFS_AT(rdata_0089AE0C)), -1, 0xff);
    }
    WalkRoomRows_561f30(0x5d1a570fu);

}
} // namespace nfs::frontend
