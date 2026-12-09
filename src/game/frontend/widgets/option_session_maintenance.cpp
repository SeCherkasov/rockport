#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/widgets/option_scroll_screen.h"
#include "game/net/rooms/lobbycore.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL Refill_554ad0(void* self);
}
namespace nfs::sweep08 {
int NFS_THISCALL FindIndexOf_586cf0(void* self, void* target);
}
namespace nfs::sweep22 {
bool NFS_THISCALL ActivateNth_59b790(void* self, int wanted);
}
namespace nfs::net {
void* NFS_THISCALL Serv_78b6c0(void* self);
}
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

unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}
using QueueTextFn = void NFS_THISCALL(void* self, unsigned key,
                                      const void* text, int a, int b);    // 0x10
using SelfKeyFn = void NFS_THISCALL(void* self, unsigned key);            // 4

// ds:0x0091CADC is the frontend's screen stack; every screen in this band
// reaches it through this one word, and it is the operand of the `mov ecx`
// that precedes each of these calls.
inline void* ScreenStack() {
    return NFS_OBJ(publishedFrontendController);
}

using PostFourFn = int(void*, unsigned, const void*, unsigned);
using NoneFn = void NFS_THISCALL(void*);
}  // namespace

// 0x0054ABA0: synchronize matching session rows and the selected column.
void NFS_THISCALL OptionScrollScreen::SyncSessionSelection(OptionScrollScreen* self, void* wanted) {
    auto* const obj = static_cast<::nfs::frontend::OptionScrollScreen*>(self);

    // Ten rows of three read with a constant trip count: GCC unrolls the
    // pair of loops and writes every step out as its own literal. The
    // original walks the table with `add`, and 0x008F3A2C and 0x008F3A3C
    // are addresses it never names.
    const unsigned* table =
        reinterpret_cast<const unsigned*>(::nfs::Opaque(NFS_AT(data_008F3A24, 0xc)));
    for (int row = 0; row < 10; ++row) {
        const unsigned* entry = table + row * 3;
        for (int column = 1; column <= 3; ++column, ++entry) {
            if (*entry != At<unsigned>(wanted, 0x10)) {
                continue;
            }

            if (row == 0) {
                ScreenEventQueue::QueueForName(
                    reinterpret_cast<const ScreenPackageStack*>(ScreenStack()), 0xc519bfc4u,
                    static_cast<const char*>(static_cast<const void*>(obj->field_10)), -1, 0xff);
            } else {
                void* list = Bytes(self, 0x2c);
                if (row != ::nfs::sweep08::FindIndexOf_586cf0(
                                list, obj->field_58) &&
                    ::nfs::sweep22::ActivateNth_59b790(list, row)) {
                    void* current = At<void*>(list, 0x2c);
                    if (current != nullptr) {
                        ::nfs::CodeAt<SelfKeyFn>(0x00586760u)(current,
                                                                 0x249db7b7u);
                    }
                    obj->RefreshSessionRows();
                }
            }

            if (column != At<int>(self, 0x264)) {
                At<int>(self, 0x264) = column;
                OptionScrollScreen::PublishSessionPosition(self);
            }
        }
    }
}


// 0x00537440: publish session totals after the existing polling interval.
void NFS_THISCALL OptionScrollScreen::PollSessionTotals(OptionScrollScreen* self) {
    auto* const obj = static_cast<::nfs::frontend::OptionScrollScreen*>(self);
    const unsigned now = Global<unsigned>(NFS_AT(publishedWallClockTicks));
    if ((NFS_OBJ(bss_0091CCB4) & 1u) == 0u) {
        NFS_OBJ(bss_0091CCB4) |= 1u;
        NFS_OBJ(bss_0091CCB0) = now;
    }
    if (At<int>(NFS_OBJ(bss_0091CF90, .field_00), 0x19c) < 2) {
        return;
    }
    const int elapsed = static_cast<int>(now - NFS_OBJ(bss_0091CCB0));
    const float waited =
        static_cast<float>(elapsed) * NFS_OBJ(sharedQuarterMillisecond);
    if (!(waited > NFS_OBJ(earlySharedFloatFive))) {
        return;
    }
    void* const session = ::nfs::net::Serv_78b6c0(
        ::nfs::net::LobbyCore::Global());
    if (session != nullptr) {
        ::nfs::frontend::FormatPackageText(
            obj->field_10, 0x04059a9cu,
            reinterpret_cast<const char*>(NFS_AT(rdata_0089C2BC, 0x14)),
            At<unsigned>(session, 0x10) + At<unsigned>(session, 0x08));
        ::nfs::frontend::FormatPackageText(
            obj->field_10, 0x154d771cu,
            reinterpret_cast<const char*>(NFS_AT(rdata_0089C2BC, 0x14)),
            At<unsigned>(session, 0x1c) + At<unsigned>(session, 0x18) +
                At<unsigned>(session, 0x14));
    }
    NFS_OBJ(bss_0091CCB0) = Global<unsigned>(NFS_AT(publishedWallClockTicks));
}


// 0x00554D70: expire the pending session state after its independent interval.
void NFS_THISCALL OptionScrollScreen::PollSessionTimeout(OptionScrollScreen* self) {
    auto* const obj = static_cast<::nfs::frontend::OptionScrollScreen*>(self);
    const unsigned now = Global<unsigned>(NFS_AT(publishedWallClockTicks));
    if ((NFS_OBJ(bss_0091CCBC) & 1u) == 0u) {
        NFS_OBJ(bss_0091CCBC) |= 1u;
        NFS_OBJ(bss_0091CCB8) = now;
    }
    if (At<int>(NFS_OBJ(bss_0091CF90, .field_00), 0x19c) < 2) {
        return;
    }
    if (obj->field_1aa != 1) {
        return;
    }
    const int elapsed = static_cast<int>(now - NFS_OBJ(bss_0091CCB8));
    const float waited =
        static_cast<float>(elapsed) * NFS_OBJ(sharedQuarterMillisecond);
    if (!(waited > NFS_OBJ(sharedFloatThreeQuarters))) {
        return;
    }
    obj->field_1aa = 0;
    NFS_OBJ(bss_0091CCB8) = Global<unsigned>(NFS_AT(publishedWallClockTicks));
    ::nfs::Named<NoneFn>(&::nfs::frontend::Refill_554ad0)(self);
}


}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054aba0, nfs::frontend::OptionScrollScreen::SyncSessionSelection);
NFS_DIAGNOSTIC_CODE(0x0054aba0, nfs::frontend::OptionScrollScreen::SyncSessionSelection);
NFS_BIND_CODE(0x00537440, nfs::frontend::OptionScrollScreen::PollSessionTotals);
NFS_DIAGNOSTIC_CODE(0x00537440, nfs::frontend::OptionScrollScreen::PollSessionTotals);
NFS_BIND_CODE(0x00554d70, nfs::frontend::OptionScrollScreen::PollSessionTimeout);
NFS_DIAGNOSTIC_CODE(0x00554d70, nfs::frontend::OptionScrollScreen::PollSessionTimeout);
