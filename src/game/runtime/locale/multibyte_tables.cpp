#include "game/runtime/locale/multibyte_tables.h"
#include "game/runtime/locale/multibyte_state.h"

namespace nfs::runtime {
constinit MultibyteTables::Storage MultibyteTables::storage_{};

int MultibyteTables::CurrentCodePage() {
    return storage_.codePage;
}

void MultibyteTables::PopulateSnapshot(volatile CodePageRecord& snapshot) {
    snapshot.referenceCount = 0;
    snapshot.codePage = static_cast<unsigned>(storage_.codePage);
    snapshot.multibyte = storage_.wideCharacters;
    snapshot.locale = static_cast<unsigned>(storage_.locale);
    // The published record has five ranges; the working table has six.
    for (unsigned i = 0; i < 5; ++i)
        snapshot.localeRanges[i] = storage_.localeRanges[i];
    for (unsigned i = 0; i < 0x101; ++i)
        snapshot.classification[i] = storage_.classification[i];
    for (unsigned i = 0; i < 0x100; ++i)
        snapshot.caseMap[i] = static_cast<unsigned char>(storage_.caseMap[i]);
}

void MultibyteTables::ResetSingleByte() {
    storage_.ClearClassification();
    storage_.codePage = 0;
    storage_.wideCharacters = 0;
    storage_.locale = 0;
    storage_.ClearRanges();
    // Case conversion is published separately by the page selector.
}

int MultibyteTables::InitializeDefault() {
    if (storage_.initialized == 0) {
        MultibyteState::SetCodePage(-3);
        storage_.initialized = 1;
    }
    return 0;
}
} // namespace nfs::runtime
