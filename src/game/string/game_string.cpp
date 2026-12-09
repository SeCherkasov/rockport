#include "game/string/game_string_entries.h"
#include "game/stl/original_data/low_rdata.h"

#include "core/hook.h"
#include "game/memory/byte_memory.h"
#include "game/string/game_string.h"
#include "game/memory/pools/fast_memory.h"
#include "core/fill.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include <new>

namespace nfs::stl {
[[noreturn]] void NFS_THISCALL ThrowTooLong_7e7c60(void* self);
[[noreturn]] void NFS_THISCALL ThrowBadPosition_7e7cc0(void* self);
}

namespace nfs::str {
namespace {
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
const char* AllocationTag() {
    return OpaqueAt<const char>(NFS_AT(stlPoolTag));
}
}

const char* GameString::Data() const {
    return capacity < 16u ? reinterpret_cast<const char*>(&storage) : storage.heapText;
}

char* GameString::Data() {
    return const_cast<char*>(static_cast<const GameString*>(this)->Data());
}

GameString* GameString::Construct(void* place, const char* text) {
    auto* const self = ::new (place) GameString;
    self->capacity = 15u;
    self->size = 0u;
    self->storage.inlineText[0] = '\0';
    self->Assign(text, TextLength(text));
    return self;
}

GameString* GameString::ConstructCopy(void* place, const GameString* source) {
    auto* const self = ::new (place) GameString;
    self->size = 0u;
    self->capacity = 15u;
    self->storage.inlineText[0] = '\0';
    self->AssignSlice(source, 0u, 0xffffffffu);
    return self;
}

void GameString::Tidy(bool built, unsigned kept) {
    if (built && capacity >= 16u) {
        char* const heap = storage.heapText;
        if (kept != 0u) CopyBlock(&storage, heap, kept);
        if (heap != nullptr)
            memory::FastMem::Global().Free(heap, capacity + 1u, AllocationTag());
    }
    size = kept;
    capacity = 15u;
    reinterpret_cast<char*>(&storage)[kept] = '\0';
}

// The native cleanup and the allocation-failure catch reset these cells in
// a different order from Tidy (0x0042C850 and 0x00425178).
void GameString::Clear() {
    auto& fields = *static_cast<volatile GameString*>(this);
    const unsigned previousCapacity = fields.capacity;
    if (previousCapacity >= 16u) {
        char* const heap = fields.storage.heapText;
        if (heap != nullptr) {
            memory::FastMem::Global().Free(heap, previousCapacity + 1u, AllocationTag());
        }
    }
    fields.capacity = 15u;
    fields.size = 0u;
    fields.storage.inlineText[0] = '\0';
}

int GameString::Grow(unsigned count, int trim) {
    if (count > 0xfffffffeu) stl::ThrowTooLong_7e7c60(this);
    const unsigned previousCapacity = capacity;
    if (previousCapacity < count) {
        CopyStorage(count, size);
    } else if ((trim & 0xff) != 0 && count < 16u) {
        const unsigned previousSize = size;
        Tidy(true, count < previousSize ? count : previousSize);
    } else if (count == 0u) {
        size = 0u;
        char* const text = previousCapacity < 16u
            ? reinterpret_cast<char*>(&storage) : storage.heapText;
        *text = '\0';
    }
    return count != 0u ? 1 : 0;
}

GameString* GameString::Assign(const char* text, unsigned count) {
    if (Address(text) >= Address(Data())) {
        if (Address(Data()) + size > Address(text))
            return AssignSlice(this, Address(text) - Address(Data()), count);
    }
    if (count > 0xfffffffeu) stl::ThrowTooLong_7e7c60(this);
    if (capacity < count) {
        CopyStorage(count, size);
    } else if (count == 0u) {
        size = 0u;
        *Data() = '\0';
        return this;
    }
    CopyBlock(Data(), text, count);
    size = count;
    Data()[count] = '\0';
    return this;
}

GameString* GameString::Assign(const char* text) {
    return Assign(text, TextLength(text));
}

GameString* GameString::AssignSlice(const GameString* source, unsigned at, unsigned count) {
    if (source->size < at) stl::ThrowBadPosition_7e7cc0(this);
    unsigned taken = source->size - at;
    if (count < taken) taken = count;
    if (this == source) {
        Erase(at + taken, 0xffffffffu);
        Erase(0u, at);
        return this;
    }
    if (taken > 0xfffffffeu) stl::ThrowTooLong_7e7c60(this);
    if (capacity < taken) {
        CopyStorage(taken, size);
    } else if (taken == 0u) {
        size = 0u;
        *Data() = '\0';
        return this;
    }
    CopyBlock(Data(), source->Data() + at, taken);
    size = taken;
    Data()[taken] = '\0';
    return this;
}

GameString* GameString::Erase(unsigned at, unsigned count) {
    if (size < at) stl::ThrowBadPosition_7e7cc0(this);
    const unsigned after = size - at;
    if (after < count) count = after;
    if (count != 0u) {
        char* const source = Data();
        char* const target = Data();
        ::nfs::memory::Copy(target + at, source + at + count, after - count);
        const unsigned remaining = size - count;
        size = remaining;
        Data()[remaining] = '\0';
    }
    return this;
}

GameString* NFS_THISCALL AssignGameStringCharactersEntry(
        GameString* self, const char* text, unsigned count) {
    return self->Assign(text, count);
}

void NFS_THISCALL ClearGameStringEntry(GameString* self) {
    self->Clear();
}

}  // namespace nfs::str

NFS_BIND_CODE(0x004303b0, nfs::str::AssignGameStringCharactersEntry);
NFS_DIAGNOSTIC_CODE(0x004303b0, nfs::str::AssignGameStringCharactersEntry);
NFS_BIND_CODE(0x0042c850, nfs::str::ClearGameStringEntry);
NFS_DIAGNOSTIC_CODE(0x0042c850, nfs::str::ClearGameStringEntry);
