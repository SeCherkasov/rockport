#include "game/runtime/flow/manager.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/input/joy_input.h"
#include "game/message/events/original_event_tables.h"
#include "game/message/events/arena_storage.h"
#include "game/frontend/screens/screen_presence.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/settings/player_settings_row.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/audio/nis/sound_channel_flags.h"
#include "core/field.h"
#include "game/frontend/input/action_queue_channels.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/message/legacy/efadescreenoff.h"
#include "game/message/legacy/epause.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::init {
void* NFS_THISCALL Construct_621e80(void* self, unsigned value);
}  // namespace nfs::init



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

// 0x0062C810. Thiscall (self), bare `ret`: an event's destructor that,
// between its own table (0x008A6C34) and the base's (0x008A66F8), settles
// the package named at 0x00897404. When it is pushed, object 0x027FF2DC
// takes script +0x08 (0x00524920, flag 1) where that is 0x0016A259 and the
// object runs 0xD42290DD, or where it is 0x014035FB, 0x0161A918 or
// 0x01767F7E and the object runs 0x5079C8F8. In state 3 of 0x00925E90 the
// input channel 4 of 0x0091CAD0 is opened unless open already (0x00514AE0,
// 0x00514A70 with 1). A 0x10-byte notice from the frame arena at
// 0x00920390 (table 0x008A7590, size 0x10, code 0x0B, flag clear) is
// posted, and sound control 0x0E is released under the name at
// 0x008A6C3C (0x004B9080).
using ScriptIsSetFn = unsigned char(const char* package, unsigned object,
                                    unsigned script);
using ScriptOpenFn = void NFS_THISCALL(void* self, int channel, int flag);

void NFS_THISCALL Destroy_62c810(void* self) {
    auto* const obj = static_cast<::nfs::message::EFadeScreenOff*>(self);
    const char* const package = reinterpret_cast<const char*>(NFS_AT(rdata_00897404));
    obj->field_0 = NFS_AT(fadeScreenOffEventDispatch);
    if (NameExists_516b50(NFS_OBJ(publishedFrontendController), package)) {
        if (::nfs::CodeAt<ScriptIsSetFn>(0x00524a10u)(package, 0x027ff2dcu,
                                               0xd42290ddu) != 0 &&
            obj->field_8 == 0x0016a259u) {
            ::nfs::frontend::FEPackage::SelectCurrentObjectScript(package, 0x027ff2dcu, 0x0016a259u, 1);
        } else {
            const unsigned script = obj->field_8;
            if ((script == 0x014035fbu || script == 0x0161a918u ||
                 script == 0x01767f7eu) &&
                ::nfs::CodeAt<ScriptIsSetFn>(0x00524a10u)(package, 0x027ff2dcu,
                                                   0x5079c8f8u) != 0) {
                ::nfs::frontend::FEPackage::SelectCurrentObjectScript(package, 0x027ff2dcu, obj->field_8, 1);
            }
        }
    }
    if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 3 &&
        !ActionQueueChannels::IsEnabled(
            reinterpret_cast<ActionQueueChannels*>(CurrentJoyInputSlot()), 4)) {
        ::nfs::CodeAt<ScriptOpenFn>(0x00514a70u)(CurrentJoyInputSlot(), 4, 1);
    }
    unsigned char* const notice = Global<unsigned char*>(::nfs::message::EventArenaCursorAddress());
    Global<unsigned char*>(::nfs::message::EventArenaCursorAddress()) = notice + 0x10;
    if (notice != nullptr) {
        At<unsigned>(notice, 0x4) = 0x10u;
        At<unsigned>(notice, 0x0) = NFS_AT(rdata_008A7584, 0xc);
        At<unsigned>(notice, 0x8) = 0xbu;
        At<unsigned char>(notice, 0xc) = 0;
    }
    ::nfs::audio::SoundChannelFlags::Apply(
        0, 0xe, reinterpret_cast<const char*>(NFS_AT(rdata_008A6C3C)));
    obj->field_0 = NFS_AT(rdata_008A66F8);
}
// 0x0062F220. Thiscall (self), bare `ret`: an event's destructor that,
// between its own table (0x008A7110) and the base's (0x008A66F8), pushes
// the package named at 0x00897464. A port of -1 at +0x08 becomes zero.
// Unless +0x0C is 1, 0x00542670 must accept the port (with 1 and 0); the
// package must not be pushed already (0x00516B50 on 0x0091CADC). A fade
// on screen (0x00569BB0) is ended by a 0x10-byte EFadeScreenOff from the
// frame arena at 0x00920390 (0x00621E80, 0x014035FB). The port goes to
// 0x005102F0, the last button of the package is set with bit 0x10 of
// +0x12C of 0x0091CF90 raised and again with it cleared, and the package
// is queued (0x005257F0) with +0x0C and the joy parameter of the port's
// byte at +0x0C of 0x0091CF90 (0x00573020; zero becomes 0xFF).
using PushAcceptFn = unsigned char(int port, int first, int second);
using PushFadeOnFn = unsigned char();
using PushFadeOffFn = void* NFS_THISCALL(void* self, unsigned message);
using PushButtonFn = void(const char* name, int button);
using PushJoyFn = int(int port);
using PushQueueFn = void NFS_THISCALL(void* engine, const char* name,
                                      int mode, int param, int last);

void NFS_THISCALL Destroy_62f220(void* self) {
    auto* const obj = static_cast<::nfs::message::EPause*>(self);
    const char* const package = reinterpret_cast<const char*>(NFS_AT(rdata_00897464));
    obj->field_0 = NFS_AT(rdata_008A70F8, 0x18);
    if (At<int>(self, 0x8) == -1) {
        At<int>(self, 0x8) = 0;
    }
    if (At<int>(self, 0xc) == 1 ||
        ::nfs::CodeAt<PushAcceptFn>(0x00542670u)(At<int>(self, 0x8), 1, 0) != 0) {
        if (!NameExists_516b50(NFS_OBJ(publishedFrontendController), package)) {
            if (::nfs::CodeAt<PushFadeOnFn>(0x00569bb0u)() != 0) {
                void* const event = Global<unsigned char*>(::nfs::message::EventArenaCursorAddress());
                Global<unsigned char*>(::nfs::message::EventArenaCursorAddress()) =
                    static_cast<unsigned char*>(event) + 0x10;
                if (event != nullptr) {
                    ::nfs::Named<PushFadeOffFn>(&::nfs::init::Construct_621e80)(event, 0x014035fbu);
                }
            }
            SelectSettingsPlayer(At<int>(self, 0x8));
            At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c) |= 0x10u;
            ::nfs::CodeAt<PushButtonFn>(0x00571eb0u)(package, 0);
            At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c) &= ~0x10u;
            ::nfs::CodeAt<PushButtonFn>(0x00571eb0u)(package, 0);
            int param = ::nfs::CodeAt<PushJoyFn>(0x00573020u)(
                At<signed char>(Global<unsigned char*>(NFS_AT(bss_0091CF90)),
                                At<int>(self, 0x8) + 0xc));
            if (param == 0) {
                param = 0xff;
            }
            ::nfs::frontend::ScreenPackageStack::PushAs<PushQueueFn>(NFS_OBJ(publishedFrontendController),
                                             package, At<int>(self, 0xc),
                                             param, 0);
        }
    }
    obj->field_0 = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0062c810, nfs::frontend::Destroy_62c810);
NFS_DIAGNOSTIC_CODE(0x0062c810, nfs::frontend::Destroy_62c810);
NFS_BIND_CODE(0x0062f220, nfs::frontend::Destroy_62f220);
NFS_DIAGNOSTIC_CODE(0x0062f220, nfs::frontend::Destroy_62f220);
