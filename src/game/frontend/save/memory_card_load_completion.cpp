#include "game/frontend/screens/main_menu_transition.h"
#include "game/input/replay/session.h"
#include "game/frontend/database/frontend_database.h"
#include "game/frontend/save/memory_card.h"
#include "game/save/storage_interface.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
void HeapFree(void*);
}
namespace nfs::input {
void AddData_660230(const signed char*, int, int);
}
namespace nfs::sweep23 {
void ReadBytes_660190(unsigned char*, int, void*);
}
namespace nfs::shape21 {
template<unsigned Field> void NFS_THISCALL HeapFreeFieldThenClear(void*);
}
namespace nfs::frontend {
void SyncNarrowString_660320(char*, unsigned);

namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
volatile MemoryCard* CurrentCard() {
    return Global<MemoryCard*>(NFS_AT(bss_0091CB20));
}
void* ProfileDatabase() {
    return Global<void*>(NFS_AT(bss_0091CF90));
}
void TraceBuffer(void* buffer, int bytes) {
    if (::nfs::replay::PlaybackStateWord() != 0) {
        sweep23::ReadBytes_660190(static_cast<unsigned char*>(buffer), bytes,
                                 reinterpret_cast<void*>(9));
    }
    if (::nfs::replay::CaptureStateWord() != 0) {
        input::AddData_660230(static_cast<const signed char*>(buffer), bytes, 9);
    }
}

// The raw callback retains the terminal EAX of the accepted void cleanup.
// Its public caller discards these opaque bits; no result meaning is added.
__attribute__((noipa)) unsigned ReleaseProfileReply(void* database) {
    shape21::HeapFreeFieldThenClear<0x128>(database);
    unsigned reply;
    asm volatile("" : "=a"(reply) :: "memory");
    return reply;
}
}  // namespace

void MemoryCard::TraceLoadData() {
    volatile MemoryCard* card = CurrentCard();
    void* const header = const_cast<unsigned*>(&card->field_54);
    TraceBuffer(header, 8);

    card = CurrentCard();
    // Native 526CF4 holds the size before the buffer pointer at 526CFA.
    const unsigned sizeBits = card->field_c0;
    const int bytes = __builtin_bit_cast(int, sizeBits);
    void* const buffer = card->field_44;
    TraceBuffer(buffer, bytes);
}

void MemoryCard::ReleaseLoadBuffer() {
    void* const buffer = CurrentCard()->field_44;
    if (buffer != nullptr) {
        memory::HeapFree(buffer);
        // A release callback may replace the globally published card.
        CurrentCard()->field_44 = nullptr;
    }
}

unsigned MemoryCard::FinishLoadedProfile() {
    ReleaseLoadBuffer();
    return ReleaseProfileReply(ProfileDatabase());
}

unsigned MemoryCard::RejectLoadedProfile(bool resetStorage) {
    if (resetStorage) {
        volatile MemoryCard* const card = CurrentCard();
        auto* const storage = static_cast<save::StorageInterface*>(card->field_c8);
        card->field_1a = 0;
        storage->UpdateFlags(1, 0xffffffffu);
    }
    cFrontendDatabase::RestoreProfileBackup(
        static_cast<cFrontendDatabase*>(ProfileDatabase()));
    BroadcastCompletion(0xf35d144eu);
    return FinishLoadedProfile();
}

unsigned MemoryCard::AcceptLoadedProfile() {
    shape21::HeapFreeFieldThenClear<0x128>(ProfileDatabase());
    if (CurrentCard()->field_50 != 0) {
        ReleaseLoadBuffer();
        return BroadcastCompletion(0x461a18eeu);
    }

    At<unsigned char>(ProfileDatabase(), 3) = 1;
    CurrentCard()->field_24 = 0;
    void* const profile = At<void*>(ProfileDatabase(), 0x10);
    if (At<unsigned char>(profile, 0x38) != 0) {
        ReleaseLoadBuffer();
        const_cast<MemoryCard*>(CurrentCard())->BeginRun(1);
    } else {
        const unsigned mode = Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) & 0xf0u;
        const unsigned notice = mode == 0x20 ? 0xa4bb7ae1u : 0x461a18eeu;
        BroadcastCompletion(notice);
    }
    return FinishLoadedProfile();
}

unsigned MemoryCard::CompleteLoadBorrowed(char* const volatile& name) {
    RecordCallback(7);
    // Native 526CA7 reads the original formal only after the trace callback.
    SyncNarrowString_660320(name, 9);
    TraceLoadData();

    volatile MemoryCard* card = CurrentCard();
    const unsigned kind = card->field_54;
    const unsigned size = card->field_58;
    card->field_40 = 0;
    if (kind != 0x10d) {
        return RejectLoadedProfile(false);
    }

    // Native reloads the card after clearing its operation word, then holds
    // this size through the profile callback. Slot precedes the buffer read.
    card = CurrentCard();
    const unsigned expected = card->field_c0;
    if (size != expected || card->field_bc != 0) {
        return RejectLoadedProfile(false);
    }
    const unsigned slotBits = card->field_50;
    const int slot = __builtin_bit_cast(int, slotBits);
    auto* const buffer = static_cast<unsigned char*>(card->field_44);
    void* const database = ProfileDatabase();
    if (!static_cast<cFrontendDatabase*>(database)->ReadProfileSlot(buffer, expected, slot)) {
        return RejectLoadedProfile(true);
    }
    return AcceptLoadedProfile();
}

void MemoryCard::CompleteLoad(char* name) {
    CompleteLoadBorrowed(name);
}
}  // namespace nfs::frontend
