#include "game/thread/system_mutex.h"
#include "game/string/shared_string_pool.h"
#include "game/string/string.h"
#include "game/memory/allocation/heap.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

namespace nfs::str {
namespace {

alignas(16) constinit SharedStringPool sharedStringPool{};

SharedStringRecord* Advance(SharedStringRecord* record, unsigned cells) {
    return reinterpret_cast<SharedStringRecord*>(
        reinterpret_cast<unsigned>(record) + cells * 8u);
}
unsigned CellDistance(const void* after, const void* before) {
    return (reinterpret_cast<unsigned>(after) - reinterpret_cast<unsigned>(before)) >> 3;
}
void CopyText(char* out, const char* text) {
    char letter = text[0];
    out[0] = letter;
    if (letter == '\0') return;
    const char* source = text;
    char* cursor = out;
    do {
        source = ::nfs::Opaque(source);
        cursor = ::nfs::Opaque(cursor);
        letter = source[1];
        ++source;
        ++cursor;
        *cursor = letter;
    } while (letter != '\0');
}
}  // namespace

SharedStringPool& SharedStringPool::Current() {
    return sharedStringPool;
}
SharedStringRecord* SharedStringPool::ArenaEnd() const {
    return Advance(reinterpret_cast<SharedStringRecord*>(state.arena),
                   static_cast<unsigned>(state.cellCount));
}

char* SharedStringPool::Allocate(const char* name) {
    if (name == nullptr || state.arena == nullptr) {
        return nullptr;
    }

    void* const lock = state.lockStorage;
    ::nfs::thread::SystemMutex::Lock(lock);

    // The first byte is read once and kept: the hash loop below consumes the
    // cursor, and the length is measured from the second byte later on.
    const char first = name[0];
    unsigned hash = 0xffffffffu;
    if (first != '\0') {
        const char* cursor = name;
        char letter = first;
        do {
            hash = hash * 0x21u + static_cast<unsigned char>(letter);
            letter = cursor[1];
            ++cursor;
        } while (letter != '\0');
    }
    const unsigned index = hash & 0x7ffu;

    SharedStringRecord* held = buckets[index];
    if (held != nullptr) {
        if (Compare(name, held->Text()) == 0) {
            ++held->references;
            ::nfs::thread::SystemMutex::Unlock(lock);
            return held->Text();
        }
    }

    // The bucket count says whether the arena is worth walking.
    const unsigned char kept = bucketCounts[index];
    if (kept != 0 && !(kept == 1 && held != nullptr)) {
        SharedStringRecord* record = reinterpret_cast<SharedStringRecord*>(state.arena);
        if (record != ArenaEnd()) {
            for (;;) {
                if (record->references != 0 &&
                    Compare(name, record->Text()) == 0) {
                    buckets[index] = record;
                    ++record->references;
                    ::nfs::thread::SystemMutex::Unlock(lock);
                    return record->Text();
                }
                record = Advance(record, record->cellCount);
                if (record == ArenaEnd()) {
                    break;
                }
            }
        }
    }

    unsigned letters = 0;
    if (first != '\0') {
        const char* cursor = name;
        for (;;) {
            cursor = ::nfs::Opaque(cursor);
            if (cursor[letters + 1] == '\0') {
                break;
            }
            ++letters;
        }
        ++letters;
    }
    const int needed = static_cast<int>((letters + 0xeu) >> 3);

    SharedStringRecord* room = searchCursor;
    for (;;) {
        if (room->references == 0 && static_cast<int>(room->cellCount) >= needed) {
            break;
        }
        room = Advance(room, room->cellCount);
        if (room == ArenaEnd()) {
            room = reinterpret_cast<SharedStringRecord*>(state.arena);
        }
        if (room == searchCursor) {
            ::nfs::thread::SystemMutex::Unlock(lock);
            return nullptr;
        }
    }

    if (static_cast<int>(room->cellCount) > needed) {
        SharedStringRecord* const tail = Advance(room, static_cast<unsigned>(needed));
        tail->cellCount = static_cast<unsigned short>(room->cellCount - needed);
        tail->previousCells = static_cast<unsigned short>(CellDistance(tail, room));
        tail->references = 0;
        tail->Text()[0] = '\0';
        __asm__ volatile("" : : : "memory");
        SharedStringRecord* const after = Advance(tail, tail->cellCount);
        if (after != ArenaEnd()) {
            after->previousCells = static_cast<unsigned short>(CellDistance(after, tail));
        }
    }

    room->cellCount = static_cast<unsigned short>(needed);
    room->references = 1;
    CopyText(room->Text(), name);

    buckets[index] = room;
    ++bucketCounts[index];

    const unsigned used = state.usedBytes + static_cast<unsigned>(needed) * 8u;
    state.usedBytes = used;
    if (static_cast<int>(used) > state.peakUsedBytes) {
        state.peakUsedBytes = static_cast<int>(used);
    }
    const unsigned names = state.stringCount + 1u;
    state.stringCount = names;
    if (static_cast<int>(names) > state.peakStringCount) {
        state.peakStringCount = static_cast<int>(names);
    }

    SharedStringRecord* const next = Advance(room, room->cellCount);
    searchCursor = next;
    if (next == ArenaEnd()) {
        searchCursor = reinterpret_cast<SharedStringRecord*>(state.arena);
    }

    ::nfs::thread::SystemMutex::Unlock(lock);
    return room->Text();
}

void SharedStringPool::ReleaseCurrent(const char* text) {
    Current().Release(text);
}

void SharedStringPool::Release(const char* text) {
    if (text == nullptr) return;

    unsigned char* const arena = state.arena;
    int index = static_cast<int>(reinterpret_cast<unsigned>(text) -
                                 reinterpret_cast<unsigned>(arena)) >> 3;
    if (index < 0 || index >= state.cellCount) index = -1;
    // The free entry narrows before testing -1, unlike the full index query.
    index = static_cast<short>(index);
    if (index == -1) return;
    SharedStringRecord* block = Advance(
        reinterpret_cast<SharedStringRecord*>(arena), static_cast<unsigned>(index));
    void* const lock = state.lockStorage;
    ::nfs::thread::SystemMutex::Lock(lock);
    --block->references;
    if (block->references == 0) {
        const unsigned bucket = Hash(text) & 0x7ffu;
        if (buckets[bucket] == block) buckets[bucket] = nullptr;
        --bucketCounts[bucket];

        const unsigned releasedCells = block->cellCount;
        block->Text()[0] = '\0';
        const unsigned used = state.usedBytes;
        unsigned char* const currentArena = state.arena;
        --state.stringCount;
        state.usedBytes = used - releasedCells * 8u;
        // Header storage may alias the owner; reread it after the counters.
        __asm__ volatile("" : : : "memory");
        SharedStringRecord* const above = Advance(block, block->cellCount);
        SharedStringRecord* const limit = Advance(
            reinterpret_cast<SharedStringRecord*>(currentArena),
            static_cast<unsigned>(state.cellCount));
        if (above != limit && above->references == 0) {
            block->cellCount = static_cast<unsigned short>(
                above->cellCount + block->cellCount);
            __asm__ volatile("" : : : "memory");
            SharedStringRecord* const after = Advance(above, above->cellCount);
            if (after != ArenaEnd()) {
                after->previousCells = static_cast<unsigned short>(CellDistance(after, block));
            }
        }
        __asm__ volatile("" : : : "memory");

        SharedStringRecord* const below = Advance(block, 0u - block->previousCells);
        if (block != reinterpret_cast<SharedStringRecord*>(state.arena) &&
            below->references == 0) {
            below->cellCount = static_cast<unsigned short>(
                below->cellCount + block->cellCount);
            __asm__ volatile("" : : : "memory");
            SharedStringRecord* const after = Advance(block, block->cellCount);
            if (after != ArenaEnd()) {
                after->previousCells = static_cast<unsigned short>(CellDistance(after, below));
            }
            block = below;
        }
        __asm__ volatile("" : : : "memory");
        if (block->cellCount > searchCursor->cellCount) searchCursor = block;
    }
    ::nfs::thread::SystemMutex::Unlock(lock);
}

void SharedStringPool::Initialize(unsigned byteCount) {
    const unsigned count = byteCount >> 3;
    const unsigned bytes = count * 8u;
    // The original has no cleanup frame around lock creation or allocation.
    ::nfs::thread::SystemMutex::Initialize(state.lockStorage);
    auto* const block = static_cast<SharedStringRecord*>(
        memory::HeapAllocNamed(bytes, nullptr, nullptr, 0));
    state.cellCount = static_cast<int>(count);
    state.byteCount = bytes;
    state.arena = reinterpret_cast<unsigned char*>(block);
    __asm__ volatile("" : : : "memory");
    block->references = 0;
    __asm__ volatile("" : : : "memory");
    block->cellCount = static_cast<unsigned short>(state.cellCount);
    block->previousCells = 0;
    block->Text()[0] = '\0';
    searchCursor = block;
}

void SharedStringPool::Close() {
    void* const buffer = state.arena;
    if (buffer == nullptr) return;
    memory::HeapFree(buffer);
    state.arena = nullptr;
    state.byteCount = 0;
    state.cellCount = 0;
    searchCursor = nullptr;
    ::nfs::thread::SystemMutex::Destroy(state.lockStorage);
}

int SharedStringPool::IndexOf(const void* record) const {
    const int index = static_cast<int>(reinterpret_cast<unsigned>(record) -
                                      reinterpret_cast<unsigned>(state.arena)) >> 3;
    if (index < 0 || index >= state.cellCount) return -1;
    return index;
}

char* SharedStringPool::TextAt(int index) const {
    if (index == -1) return nullptr;
    SharedStringRecord* const record = Advance(
        reinterpret_cast<SharedStringRecord*>(state.arena), static_cast<unsigned>(index));
    // Preserve the original wrapped-address null check, without a range check.
    if (record == nullptr) return nullptr;
    return record->Text();
}

void SharedStringPool::WalkRecords() {
    void* const lock = state.lockStorage;
    ::nfs::thread::SystemMutex::Lock(lock);
    const volatile unsigned short* block =
        reinterpret_cast<const volatile unsigned short*>(state.arena);
    const volatile unsigned short* const end = block +
        static_cast<unsigned>(state.cellCount) * 4u;
    while (block != end) block += *block * 4u;
    ::nfs::thread::SystemMutex::Unlock(lock);
}

// Global allocation entry; ordinary users call the current typed pool directly.
char* AllocateSharedString(const char* name) {
    return SharedStringPool::Current().Allocate(name);
}

void* NFS_THISCALL bSharedStringPool_Allocate(void* self, const char* name) {
    return static_cast<SharedStringPool*>(self)->Allocate(name);
}
}  // namespace nfs::str

namespace nfs::string {
void NFS_THISCALL bSharedStringPool_Free(void* self, const char* text) {
    static_cast<str::SharedStringPool*>(self)->Release(text);
}
}  // namespace nfs::string

namespace nfs::memory {
void NFS_THISCALL bSharedStringPool_Init(void* self, unsigned byteCount) {
    static_cast<str::SharedStringPool*>(self)->Initialize(byteCount);
}
void NFS_THISCALL bSharedStringPool_Close(void* self) {
    static_cast<str::SharedStringPool*>(self)->Close();
}
void ReleaseGlobal_465850() { str::SharedStringPool::Current().Close(); }
void NFS_THISCALL Walk_461910(void* self) {
    static_cast<str::SharedStringPool*>(self)->WalkRecords();
}
void WalkGlobal_461990() { str::SharedStringPool::Current().WalkRecords(); }
}  // namespace nfs::memory

namespace nfs::sweep25 {
void* NFS_THISCALL NameAt_461560(void* self, int index) {
    return static_cast<str::SharedStringPool*>(self)->TextAt(index);
}
void* NameAt_4619f0(int index) { return str::SharedStringPool::Current().TextAt(index); }
short NFS_THISCALL IndexOf_461520(void* self, const unsigned char* record) {
    return static_cast<short>(static_cast<str::SharedStringPool*>(self)->IndexOf(record));
}
int IndexOf_4619d0(const unsigned char* record) {
    return str::SharedStringPool::Current().IndexOf(record);
}
}  // namespace nfs::sweep25

NFS_BIND_CODE(0x00461970, nfs::str::AllocateSharedString);
NFS_DIAGNOSTIC_CODE(0x00461970, nfs::str::AllocateSharedString);
NFS_BIND_CODE(0x00461980, nfs::str::SharedStringPool::ReleaseCurrent);
NFS_DIAGNOSTIC_CODE(0x00461980, nfs::str::SharedStringPool::ReleaseCurrent);
NFS_BIND_CODE(0x004615a0, nfs::str::bSharedStringPool_Allocate);
NFS_DIAGNOSTIC_CODE(0x004615a0, nfs::str::bSharedStringPool_Allocate);
NFS_BIND_CODE(0x004617e0, nfs::string::bSharedStringPool_Free);
NFS_DIAGNOSTIC_CODE(0x004617e0, nfs::string::bSharedStringPool_Free);
NFS_BIND_CODE(0x00466270, nfs::memory::bSharedStringPool_Init);
NFS_DIAGNOSTIC_CODE(0x00466270, nfs::memory::bSharedStringPool_Init);
NFS_BIND_CODE(0x00465810, nfs::memory::bSharedStringPool_Close);
NFS_DIAGNOSTIC_CODE(0x00465810, nfs::memory::bSharedStringPool_Close);
NFS_BIND_CODE(0x00465ab0, nfs::memory::bSharedStringPool_Close);
NFS_DIAGNOSTIC_CODE(0x00465ab0, nfs::memory::bSharedStringPool_Close);
NFS_BIND_CODE(0x00465850, nfs::memory::ReleaseGlobal_465850);
NFS_DIAGNOSTIC_CODE(0x00465850, nfs::memory::ReleaseGlobal_465850);
NFS_BIND_CODE(0x0088e010, nfs::memory::ReleaseGlobal_465850);
NFS_DIAGNOSTIC_CODE(0x0088e010, nfs::memory::ReleaseGlobal_465850);
NFS_BIND_CODE(0x00461910, nfs::memory::Walk_461910);
NFS_DIAGNOSTIC_CODE(0x00461910, nfs::memory::Walk_461910);
NFS_BIND_CODE(0x00461990, nfs::memory::WalkGlobal_461990);
NFS_DIAGNOSTIC_CODE(0x00461990, nfs::memory::WalkGlobal_461990);
NFS_BIND_CODE(0x00461560, nfs::sweep25::NameAt_461560);
NFS_DIAGNOSTIC_CODE(0x00461560, nfs::sweep25::NameAt_461560);
NFS_BIND_CODE(0x004619f0, nfs::sweep25::NameAt_4619f0);
NFS_DIAGNOSTIC_CODE(0x004619f0, nfs::sweep25::NameAt_4619f0);
NFS_BIND_CODE(0x00461520, nfs::sweep25::IndexOf_461520);
NFS_DIAGNOSTIC_CODE(0x00461520, nfs::sweep25::IndexOf_461520);
NFS_BIND_CODE(0x004619d0, nfs::sweep25::IndexOf_4619d0);
NFS_DIAGNOSTIC_CODE(0x004619d0, nfs::sweep25::IndexOf_4619d0);
