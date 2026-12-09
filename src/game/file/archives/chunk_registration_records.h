#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::file::registration {

struct __attribute__((may_alias)) Link {
    Link* next;
    Link* previous;
};

inline void Unlink(Link* node) {
    Link* const next = node->next;
    Link* const previous = node->previous;
    previous->next = next;
    next->previous = previous;
}

inline void PushBack(Link* head, Link* node) {
    Link* const last = head->previous;
    last->next = node;
    head->previous = node;
    node->previous = last;
    node->next = head;
}

struct __attribute__((may_alias)) Chunk {
    Link links;
    unsigned unk_08;
    void* content;
    unsigned char unk_10[0x58];
    void* secondary_data;
    void* secondary_records;
    uint16_t unk_70;
    uint16_t loaded;
    void* records;
    void* bindings;
    unsigned unk_7c;
    Link held_records;
    Link held_values;
};

struct __attribute__((may_alias)) HeldNode {
    Link links;
    void* held;
};

struct __attribute__((may_alias)) Block {
    unsigned tag;
    unsigned bytes;
    unsigned char* Payload() { return reinterpret_cast<unsigned char*>(this) + 8; }
    Block* Next() { return reinterpret_cast<Block*>(Payload() + bytes); }
};

static_assert(sizeof(Link) == 8);
static_assert(offsetof(Chunk, content) == 0xc);
static_assert(offsetof(Chunk, secondary_data) == 0x68);
static_assert(offsetof(Chunk, secondary_records) == 0x6c);
static_assert(offsetof(Chunk, loaded) == 0x72);
static_assert(offsetof(Chunk, records) == 0x74);
static_assert(offsetof(Chunk, bindings) == 0x78);
static_assert(offsetof(Chunk, held_records) == 0x80);
static_assert(offsetof(Chunk, held_values) == 0x88);
static_assert(offsetof(HeldNode, held) == 8);

}  // namespace nfs::file::registration
