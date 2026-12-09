#pragma once

namespace nfs::car {
// Fixed render-name vocabularies. Identifiers and case-folded ordinals are
// separate domains; callers must retain the corresponding failure sentinel.
class CarRenderNameDirectory {
public:
    static unsigned FindExtendedId(const char* name);
    static unsigned FindId(const char* name);
    static const char* NameAt(int index);
    static int FindCaseFoldedIndex(const char* name);
};
}  // namespace nfs::car
