#include "game/runtime/locale/resources.h"
#include "game/runtime/locale/conversion_category.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"

namespace nfs::runtime {
namespace {
volatile LocaleSharedData* SharedData() {
    return reinterpret_cast<volatile LocaleSharedData*>(LocaleConversionCategory::CurrentTable());
}
volatile LocaleSharedData* BuiltinData() {
    return reinterpret_cast<volatile LocaleSharedData*>(LocaleConversionCategory::BuiltinTable());
}
}  // namespace

void LocaleTableReference::ReleaseTexts(LocaleTableReference* table) {
    if (table == nullptr) return;
    // The first two seven-string groups release their first entry last.
    // Each field is read after the preceding release callback completes.
    static constexpr unsigned order[43] = {
        1, 2, 3, 4, 5, 6, 0, 8, 9, 10, 11, 12, 13, 7,
        14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25,
        26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37,
        38, 39, 40, 41, 42
    };
    volatile LocaleTableReference& data = *table;
    for (unsigned index : order) memory::runtime::Release(data.texts[index]);
}

void LocaleSharedData::ReleaseNumericStrings(LocaleSharedData* record) {
    if (record == nullptr) return;
    volatile LocaleSharedData& data = *record;
    for (unsigned index = 0; index != 3; ++index) {
        if (data.numericStrings[index] != SharedData()->numericStrings[index] &&
            data.numericStrings[index] != BuiltinData()->numericStrings[index]) {
            memory::runtime::Release(data.numericStrings[index]);
        }
    }
}

void LocaleSharedData::ReleaseMonetaryStrings(LocaleSharedData* record) {
    if (record == nullptr) return;
    volatile LocaleSharedData& data = *record;
    for (unsigned index = 0; index != 7; ++index) {
        volatile LocaleSharedData* const bound = SharedData();
        void* const held = data.monetaryStrings[index];
        if (held != bound->monetaryStrings[index] &&
            held != BuiltinData()->monetaryStrings[index]) {
            memory::runtime::Release(held);
        }
    }
}
}  // namespace nfs::runtime

NFS_BIND_CODE(0x007e14a0, nfs::runtime::LocaleTableReference::ReleaseTexts);
NFS_DIAGNOSTIC_CODE(0x007e14a0, nfs::runtime::LocaleTableReference::ReleaseTexts);
NFS_BIND_CODE(0x007e1af0, nfs::runtime::LocaleSharedData::ReleaseNumericStrings);
NFS_DIAGNOSTIC_CODE(0x007e1af0, nfs::runtime::LocaleSharedData::ReleaseNumericStrings);
NFS_BIND_CODE(0x007e1f90, nfs::runtime::LocaleSharedData::ReleaseMonetaryStrings);
NFS_DIAGNOSTIC_CODE(0x007e1f90, nfs::runtime::LocaleSharedData::ReleaseMonetaryStrings);
