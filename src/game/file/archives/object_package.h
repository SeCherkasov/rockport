#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::file {

struct __attribute__((__may_alias__)) ObjectPackageChunk {
    unsigned id;
    volatile unsigned payload_bytes;

    unsigned char* Payload() {
        return reinterpret_cast<unsigned char*>(this) + sizeof(*this);
    }
    const unsigned char* Payload() const {
        return reinterpret_cast<const unsigned char*>(this) + sizeof(*this);
    }
    ObjectPackageChunk* Next() const {
        return reinterpret_cast<ObjectPackageChunk*>(
            const_cast<unsigned char*>(Payload()) + payload_bytes);
    }
};
static_assert(sizeof(ObjectPackageChunk) == 8);
static_assert(offsetof(ObjectPackageChunk, payload_bytes) == 4);

enum class ObjectPackageRecord : unsigned {
    Object = 0x00134011u,
    Names = 0x00134012u,
    References = 0x00134013u,
    Block = 0x00134017u,
    BlockWords = 0x00134018u,
    BlockTriples = 0x00134019u,
    AlignedBlock = 0x0013401au,
    ExtendedBlock = 0x0013401bu,
    Geometry = 0x80134100u,
};

// Prefixes and fields proven by the 0x5070E0/0x507460 reads and writes.
// Unknown bytes remain opaque so this does not claim a complete file object.
struct __attribute__((__may_alias__)) ObjectPackageObjectPrefix {
    std::byte unknown_00[0x0d];
    std::uint8_t loaded;
    volatile std::uint16_t flags;
    volatile std::uint32_t key;
    std::byte unknown_14[5];
    volatile std::int8_t name_count;
    volatile std::int8_t reference_count;
    std::uint8_t aligned_block_count;
    std::byte unknown_1c[0x10];
    const void* volatile names;
    std::byte unknown_30[0x0c];
    void* volatile references;
    std::byte unknown_40[0x40];
    std::uint32_t aligned_block;
    void* volatile block;
    void* volatile object_list_next;
    void* volatile object_list_previous;
    const void* extended_data;
};
static_assert(offsetof(ObjectPackageObjectPrefix, loaded) == 0x0d);
static_assert(offsetof(ObjectPackageObjectPrefix, flags) == 0x0e);
static_assert(offsetof(ObjectPackageObjectPrefix, key) == 0x10);
static_assert(offsetof(ObjectPackageObjectPrefix, name_count) == 0x19);
static_assert(offsetof(ObjectPackageObjectPrefix, reference_count) == 0x1a);
static_assert(offsetof(ObjectPackageObjectPrefix, aligned_block_count) == 0x1b);
static_assert(offsetof(ObjectPackageObjectPrefix, names) == 0x2c);
static_assert(offsetof(ObjectPackageObjectPrefix, references) == 0x3c);
static_assert(offsetof(ObjectPackageObjectPrefix, aligned_block) == 0x80);
static_assert(offsetof(ObjectPackageObjectPrefix, block) == 0x84);
static_assert(offsetof(ObjectPackageObjectPrefix, object_list_next) == 0x88);
static_assert(offsetof(ObjectPackageObjectPrefix, object_list_previous) == 0x8c);
static_assert(offsetof(ObjectPackageObjectPrefix, extended_data) == 0x90);
static_assert(sizeof(ObjectPackageObjectPrefix) == 0x94);

struct __attribute__((__may_alias__)) ObjectPackageReferenceEntry {
    std::uint32_t key;
    void* resolved;
};
static_assert(sizeof(ObjectPackageReferenceEntry) == 8);
static_assert(offsetof(ObjectPackageReferenceEntry, resolved) == 4);

struct __attribute__((__may_alias__)) ObjectPackageBindingSlot {
    std::uint32_t key;
    void* volatile object;
};
static_assert(offsetof(ObjectPackageBindingSlot, object) == 4);
static_assert(sizeof(ObjectPackageBindingSlot) == 8);

struct __attribute__((__may_alias__)) ObjectPackageBlockPrefix {
    void* words;
    void* triples;
    std::uint16_t word_count;
    std::uint16_t triple_count;
};
static_assert(offsetof(ObjectPackageBlockPrefix, words) == 0);
static_assert(offsetof(ObjectPackageBlockPrefix, triples) == 4);
static_assert(offsetof(ObjectPackageBlockPrefix, word_count) == 8);
static_assert(offsetof(ObjectPackageBlockPrefix, triple_count) == 0x0a);
static_assert(sizeof(ObjectPackageBlockPrefix) == 0x0c);

struct __attribute__((__may_alias__)) ObjectPackageListNode {
    static constexpr std::uintptr_t kObjectOffset = 4;

    ObjectPackageListNode* volatile next;
    ObjectPackageListNode* volatile previous;
};
static_assert(sizeof(ObjectPackageListNode) == 8);
static_assert(offsetof(ObjectPackageListNode, next) == 0);
static_assert(offsetof(ObjectPackageListNode, previous) == 4);

struct __attribute__((__may_alias__)) ObjectPackageContextPrefix {
    std::byte unknown_00[0x0c];
    void* volatile bind_owner;
    std::byte unknown_10[0x64];
    void* volatile bind_slots;
    std::byte unknown_78[4];
    volatile std::uint16_t completed;
};
static_assert(offsetof(ObjectPackageContextPrefix, bind_owner) == 0x0c);
static_assert(offsetof(ObjectPackageContextPrefix, bind_slots) == 0x74);
static_assert(offsetof(ObjectPackageContextPrefix, completed) == 0x7c);

struct __attribute__((__may_alias__)) ObjectPackageTransferPrefix {
    std::byte unknown_00[4];
    void* volatile forward;
    void* volatile backward;
    std::byte unknown_0c[4];
    volatile std::uint32_t key;
};
static_assert(offsetof(ObjectPackageTransferPrefix, forward) == 4);
static_assert(offsetof(ObjectPackageTransferPrefix, backward) == 8);
static_assert(offsetof(ObjectPackageTransferPrefix, key) == 0x10);

class ObjectPackage {
public:
    // Physical entry points: cdecl, two stack arguments, bare ret. Parse
    // answers the published object in EAX; Release has no meaningful answer.
    static void* Parse(void* chunk, void* context);
    static void Release(void* reply, void* request);

    static const ObjectPackageListNode* RetainedListHead();
    static void ResetStatistics();

private:
    struct Statistics {
        volatile std::uint32_t objectCount;
        volatile std::uint32_t objectPayloadBytes;
        volatile std::uint32_t blockPayloadBytes;
        volatile std::uint32_t extendedBlockPayloadBytes;
    };
    static_assert(sizeof(Statistics) == 16);

    static Statistics& MutableStatistics();
    static unsigned char* AttachRecord(unsigned char* object,
                                       unsigned char* record, int& accepted);
    static void ResolveReferences(unsigned char* object);
    static void Publish(unsigned char* object, void* context, void* chunk,
                        int accepted);
    static void LinkObject(unsigned char* object, void* bound, int keep);
    static void RetireTransfer(void* transfer, void* request, void* reply);
    static void UnlinkTransfer(void* transfer);
};

}  // namespace nfs::file
