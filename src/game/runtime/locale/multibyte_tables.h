#pragma once

#include "game/runtime/locale/multibyte_state.h"

namespace nfs::runtime {
// Shared byte classification, code-page ranges and case conversion tables.
// The locking/publication of per-thread runtime records belongs to the caller.
class MultibyteTables final {
public:
    static void ResetSingleByte();
    static int InitializeDefault();
    static int Select(int codePage);
    static void PublishCaseMap();
    static int CurrentCodePage();
    static void PopulateSnapshot(volatile CodePageRecord& snapshot);

private:
    struct Storage {
        volatile int codePage;
        volatile int wideCharacters;
        volatile int locale;
        volatile unsigned short localeRanges[6];
        volatile unsigned char classification[0x101];
        volatile char caseMap[0x100];
        volatile unsigned initialized;

        volatile unsigned char& KindOf(unsigned code) {
            // The leading byte belongs to EOF.
            return classification[code + 1u];
        }
        void ClearClassification() {
            for (auto& kind : classification)
                kind = 0;
        }
        void ClearRanges() {
            for (auto& range : localeRanges)
                range = 0;
        }
    };
    static Storage storage_;

    static int ApplySelection(const volatile int& codePage);
};
} // namespace nfs::runtime
