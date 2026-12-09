#include "game/frontend/online/lan_server_selection_screen.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/net/transport/session_discovery.h"
#include "game/memory/runtime_memory.h"
#include "game/string/byte_string.h"
#include "game/string/string.h"
#include "core/fill.h"
#include "core/opaque.h"

namespace nfs::frontend {
namespace {
using Half = unsigned short __attribute__((may_alias));

volatile Half& RecordWord(LanServerRecord* record) {
    return *reinterpret_cast<volatile Half*>(reinterpret_cast<unsigned char*>(record) + 0x1c);
}

bool EqualWords(const void* left, const void* right) {
    unsigned count = 0x200;
    unsigned char equal;
    asm volatile("repz cmpsl\n\tsete %0"
        : "=q"(equal), "+S"(left), "+D"(right), "+c"(count) : : "cc", "memory");
    return equal != 0;
}

const char* SkipTo(const char* cursor, char stop) {
    while (*cursor != stop) ++cursor;
    return cursor;
}
}

unsigned LanServerSelectionScreen::RefreshDiscovery() {
    auto* const fields = static_cast<volatile LanServerSelectionScreen*>(this);
    auto* const transport = static_cast<net::SessionDiscoveryPrefix*>(fields->discoveryHandle);
    alignas(4) char scratch[0x800];
    ZeroWordsBlock(scratch, 0x200);
    const unsigned count = static_cast<unsigned>(net::SessionDiscovery::ReadAdvertisements(
        transport, productName, scratch, 0x800));
    if (count == fields->serverCount && EqualWords(discoveryWords, scratch)) return count;

    CopyWords(discoveryWords, scratch, 0x200);
    fields->serverCount = count;
    auto* const head = reinterpret_cast<LanServerRecord*>(&servers);
    auto* node = static_cast<volatile LanServerRecord*>(head)->next;
    while (node != head) {
        auto* const next = static_cast<volatile LanServerRecord*>(node)->next;
        auto* const previous = static_cast<volatile LanServerRecord*>(node)->previous;
        static_cast<volatile LanServerRecord*>(previous)->next = next;
        static_cast<volatile LanServerRecord*>(next)->previous = previous;
        if (node != nullptr) memory::runtime::Release(node);
        node = static_cast<volatile LanServerRecord*>(head)->next;
    }

    // Native 558EA5 and 558FE0 read the published count after provider calls.
    const char* cursor = scratch;
    unsigned index = 0;
    if (fields->serverCount != 0) {
        do {
            const char* const nameStart = cursor;
            const char* scan = SkipTo(nameStart, '\t');
            auto* const block = static_cast<LanServerRecord*>(memory::runtime::Allocate(0x24));
            LanServerRecord* record = nullptr;
            if (block != nullptr) {
                auto* const words = static_cast<volatile LanServerRecord*>(block);
                words->address = 0;
                RecordWord(block) = 0;
                words->playerCount = 0;
                words->name[0] = 0;
                record = block;
            }
            // The native continues through null after a failed allocation.
            record = Opaque(record);
            unsigned taken = static_cast<unsigned>(scan - nameStart);
            if (static_cast<int>(taken) >= 0xc) taken = 0xc;
            str::CopyN(record->name, nameStart, taken);
            ++scan;
            record->name[taken] = 0;

            const char* const fieldStart = scan;
            scan = SkipTo(fieldStart, '\t');
            alignas(4) char field[0x10];
            ZeroWordsBlock(field, 4);
            const unsigned length = static_cast<unsigned>(scan - fieldStart);
            str::CopyN(field, fieldStart, length);
            field[length] = 0;
            char* const bar = str::bytes::Find(field, '|');
            *bar = 0;
            RecordWord(record) = static_cast<unsigned short>(str::ToLong(field));
            static_cast<volatile LanServerRecord*>(record)->playerCount =
                static_cast<unsigned>(str::ToLong(bar + 1));

            const unsigned address = net::SessionDiscovery::ReadAdvertisementValue(
                static_cast<net::SessionDiscoveryPrefix*>(fields->discoveryHandle),
                productName, record->name);
            static_cast<volatile LanServerRecord*>(record)->address = address;
            if (address == 0) {
                memory::runtime::Release(record);
            } else {
                auto* const tail = reinterpret_cast<LanServerRecord*>(fields->servers.previous);
                static_cast<volatile LanServerRecord*>(tail)->next = record;
                static_cast<volatile LanServerRecord*>(head)->previous = record;
                static_cast<volatile LanServerRecord*>(record)->previous = tail;
                static_cast<volatile LanServerRecord*>(record)->next = head;
            }
            cursor = SkipTo(scan, '\n') + 1;
            const unsigned freshCount = fields->serverCount;
            ++index;
            if (index >= freshCount) break;
        } while (true);
    }

    RebuildRows();
    void* const dialog = fields->discoveryDialog;
    if (dialog == nullptr) return 0;
    const unsigned reply = OwnedDialogSession::Dismiss(dialog);
    fields->discoveryDialog = nullptr;
    fields->dialogDeadline = 0;
    return reply;
}

} // namespace nfs::frontend
