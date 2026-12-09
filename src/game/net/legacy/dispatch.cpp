#include "game/net/rooms/request_storage.h"
#include "game/race/session/runtime_launch_options.h"
#include "game/text/locale_tags.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "game/net/legacy/message_record_queue.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "game/frontend/online/onlineracer.h"
#include "game/frontend/legacy/frontendrecordprefixes.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/race/racers/racerslot.h"
#include "core/original_data/location.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::file {
void NFS_THISCALL MakeHeader(void* self, const void* record, int payload);
}  // namespace nfs::file



namespace nfs::net {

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

// 0x0045D150. Thiscall (self, message), `ret 0x4`. The message is a 0x1C-byte
// header -- total length in the halfword at +0x00, kind at +0x02, channel at
// +0x03 -- and its payload. Kind 0 hands the payload to the channel's handler
// at +0xD0 (cdecl payload, length; with a third, zero word when the channel's
// byte at +0x50 is 1, and not at all for any other non-zero byte). Kind 1
// asks the handler the same way, with a 0x7FC-byte reply whose payload the
// handler may fill when the byte is set, and hands the reply built from the
// answer (-4 with no handler) to slot +0x08. Kind 2 is an answer coming back:
// the payload length at +0x18 is copied to the buffer at +0x10 and stored at
// the word +0x14 points to.
using TwoWordHandlerFn = int(const void* payload, int length);
using ThreeWordHandlerFn = int(const void* payload, int length, void* reply);
using BuildReplyFn = void NFS_THISCALL(void* reply, const void* request,
                                       int status);
using SendReplyFn = void NFS_THISCALL(void* self, void* reply);

__attribute__((noipa)) void NFS_THISCALL DispatchMessage(
    MessageRecordQueue* self, unsigned char* message) {
    unsigned char reply[0x7fc];
    const unsigned channel = message[0x3];
    const int length = *reinterpret_cast<unsigned short*>(message) - 0x1c;
    unsigned char* const payload = message + 0x1c;
    if (message[0x2] == 0) {
        const unsigned char mode = At<unsigned char>(self, 0x50u + channel);
        void* const handler = At<void*>(self, 0xd0u + channel * 4u);
        if (mode == 0 && handler != nullptr) {
            reinterpret_cast<TwoWordHandlerFn*>(handler)(payload, length);
            return;
        }
        if (mode == 1 && At<void*>(self, 0xd0u + channel * 4u) != nullptr) {
            reinterpret_cast<ThreeWordHandlerFn*>(
                At<void*>(self, 0xd0u + channel * 4u))(payload, length,
                                                       nullptr);
        }
        return;
    }
    if (message[0x2] == 1) {
        void* const handler = At<void*>(self, 0xd0u + channel * 4u);
        int status;
        if (handler == nullptr) {
            status = -4;
        } else if (At<unsigned char>(self, 0x50u + channel) == 0) {
            reinterpret_cast<TwoWordHandlerFn*>(handler)(payload, length);
            status = 0;
        } else {
            status = reinterpret_cast<ThreeWordHandlerFn*>(handler)(
                payload, length, reply + 0x1c);
        }
        ::nfs::Named<BuildReplyFn>(&::nfs::file::MakeHeader)(reply, message, status);
        Slot<SendReplyFn>(self, 0x8u)(self, reply);
        return;
    }
    if (message[0x2] == 2) {
        const short bytes = At<short>(message, 0x18u);
        if (bytes > 0) {
            ::nfs::CopyBlock(At<void*>(message, 0x10u), payload,
                             static_cast<unsigned>(bytes));
        }
        *At<int*>(message, 0x14u) = At<short>(message, 0x18u);
    }
}

// 0x0045D280. Dispatch can add records or try to drain this queue again.
int NFS_THISCALL MessageRecordQueue::Drain(MessageRecordQueue* queue) {
    if (queue->dispatching != 0) return 0;

    int handled = 0;
    for (;;) {
        const int slot = queue->readIndex % queue->recordCount;
        auto* const record = queue->records + slot * recordBytes;
        auto& length = At<unsigned short>(record, 0);
        if (length == 0) return handled;

        ++queue->readIndex;
        ++handled;
        queue->dispatching = 1;
        DispatchMessage(queue, record);
        queue->dispatching = 0;
        length = 0;
    }
}

// 0x007969C0 and 0x00796AE0: one member twice, apart only in the key the
// name goes under ("MAIL" at 0x008B6EEC, "NAME" at 0x008B4CBC). Stdcall
// (name, first, second), `ret 0xc`. Under the lock at 0x009B441C and the
// critical section at 0x009B4438, an empty or missing name answers -1;
// otherwise a 0x100-byte request of key, FROM and LANG (the last two only
// when known) is queued on the service with the tag "tsol" and the handler
// at 0x00794FF0, and the queue's answer comes back.
using LockFn = void NFS_THISCALL(void* lock);
using SectionFn = void NFS_STDCALL(void* section);

template <auto Key>
int NFS_STDCALL QueueNamed_7969c0(const char* name, void* first,
                                  void* second) {
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
    ::nfs::platform::InterlockedIncrement(reinterpret_cast<void*>(NFS_AT(lobbyRequestCounter)));
    if (name == nullptr || *name == '\0') {
        ::nfs::platform::InterlockedDecrement(reinterpret_cast<void*>(NFS_AT(lobbyRequestCounter)));
        ::nfs::thread::SystemMutex::Unlock(
            reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
        return -1;
    }
    char text[0x100];
    text[0] = '\0';
    ::nfs::ZeroWordsBlock(text + 1, 0x3fu);
    text[0xfd] = '\0';
    text[0xfe] = '\0';
    text[0xff] = '\0';
    ::nfs::net::PutEscapedParameter(
        text, 0x100, reinterpret_cast<const char*>(Key.Address()), name);
    if (::nfs::text::LocaleTags::RegionOverrideOrDefault() != nullptr) {
        ::nfs::net::PutEscapedParameter(
            text, 0x100, reinterpret_cast<const char*>(NFS_AT(rdata_008B6DE0)),
            ::nfs::text::LocaleTags::RegionOverrideOrDefault());
    }
    if (::nfs::text::LocaleTags::Language() != nullptr) {
        ::nfs::net::PutEscapedParameter(
            text, 0x100, reinterpret_cast<const char*>(NFS_AT(rdata_008B6DD8)),
            ::nfs::text::LocaleTags::Language());
    }
    const int answer = ::nfs::net::PendingRequestList::AllocateAndLink(
        ::nfs::net::LobbyCore::Global(),
        0x6c6f7374u, text,
        reinterpret_cast<unsigned>(&::nfs::net::LobbyCore::CompletePendingRequest), nullptr, reinterpret_cast<unsigned>(first), reinterpret_cast<unsigned>(second), 0);
    ::nfs::platform::InterlockedDecrement(reinterpret_cast<void*>(NFS_AT(lobbyRequestCounter)));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
    return answer;
}
// 0x00741690. Thiscall (self, slot, writer), `ret 0x8`: puts one player's
// car into the bit stream. The player is the word at +0x08 + slot * 4; its
// name at +0x1156 goes first (0x0078A4F0). The car name is the text at
// 0x008F86A8 when 0x00926064 is set and the text is not empty; otherwise it
// is the local profile's (0x0056DBE0 entry 0xB, its +0x10 handle looked up in
// the car table at +0x414 of +0x10 of 0x0091CF90), and that car's
// customisation, when there is one, is copied (0x66 words) to +0xFAC and
// flagged at +0xFA8. The name's key lands at +0xFA4 and is written as four
// bytes, the flag as one bit, and the customisation, when flagged, as 0x198
// bytes.
using PlayerEntryFn = void* NFS_THISCALL(void* self, unsigned index);
using PlayerCarFn = void* NFS_THISCALL(void* table, unsigned handle);
using PlayerCarNameFn = const char* NFS_THISCALL(void* car);
using PlayerKeyFn = unsigned(const char* text);

void NFS_THISCALL WritePlayerCar_741690(void* self, int slot, void* writer) {
    if (static_cast<unsigned>(slot) >= 4u) {
        return;
    }
    unsigned char* const player =
        static_cast<unsigned char*>(::nfs::race::RacerSlotAtIndex(
            self, static_cast<unsigned>(slot)));
    if (player == nullptr) {
        return;
    }
    auto* const racer = reinterpret_cast<::nfs::frontend::OnlineRacer*>(player);
    ::nfs::net::BitStreamRecord::WriteString(
        writer, racer->field_1156.text);
    racer->field_fa8 = 0;
    const char* name = ::nfs::race::RuntimeLaunchOptions::Current().playerCarName;
    if (NFS_OBJ(bss_00926064) == 0 || name == nullptr ||
        *name == '\0') {
        void* const entry = ::nfs::CodeAt<PlayerEntryFn>(0x0056dbe0u)(
            NFS_OBJ(bss_0091CF90, .field_00), 0xbu);
        void* const table =
            static_cast<unsigned char*>(
                static_cast<::nfs::frontend::FrontendProfileSlotsPrefix*>(
                    NFS_OBJ(bss_0091CF90, .field_00))->profiles_10[0]) + 0x414;
        void* const car = CodeAt<PlayerCarFn>(0x0056ecc0u)(
            table, static_cast<::nfs::frontend::FrontendEntryRecordPrefix*>(entry)->field_10);
        name = ::nfs::CodeAt<PlayerCarNameFn>(0x00581bf0u)(car);
        void* const custom = ::nfs::CodeAt<PlayerCarFn>(0x0056f100u)(
            table, static_cast<::nfs::frontend::PlayerCarRecordPrefix*>(car)->field_10);
        if (custom != nullptr) {
            racer->field_fa8 = 1;
            CopyWords(racer->field_fac, custom, 0x66);
        }
    }
    racer->field_fa4 = ::nfs::Named<PlayerKeyFn>(&::nfs::HashString)(name);
    ::nfs::net::BitStreamRecord::WriteCounted(writer, &racer->field_fa4, 4u);
    ::nfs::net::BitStreamRecord::Write(writer,
        racer->field_fa8, 1);
    if (racer->field_fa8 != 0) {
        ::nfs::net::BitStreamRecord::WriteCounted(writer, racer->field_fac, 0x198u);
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0045d150, nfs::net::DispatchMessage);
NFS_DIAGNOSTIC_CODE(0x0045d150, nfs::net::DispatchMessage);
NFS_BIND_CODE(0x0045d280, nfs::net::MessageRecordQueue::Drain);
NFS_DIAGNOSTIC_CODE(0x0045d280, nfs::net::MessageRecordQueue::Drain);
NFS_BIND_CODE(0x007969c0, nfs::net::QueueNamed_7969c0<NFS_COPY_LOCATION(rdata_008B6EEC)>);
NFS_DIAGNOSTIC_CODE(0x007969c0, nfs::net::QueueNamed_7969c0<NFS_COPY_LOCATION(rdata_008B6EEC)>);
NFS_BIND_CODE(0x00741690, nfs::net::WritePlayerCar_741690);
NFS_DIAGNOSTIC_CODE(0x00741690, nfs::net::WritePlayerCar_741690);
