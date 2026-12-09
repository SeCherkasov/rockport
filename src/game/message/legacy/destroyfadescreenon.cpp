#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/message/events/arena_storage.h"
#include "game/sim/interface_index_storage.h"
#include "game/message/names/message_resource_names.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/screen_presence.h"
#include "game/frontend/messages/sms_inbox.h"
#include "game/sim/world.h"
#include "game/attrib/instances/attrib.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/message/legacy/class_008a7b38.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned char AskPhotoAllowed_542670(int slot, unsigned char allow, unsigned char forced);
unsigned BitOfIndex_573020(unsigned index);
}  // namespace nfs::frontend
namespace nfs::file {
void RaiseGlobal_64a7a0(int value);
}  // namespace nfs::file
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



namespace nfs::message {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x00640120. Destructor body, thiscall, no stack words, `ret`; the
// counted deleter in msvc/deletecount.cpp wraps it. Under the class's
// vtable 0x008A685C, and only outside the simulation's user mode
// (0x006E8DF0 answering 0): the first player (slot 0x04 of the head of
// the list at 0x0092D87C when 0x0092D884 counts any, else of null, as
// the original does) is looked up for the components 0x004040E0,
// 0x00403770 and 0x004039E0. With all three found and the second not
// already set (slot 0x0C), the second is set (slot 0x10 with 1), what the
// first answers at slot 0xAC is told at slot 0x50 with 1, and the third
// gets slot 0x0C with 0. The base vtable 0x008A66F8 goes back on every
// path. The EH frame only unwinds.
using RestoreModeFn = unsigned ();
using RestoreFirstFn = void* NFS_THISCALL(void* self);
using RestoreFindFn = void* NFS_THISCALL(void* list, unsigned key);
using RestoreAskFn = unsigned char NFS_THISCALL(void* self);
using RestoreFlagFn = void NFS_THISCALL(void* self, int flag);

void NFS_THISCALL Destroy_640120(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A684C, __builtin_offsetof(::nfs::copy::Rdata_008A684C, field_10));
    if (::nfs::sim::SimulationWorld::UserMode() == 0) {
        void* list = nullptr;
        if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0)
            list = *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
        list = ::nfs::Opaque(list);
        void* const player = Slot<RestoreFirstFn>(list, 0x4)(list);
        if (player != nullptr) {
            void* const body = ::nfs::Named<RestoreFindFn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(player, 0x4), CodeAddress(0x004040e0u));
            if (body != nullptr) {
                void* const input = ::nfs::Named<RestoreFindFn>(&::nfs::stl::SortedFindValue8)(
                    At<void*>(player, 0x4), CodeAddress(0x00403770u));
                void* const other = input == nullptr
                    ? nullptr
                    : ::nfs::Named<RestoreFindFn>(&::nfs::stl::SortedFindValue8)(
                          At<void*>(player, 0x4), CodeAddress(0x004039e0u));
                if (input != nullptr && other != nullptr &&
                    Slot<RestoreAskFn>(input, 0xc)(input) == 0) {
                    Slot<RestoreFlagFn>(input, 0x10)(input, 1);
                    void* const part =
                        Slot<RestoreFirstFn>(body, 0xac)(body);
                    if (part != nullptr)
                        Slot<RestoreFlagFn>(part, 0x50)(part, 1);
                    Slot<RestoreFlagFn>(other, 0xc)(other, 0);
                }
            }
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}
// 0x00631420. Constructor, thiscall, one stack word, `ret 0x4`, answers
// self. Size 0x10 at +4, vtable 0x008A7B38, the word at +8. When
// 0x00542670(0, 1, 0) answers nonzero, a 0x10-byte event is carved from
// the arena at 0x00920390 (vtable 0x008A7590, 8, byte 1), the joyport
// byte at [[0x0091CF90]+0xC] is mapped (0x00573020), and unless the
// package 0x0089F1C0 is already up (0x00516B50) it is queued (0x005257F0)
// with the message from 0x0056D720 when the word is above -1, else 0.
using Ctor631420QueueFn = void NFS_THISCALL(void* fe, const char* name,
                                            void* message, int param,
                                            int extra);

void* NFS_THISCALL Construct_631420(void* self, int index) {
    auto* const obj = static_cast<Class_008A7B38*>(self);
    obj->field_4 = 0x10u;
    obj->field_0 = NFS_AT(rdata_008A7B00, 0x38);
    obj->field_8 = index;
    if (::nfs::frontend::AskPhotoAllowed_542670(0, 1, 0) == 0) return self;
    unsigned char* const event = Global<unsigned char*>(::nfs::message::EventArenaCursorAddress());
    Global<unsigned char*>(::nfs::message::EventArenaCursorAddress()) = event + 0x10;
    if (event != nullptr) {
        At<unsigned>(event, 0x4) = 0x10u;
        At<unsigned>(event, 0x0) = NFS_AT(rdata_008A7584, __builtin_offsetof(::nfs::copy::Rdata_008A7584, field_0C));
        At<unsigned>(event, 0x8) = 0x8u;
        At<unsigned char>(event, 0xc) = 1;
    }
    const int param = ::nfs::frontend::BitOfIndex_573020(static_cast<unsigned>(
        At<signed char>(NFS_OBJ(bss_0091CF90, .field_00), 0xc)));
    const char* const name = ::nfs::message::resource_names::SmsMailboxesPackage();
    const int messageIndex = obj->field_8;
    ::nfs::frontend::SmsRecord* message = nullptr;
    if (messageIndex > -1) {
        void* const career = At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10);
        auto* const inbox = reinterpret_cast<::nfs::frontend::SmsInbox*>(
            static_cast<unsigned char*>(career) + 0xa8);
        message = inbox->Find(static_cast<unsigned>(messageIndex));
    }
    if (!::nfs::frontend::NameExists_516b50(NFS_OBJ(publishedFrontendController), name))
        ::nfs::frontend::ScreenPackageStack::PushAs<Ctor631420QueueFn>(NFS_OBJ(publishedFrontendController),
                                               name, message, param, 0);
    return self;
}

}  // namespace nfs::message

NFS_BIND_CODE(0x00640120, nfs::message::Destroy_640120);
NFS_DIAGNOSTIC_CODE(0x00640120, nfs::message::Destroy_640120);
NFS_BIND_CODE(0x00631420, nfs::message::Construct_631420);
NFS_DIAGNOSTIC_CODE(0x00631420, nfs::message::Construct_631420);
