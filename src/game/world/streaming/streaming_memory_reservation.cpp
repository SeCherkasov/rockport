#include "game/world/streaming/streaming_memory_reservation.h"

#include "core/hook.h"
#include "game/world/legacy/tsmemorypool.h"
#include "game/string/string.h"
#include "game/world/original_data/objects.h"
#include <cstddef>

namespace nfs::world {
namespace {
struct __attribute__((may_alias)) ReservationBlock {
    ReservationBlock* next;
    ReservationBlock* previous;
    unsigned address;
    unsigned bytes;
    unsigned char reserved;
    char name[0x20];
    unsigned char unk_31[3];
};
static_assert(sizeof(ReservationBlock) == 0x34);
static_assert(offsetof(ReservationBlock, name) == 0x11);
static_assert(sizeof(StreamingMemoryReservationArguments) == 20);
static_assert(offsetof(StreamingMemoryReservationArguments, place) == 16);

int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
unsigned char LowByte(const volatile unsigned& word) {
    return *reinterpret_cast<const volatile unsigned char*>(&word);
}
volatile ReservationBlock& Block(ReservationBlock* block) { return *block; }
ReservationBlock* Ring(TSMemoryPool& owner, unsigned offset) {
    return reinterpret_cast<ReservationBlock*>(
        reinterpret_cast<unsigned char*>(&owner) + offset);
}
// Load both links before publishing either unlink store.
void Unlink(ReservationBlock* item) {
    ReservationBlock* after = Block(item).next;
    ReservationBlock* before = Block(item).previous;
    Block(before).next = after;
    Block(after).previous = before;
}
void AppendSpare(ReservationBlock* head, ReservationBlock* item) {
    ReservationBlock* tail = Block(head).previous;
    Block(tail).next = item;
    Block(head).previous = item;
    Block(item).previous = tail;
    Block(item).next = head;
}
void InsertAfter(ReservationBlock* before, ReservationBlock* item) {
    ReservationBlock* after = Block(before).next;
    Block(before).next = item;
    Block(after).previous = item;
    Block(item).previous = before;
    Block(item).next = after;
}
ReservationBlock* FindBlock(ReservationBlock* head, unsigned bytes,
                            volatile StreamingMemoryReservationArguments& args,
                            unsigned& place) {
    if (place != 0u) {
        for (auto* item = Block(head).next; item != head; item = Block(item).next) {
            if (Block(item).reserved != 0) continue;
            const unsigned room = Block(item).bytes;
            if (Signed(room) < Signed(bytes)) continue;
            const unsigned start = Block(item).address;
            if (Signed(place) >= Signed(start) && Signed(place) < Signed(start + room))
                return item;
        }
        return nullptr;
    }
    if (LowByte(args.bestFit) != 0) {
        ReservationBlock* best = nullptr;
        for (auto* item = Block(head).next; item != head; item = Block(item).next) {
            if (Block(item).reserved != 0) continue;
            const unsigned room = Block(item).bytes;
            if (Signed(room) < Signed(bytes)) continue;
            // Signed wrapped leftovers: the earlier equal candidate wins.
            if (best == nullptr || Signed(Block(best).bytes - bytes) > Signed(room - bytes))
                best = item;
        }
        place = args.place;
        return best;
    }
    if (LowByte(args.fromFront) != 0) {
        for (auto* item = Block(head).next; item != head; item = Block(item).next) {
            if (Block(item).reserved == 0 && Signed(Block(item).bytes) >= Signed(bytes))
                return item;
        }
    } else {
        for (auto* item = Block(head).previous; item != head; item = Block(item).previous) {
            if (Block(item).reserved == 0 && Signed(Block(item).bytes) >= Signed(bytes))
                return item;
        }
    }
    return nullptr;
}
void PrepareNotice(TSMemoryPool& owner, unsigned place, unsigned bytes,
                   volatile StreamingMemoryReservationArguments& args) {
    auto& fields = static_cast<volatile TSMemoryPool&>(owner);
    if (fields.field_c == 0 ||
        *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_0090E674)) == 0u) return;
    struct Notice {
        TSMemoryPool* pool;
        unsigned place;
        unsigned bytes;
        unsigned unused;
        unsigned sequence;
        char name[0x30];
    } notice;
    const unsigned sequence = static_cast<unsigned>(fields.field_10);
    notice.sequence = sequence;
    notice.pool = &owner;
    notice.place = place;
    notice.bytes = bytes;
    notice.unused = 0u;
    for (unsigned pass = 0; pass != 2; ++pass) {
        for (unsigned i = 0; i != 0x30; ++i)
            static_cast<volatile char*>(notice.name)[i] = 0;
    }
    const char* name = args.name;
    if (name != nullptr) str::CopyN(notice.name, name, 0x2fu);
    const unsigned textBytes = str::Length(notice.name);
    // Accepted native 4624A0 is C3. Its four words and computed length have
    // no observer; retain the preceding name preparation/provider calls.
    static_cast<void>(textBytes);
}
[[gnu::noipa]] unsigned ReserveIncoming(
    TSMemoryPool* owner, volatile StreamingMemoryReservationArguments* incoming) {
    return StreamingMemoryReservation(*owner).Reserve(*incoming);
}
}  // namespace

unsigned StreamingMemoryReservation::Reserve(
    volatile StreamingMemoryReservationArguments& incoming) {
    TSMemoryPool* heldOwner = &owner_;
    asm volatile("" : "+r"(heldOwner) : : "memory");
    auto& fields = static_cast<volatile TSMemoryPool&>(*heldOwner);
    unsigned place = incoming.place;
    const unsigned bytes = (incoming.bytes + 0x7fu) & 0xffffff80u;
    ReservationBlock* found = FindBlock(Ring(*heldOwner, 0x28), bytes, incoming, place);
    if (found == nullptr) return 0u;
    asm volatile("" : "+r"(found) : : "memory");
    if (place == 0u) {
        if (LowByte(incoming.fromFront) != 0) {
            place = Block(found).address;
        } else {
            const unsigned room = Block(found).bytes;
            place = room + Block(found).address - bytes;
        }
        incoming.place = place;
    }
    const unsigned available = static_cast<unsigned>(fields.field_14);
    const unsigned largest = static_cast<unsigned>(fields.field_18);
    fields.field_14 = Signed(available - bytes);
    if (Block(found).bytes == largest) fields.field_1c = 1;

    auto* spareHead = Ring(*heldOwner, 0x20);
    ReservationBlock* taken = Block(spareHead).next;
    asm volatile("" : "+r"(taken) : : "memory");
    ReservationBlock* after = Block(taken).next;
    ReservationBlock* before = Block(taken).previous;
    const unsigned allocatedPlace = incoming.place;
    Block(before).next = after;
    Block(after).previous = before;
    const char* const name = incoming.name;
    Block(taken).address = allocatedPlace;
    Block(taken).bytes = bytes;
    Block(taken).reserved = 1;
    str::CopyBounded(const_cast<char*>(Block(taken).name), name, 0x20);

    // Native reloads the actual fifth word between the held next-link load
    // and the splice stores; it need not equal allocatedPlace after Copy.
    ReservationBlock* tail = Block(found).next;
    const unsigned splitPlace = incoming.place;
    Block(found).next = taken;
    Block(tail).previous = taken;
    Block(taken).next = tail;
    Block(taken).previous = found;
    const unsigned base = Block(found).address;
    const unsigned trailing = base - bytes - splitPlace + Block(found).bytes;
    const unsigned leading = splitPlace - base;
    Block(found).bytes = leading;
    if (leading == 0u) {
        Unlink(found);
        AppendSpare(spareHead, found);
    }

    unsigned reply;
    if (trailing != 0u) {
        ReservationBlock* rest = Block(spareHead).next;
        ReservationBlock* previous = Block(rest).previous;
        ReservationBlock* next = Block(rest).next;
        reply = incoming.place;
        Block(previous).next = next;
        Block(next).previous = previous;
        Block(rest).bytes = trailing;
        Block(rest).address = reply + bytes;
        Block(rest).reserved = 0;
        str::CopyBounded(const_cast<char*>(Block(rest).name), nullptr, 0x20);
        InsertAfter(taken, rest);
    } else {
        reply = incoming.place;
    }
    PrepareNotice(*heldOwner, reply, bytes, incoming);
    fields.field_10 = Signed(static_cast<unsigned>(fields.field_10) + 1u);
    fields.field_d = 1;
    return reply;
}

__attribute__((naked)) unsigned NFS_THISCALL ReserveStreamingMemory(
    void*, unsigned, const char*, unsigned, unsigned, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[reserve]\n\taddl $8,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret $20\n\t"
        : : [reserve] "i"(&ReserveIncoming) : "memory");
}
}  // namespace nfs::world
NFS_BIND_CODE(0x00727700, nfs::world::ReserveStreamingMemory);
NFS_DIAGNOSTIC_CODE(0x00727700, nfs::world::ReserveStreamingMemory);
