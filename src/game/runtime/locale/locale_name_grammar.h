#pragma once

#include <cstddef>

namespace nfs::runtime {

struct LocaleNameGrammar {
    char categorySeparator[4];
    char categoryNameTerminators[4];
    char assignment[4];
    char componentTerminators[4];
};
static_assert(offsetof(LocaleNameGrammar, categoryNameTerminators) == 4);
static_assert(offsetof(LocaleNameGrammar, assignment) == 8);
static_assert(offsetof(LocaleNameGrammar, componentTerminators) == 12);
static_assert(sizeof(LocaleNameGrammar) == 16);

inline const LocaleNameGrammar& LocaleGrammar() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    alignas(4) static constexpr LocaleNameGrammar grammar{";", "=;", "=", "_.,"};
    return grammar;
#else
    return *reinterpret_cast<const LocaleNameGrammar*>(0x008bd0e4u);
#endif
}

} // namespace nfs::runtime
