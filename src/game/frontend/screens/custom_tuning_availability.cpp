#include "game/frontend/screens/customtuningscreen.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL RecordAt_56dbe0(void* self, int index);
namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
unsigned ReadWord(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile Word*>(reinterpret_cast<unsigned>(base) + offset);
}
void* CurrentFrontend() {
    return *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
}
} // namespace

// Native 510900 observes the active profile, then asks every tuning category.
// Its sole consumer uses AL; no meaningful upper-byte result is introduced.
unsigned char CustomTuningScreen::CurrentCarHasTuning() {
    void* frontend = CurrentFrontend();
    const unsigned mode = *reinterpret_cast<const volatile unsigned char*>(
        reinterpret_cast<unsigned>(frontend) + 0x12c);
    unsigned handle;
    if ((mode & 1) != 0) {
        const void* const profile = reinterpret_cast<void*>(ReadWord(frontend, 0x10));
        handle = ReadWord(profile, 0xa8);
    } else {
        void* const record = RecordAt_56dbe0(frontend, 0xb);
        handle = ReadWord(record, 0x10);
        frontend = CurrentFrontend();
    }
    auto* const cars = reinterpret_cast<FEPlayerCarDB*>(ReadWord(frontend, 0x10) + 0x414u);
    auto* const record = FEPlayerCarDB::LookupRecord(cars, handle);
    const unsigned char index = *reinterpret_cast<const volatile unsigned char*>(
        reinterpret_cast<unsigned>(record) + 0x10);
    if (FEPlayerCarDB::WideRowByIndex(cars, index) == nullptr) return 0;
    unsigned char available = 0;
    for (unsigned category = 0; category != 7; ++category) {
        // Evaluate all seven categories even after an earlier positive reply.
        available |= IsTuningAvailable(cars, record, category);
    }
    return available;
}
} // namespace nfs::frontend

NFS_BIND_CODE(0x00510900, nfs::frontend::CustomTuningScreen::CurrentCarHasTuning);
NFS_DIAGNOSTIC_CODE(0x00510900, nfs::frontend::CustomTuningScreen::CurrentCarHasTuning);
