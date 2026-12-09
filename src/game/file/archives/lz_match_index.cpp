#include "game/file/archives/lz_match_index.h"
#include <bit>
#include <cstdint>

namespace nfs::file {
struct __attribute__((may_alias)) LzMatchArguments {
    const unsigned char* text;
    int position;
};
static_assert(sizeof(LzMatchArguments) == 8);
static_assert(offsetof(LzMatchArguments, text) == 0);
static_assert(offsetof(LzMatchArguments, position) == 4);
namespace {
using Address = std::uintptr_t;
static_assert(sizeof(Address) == 4);
unsigned char ReadByte(Address address) {
    return *reinterpret_cast<const volatile unsigned char*>(address);
}
unsigned Fold(unsigned last, unsigned middle, unsigned first) {
    return ((((last << 4) ^ middle) << 4) ^ first) * 0xfffffe5fu & 0x1fffu;
}
unsigned HashThree(const unsigned char* key) {
    const Address address = reinterpret_cast<Address>(key);
    const unsigned last = ReadByte(address + 2u);
    const unsigned middle = ReadByte(address + 1u);
    const unsigned first = ReadByte(address);
    return Fold(last, middle, first);
}
int SignedRemainder(int position, int capacity) {
    int remainder;
    // Preserve native IDIV faults as well as negative remainders.
    asm volatile("cltd\n\tidivl %[capacity]"
        : "+a"(position), "=&d"(remainder)
        : [capacity] "r"(capacity) : "cc", "memory");
    return remainder;
}
LzMatchNode* volatile& Head(LzMatchNode** buckets, unsigned bucket) {
    const Address address = reinterpret_cast<Address>(buckets) + bucket * 4u;
    return *reinterpret_cast<LzMatchNode* volatile*>(address);
}
void Unlink(volatile LzMatchIndex& index, volatile LzMatchNode& slot,
            LzMatchNode* node) {
    LzMatchNode* const next = slot.next;
    if (next != nullptr) {
        LzMatchNode* const previous = slot.previous;
        static_cast<volatile LzMatchNode*>(next)->previous = previous;
    }
    // The first link store can alias this slot, so reload both links.
    LzMatchNode* const previous = slot.previous;
    if (previous != nullptr) {
        LzMatchNode* const following = slot.next;
        static_cast<volatile LzMatchNode*>(previous)->next = following;
    }
    const unsigned char* const oldText = slot.text;
    const unsigned bucket = HashThree(oldText);
    LzMatchNode** const buckets = index.buckets;
    if (Head(buckets, bucket) == node) {
        LzMatchNode* const following = slot.next;
        Head(buckets, bucket) = following;
    }
}
} // namespace

unsigned NFS_THISCALL LzMatchIndex::Hash(const unsigned char* key) {
    return HashThree(key);
}

__attribute__((noipa)) LzMatchNode* LzMatchIndex::RebindIncoming(
    LzMatchIndex* receiver, volatile LzMatchArguments& incoming) {
    volatile LzMatchIndex& index = *receiver;
    const int position = incoming.position;
    const int capacity = index.capacity;
    const int remainder = SignedRemainder(position, capacity);
    LzMatchNode* const nodes = index.nodes;
    const Address slotAddress = reinterpret_cast<Address>(nodes) +
        std::bit_cast<unsigned>(remainder) * 16u;
    auto* const node = reinterpret_cast<LzMatchNode*>(slotAddress);
    volatile LzMatchNode& slot = *node;
    if (slot.text != nullptr) Unlink(index, slot, node);

    // Original text is read after unlinking, while position stays held.
    const unsigned char* const text = incoming.text;
    slot.text = text;
    slot.position = position;
    const unsigned bucket = HashThree(text);
    slot.previous = nullptr;
    LzMatchNode** const oldBuckets = index.buckets;
    LzMatchNode* const oldHead = Head(oldBuckets, bucket);
    slot.next = oldHead;
    // Publishing next can alias the index itself; this second table is fresh.
    LzMatchNode** const newBuckets = index.buckets;
    Head(newBuckets, bucket) = node;
    LzMatchNode* const following = slot.next;
    if (following != nullptr) {
        static_cast<volatile LzMatchNode*>(following)->previous = node;
    }
    return following;
}

LzMatchNode* NFS_THISCALL LzMatchIndex::BucketHead(
    LzMatchIndex* receiver, const unsigned char* key) {
    const Address address = reinterpret_cast<Address>(key);
    const unsigned last = ReadByte(address + 2u);
    LzMatchNode** const buckets = static_cast<volatile LzMatchIndex*>(receiver)->buckets;
    const unsigned middle = ReadByte(address + 1u);
    const unsigned first = ReadByte(address);
    return Head(buckets, Fold(last, middle, first));
}
} // namespace nfs::file
