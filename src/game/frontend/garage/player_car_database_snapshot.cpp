#include "game/frontend/garage/player_car_database_snapshot.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/attrib/profiles/user_profile.h"
#include "core/hook.h"

namespace nfs::memory {
void* HeapAlloc(unsigned size, unsigned flags);
void HeapFree(void* block);
}

namespace nfs::frontend {
namespace {
constexpr unsigned kImageBytes = 0x8cc8;
static_assert(offsetof(FEPlayerCarDB, field_8cc6) + sizeof(unsigned short) == kImageBytes);

// Image storage is borrowed and may be unaligned or overlap the database.
// Copy one DWORD at a time in the original forward direction. In particular,
// neither memcpy nor memmove describes the overlapping-image contract.
struct __attribute__((packed, may_alias)) ImageWord { unsigned value; };
void CopyImage(void* destination, const void* source) {
    unsigned out = reinterpret_cast<unsigned>(destination);
    unsigned in = reinterpret_cast<unsigned>(source);
    for (unsigned remaining = kImageBytes; remaining != 0; remaining -= 4) {
        const unsigned word = reinterpret_cast<const volatile ImageWord*>(in)->value;
        reinterpret_cast<volatile ImageWord*>(out)->value = word;
        in += 4;
        out += 4;
    }
}

bool ImagesDiffer(const void* snapshot, const void* image) {
    unsigned left = reinterpret_cast<unsigned>(snapshot);
    unsigned right = reinterpret_cast<unsigned>(image);
    for (unsigned remaining = kImageBytes; remaining != 0; --remaining) {
        const unsigned char saved = *reinterpret_cast<const volatile unsigned char*>(left);
        const unsigned char current = *reinterpret_cast<const volatile unsigned char*>(right);
        if (saved != current)
            return true;
        ++left;
        ++right;
    }
    return false;
}

template<class T> volatile T& Borrow(T& value) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(&value);
}
void* AfterImage(void* buffer) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(buffer) + kImageBytes);
}
} // namespace

void NFS_THISCALL PlayerCarDatabaseSnapshot::BeginIfAbsent(PlayerCarDatabaseSnapshot* self) {
    if (Borrow(self->snapshot) != nullptr)
        return;
    void* const block = memory::HeapAlloc(kImageBytes, 0);
    // Publication must precede the fresh profile load, including when the
    // snapshot slot overlaps the source prefix. Allocation failure remains
    // the existing unchecked-copy path.
    Borrow(self->snapshot) = block;
    auto* const profile = Borrow(self->profile);
    CopyImage(block, &profile->carDatabase);
}

bool NFS_THISCALL PlayerCarDatabaseSnapshot::ConsumeDifference(PlayerCarDatabaseSnapshot* self) {
    void* const block = Borrow(self->snapshot);
    if (block == nullptr)
        return false;
    auto* const profile = Borrow(self->profile);
    const bool different = ImagesDiffer(block, &profile->carDatabase);
    memory::HeapFree(block);
    Borrow(self->snapshot) = nullptr;
    return different;
}

void* NFS_THISCALL FEPlayerCarDB::WriteImage(FEPlayerCarDB* self, void* buffer, unsigned) {
    CopyImage(buffer, self);
    return AfterImage(buffer);
}
void* NFS_THISCALL FEPlayerCarDB::ReadImage(FEPlayerCarDB* self, void* buffer, unsigned) {
    CopyImage(self, buffer);
    return AfterImage(buffer);
}

NFS_BIND_CODE(0x0057FC50, PlayerCarDatabaseSnapshot::BeginIfAbsent);
NFS_DIAGNOSTIC_CODE(0x0057FC50, PlayerCarDatabaseSnapshot::BeginIfAbsent);
NFS_BIND_CODE(0x0057FC90, PlayerCarDatabaseSnapshot::ConsumeDifference);
NFS_DIAGNOSTIC_CODE(0x0057FC90, PlayerCarDatabaseSnapshot::ConsumeDifference);
NFS_BIND_CODE(0x0056F070, FEPlayerCarDB::WriteImage);
NFS_DIAGNOSTIC_CODE(0x0056F070, FEPlayerCarDB::WriteImage);
NFS_BIND_CODE(0x0056F090, FEPlayerCarDB::ReadImage);
NFS_DIAGNOSTIC_CODE(0x0056F090, FEPlayerCarDB::ReadImage);
}
