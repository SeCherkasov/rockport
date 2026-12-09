#include "game/frontend/save/memory_card_imp.h"
#include "core/original.h"

namespace nfs::net {
void NFS_THISCALL Clear11_7f3dba(void*);
void* NFS_THISCALL Construct6_7f3ea5(void*);
}

namespace nfs::frontend {
MemoryCardSaveInfo* MemoryCardSaveInfo::Initialize() {
    net::Clear11_7f3dba(this);
    volatile MemoryCardSaveInfo& record = *this;
    record.unk_2c[0] = 0;
    record.unk_2c[1] = 0;
    net::Construct6_7f3ea5(&unk_2c[2]);
    // Native repeats the prefix clear and all tail stores before returning self.
    Reset();
    return this;
}

void MemoryCardSaveInfo::Reset() {
    net::Clear11_7f3dba(this);
    volatile MemoryCardSaveInfo& record = *this;
    for (unsigned& word : unk_2c) {
        static_cast<volatile unsigned&>(word) = 0;
    }
    record.field_4c = 0;
    record.extraWord = 0;
    record.modeWord = 0;
    record.title = nullptr;
}
}  // namespace nfs::frontend
