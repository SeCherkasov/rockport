#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/input/replay/session.h"
#include "game/frontend/save/memory_card.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/packages/package_manager.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void ReportChange_660200(void*, void*, void*);
void* ResolveThenReport_660270(void*, void*, void*);
void SyncNarrowString_660320(char*, unsigned);

namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> volatile T& At(void* subject, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(subject) + offset);
}
volatile MemoryCard* CurrentCard() {
    return Global<MemoryCard*>(NFS_AT(bss_0091CB20));
}
void* Word(unsigned value) {
    return reinterpret_cast<void*>(value);
}
unsigned Track(void* value, unsigned width) {
    return reinterpret_cast<unsigned>(ResolveThenReport_660270(value, Word(width), Word(9)));
}
}  // namespace

void MemoryCard::RecordCallback(unsigned tag) {
    if (::nfs::replay::CaptureStateWord() != 0) {
        ReportChange_660200(Word(tag), Word(8), Word(9));
    }
}

void MemoryCard::ReportIdleState() {
    if (CurrentCard()->field_1e == 0) {
        RecordCallback(2);
    }
}

void MemoryCard::ReportPairReceived() {
    RecordCallback(4);
}

int MemoryCard::AcknowledgeRecord() {
    RecordCallback(6);
    return 0;
}

void MemoryCard::ReportStatusNotification() {
    RecordCallback(9);
}

unsigned MemoryCard::DecodeRequestValueBorrowed(const volatile unsigned& value) {
    RecordCallback(0xc);
    return Track(Word(value), 0x10);
}

unsigned MemoryCard::DecodeRequestValue(unsigned value) {
    return DecodeRequestValueBorrowed(value);
}

int MemoryCard::ResolveSaveBufferBorrowed(volatile MemoryCardBufferQuery& incoming) {
    RecordCallback(0x11);
    SyncNarrowString_660320(static_cast<char*>(incoming.name), 9);
    const unsigned kind = Track(incoming.kind, 0x20);
    const unsigned token = Track(incoming.token, 0x20);
    if (kind != 8) {
        return 1;
    }
    volatile MemoryCard* const card = CurrentCard();
    if (token != card->field_c0) {
        return 1;
    }
    void* const buffer = card->field_44;
    void** const output = incoming.buffer;
    *static_cast<void* volatile*>(output) = buffer;
    // 519358 reloads the card, then 51935E reloads the other output word.
    // The first output may alias either the global or the incoming packet.
    const unsigned fresh = reinterpret_cast<unsigned>(CurrentCard());
    void** const sizeOutput = incoming.bufferSize;
    *static_cast<void* volatile*>(sizeOutput) = Word(fresh + offsetof(MemoryCard, field_54));
    return 0;
}

int MemoryCard::ResolveSaveBuffer(MemoryCardBufferQuery incoming) {
    return ResolveSaveBufferBorrowed(incoming);
}

unsigned MemoryCard::ChooseSaveSelectionAnnouncement(
    unsigned choice, unsigned mode, void* const volatile& originalChoice) {
    if (mode == 1) {
        return choice != 0 ? 0x8867412du : 0x54b3ac6cu;
    }
    const char* const name = reinterpret_cast<const char*>(NFS_AT(rdata_0089B810));
    void* found;
    if (Global<int>(NFS_AT(bss_0091D218)) > 0) {
        found = FEPackageManager::Current()->FindPackage(name);
    } else {
        void* const wrapper = Global<void*>(NFS_AT(publishedFrontendController));
        auto* const engine = At<FEngine*>(wrapper, 0);
        found = engine->activePackages.FindByName(name);
    }
    if (found != nullptr) {
        return 0xeb29392au;
    }
    if (CurrentCard()->field_23 != 0) {
        return 0x8867412du;
    }
    // Native 5192AD uses the original physical choice after package callbacks.
    return reinterpret_cast<unsigned>(originalChoice);
}

void MemoryCard::OpenSaveSelectionBorrowed(
    void* const volatile& choice, void* const volatile& mode) {
    RecordCallback(0x12);
    const unsigned heldChoice = Track(choice, 0x10);
    const unsigned heldMode = Track(mode, 0x10);
    CurrentCard()->field_40 = 0;
    CurrentCard()->field_2c = heldMode == 1 || heldMode == 2 ? 1 : 0;
    const unsigned key = ChooseSaveSelectionAnnouncement(heldChoice, heldMode, choice);
    BroadcastSaveSessionAnnouncement(key);
}

void MemoryCard::OpenSaveSelection(void* choice, void* mode) {
    OpenSaveSelectionBorrowed(choice, mode);
}
}  // namespace nfs::frontend
