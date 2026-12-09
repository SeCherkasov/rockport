#include "game/frontend/save/memory_card.h"
#include "game/frontend/save/memory_card_publication.h"
#include "game/save/storage_interface.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
volatile MemoryCard* PendingCard() {
    return ReadPublishedMemoryCard();
}
}  // namespace

bool MemoryCard::IsIdle() {
    volatile MemoryCard* const card = PendingCard();
    if (card == nullptr) {
        return false;
    }
    const unsigned short mode = card->field_48;
    return mode == 0 || mode == 0xb;
}

unsigned MemoryCard::ResultCode() {
    volatile MemoryCard* const card = PendingCard();
    return card == nullptr ? 0 : card->field_4c;
}

unsigned char MemoryCard::StatusByte() {
    volatile MemoryCard* const card = PendingCard();
    return card == nullptr ? 0 : card->field_15;
}

void* MemoryCard::PendingContext() {
    return PendingCard()->field_cc;
}

void MemoryCard::ConfigureRequest(unsigned contextWord, const char* name,
                                  void* buffer, unsigned size) {
    ConfigureRequestBorrowed(contextWord, name, buffer, size);
}

// Native 5180BD/CA/DE/E7 can alias the global pointer or incoming words.
// Each receiver is refreshed before its corresponding late argument read;
// the final size is held before publishing the buffer.
void MemoryCard::ConfigureRequestBorrowed(
    const volatile unsigned& incomingContext, const char* const volatile& incomingName,
    void* const volatile& incomingBuffer, const volatile unsigned& incomingSize) {
    volatile MemoryCard* const initial = PendingCard();
    if (initial == nullptr) {
        return;
    }
    const char* const name = incomingName;
    initial->field_3c = name;
    volatile MemoryCard* const contextCard = PendingCard();
    const unsigned contextWord = incomingContext;
    contextCard->field_bc = contextWord;
    volatile MemoryCard* const bufferCard = PendingCard();
    void* const buffer = incomingBuffer;
    const unsigned size = incomingSize;
    bufferCard->field_44 = buffer;
    PendingCard()->field_c0 = size;
}

void MemoryCard::EnableSaveFlags() {
    volatile MemoryCard* const card = this;
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(0, 1);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 2);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 4);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 0x800);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 0x100);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 0x200);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 0x400);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 0x1000);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 0x2000);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 0x4000);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 0x8000);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 0x10000);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 0x20000);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 0x40000);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 0x80000);
}
}  // namespace nfs::frontend
