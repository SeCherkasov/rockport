#pragma once

#include <cstddef>

#include "core/original.h"

namespace nfs::file {

// File-format header. Callbacks may change either word before the next step.
struct ChunkHeader {
    unsigned id;
    unsigned payload_bytes;

    unsigned char* Next() {
        return reinterpret_cast<unsigned char*>(this) + (payload_bytes + 8u);
    }
};
static_assert(sizeof(ChunkHeader) == 8);

struct __attribute__((may_alias)) ChunkLoaderRegistration {
    using Handler = int(void* chunk);
    ChunkLoaderRegistration* next;
    unsigned id;
    Handler* load;
    Handler* unload;
};
static_assert(sizeof(ChunkLoaderRegistration) == 0x10);
static_assert(offsetof(ChunkLoaderRegistration, unload) == 0x0c);

struct ChunkLoaderRegistrationArguments;

class ChunkLoaderRegistry {
public:
    // The compatible entry borrows the original argument cells through RET 12.
    __attribute__((naked, noipa))
    static ChunkLoaderRegistration* NFS_THISCALL Register(
        ChunkLoaderRegistration* node, unsigned id,
        ChunkLoaderRegistration::Handler* load, ChunkLoaderRegistration::Handler* unload);
    // Link the static bucket-zero record without rewriting its initialized fields.
    static unsigned RegisterPreinitialized();
    static ChunkLoaderRegistration* Find(unsigned id);
    static int Load(ChunkHeader* chunk);
    static int Unload(ChunkHeader* chunk);

private:
    using BucketHeads = ChunkLoaderRegistration*[64];
    static_assert(sizeof(BucketHeads) == 0x100);

    static constexpr unsigned BucketIndex(unsigned id) {
        return (id + (id >> 12) + (id >> 6)) & 0x3fu;
    }

    static BucketHeads& Heads() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return heads_;
#else
        return *reinterpret_cast<BucketHeads*>(0x0090dd48u);
#endif
    }

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static BucketHeads heads_;
#endif

    __attribute__((noipa))
    static ChunkLoaderRegistration* RegisterBorrowed(
        ChunkLoaderRegistration* node, const volatile ChunkLoaderRegistrationArguments* arguments);
};

struct ChunkPartitionArguments;
struct ChunkRelocationArguments;
struct ChunkClearArguments;

enum class ChunkRetention : unsigned { Permanent = 0, Temporary = 1 };

class ChunkRun {
public:
    static void Load(void* chunks, unsigned bytes);
    // The native request keeps a diagnostic word and forwards physical EAX.
    static unsigned LoadFromNativeRequest(void* chunks, unsigned bytes,
                                          const char* diagnosticName);
    static void Unload(void* chunks, unsigned bytes);
    // The result transports native EAX; header clearing has no status code.
    __attribute__((naked)) static unsigned ClearHeaders(void* chunks, unsigned bytes);
    // A null destination measures; offset permits nested container headers.
    static unsigned Partition(ChunkRetention retention, void* chunks, unsigned bytes,
                              void* destination, unsigned offset = 0, int depth = 0);
    static void Relocate(void* chunks, int bytes, int distance, unsigned context);

private:
    friend struct ChunkRunEntries;
    static unsigned PartitionBorrowed(ChunkPartitionArguments& arguments);
    static void RelocateBorrowed(ChunkRelocationArguments& arguments);
    __attribute__((noipa, force_align_arg_pointer))
    static unsigned ClearHeadersBorrowed(volatile ChunkClearArguments* arguments);
    static void Finish();
};

}  // namespace nfs::file
