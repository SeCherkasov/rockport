#include "game/runtime/record_search.h"
#include "game/file/archives/archive_directory.h"
#include <cstring>

namespace nfs::file {
int ArchiveDirectory::CompareKeys(const void* first, const void* second) {
    ArchiveKey key, entryKey;
    std::memcpy(&key, first, sizeof(key));
    std::memcpy(&entryKey, second, sizeof(entryKey));
    return static_cast<int>(key) - static_cast<int>(entryKey);
}
int ArchiveKeyTable::Find(unsigned key) const {
    auto* const entries = reinterpret_cast<ArchiveKeyEntry*>(const_cast<ArchiveKeyTable*>(this) + 1);
    const ArchiveKey wanted = static_cast<ArchiveKey>(key);
    const auto* const found = static_cast<const ArchiveKeyEntry*>(
        ::nfs::runtime::SortedRecordSearch::Find(&wanted, entries, count, sizeof(ArchiveKeyEntry), ArchiveDirectory::CompareKeys));
    return found == nullptr ? -1 : found->index;
}
ArchiveSection* ArchiveDirectory::Section() const {
    const auto* const offsets = reinterpret_cast<const ArchiveOffset*>(header_ + 1);
    return reinterpret_cast<ArchiveSection*>(reinterpret_cast<unsigned char*>(header_) + offsets[header_->activeSection]);
}
unsigned ArchiveDirectory::EntryCount() const { return static_cast<unsigned>(Section()->count); }
void* ArchiveDirectory::Entry(int number) const {
    int index = number;
    if (HasKeyTable() != 0) {
        const auto* const keys = reinterpret_cast<const ArchiveKeyTable*>(
            reinterpret_cast<const unsigned char*>(header_) + header_->keyTableOffset);
        index = keys->Find(static_cast<unsigned>(number));
    }
    ArchiveSection* const section = Section();
    if (index < 0 || index >= section->count) return nullptr;
    const auto* const offsets = reinterpret_cast<const ArchiveOffset*>(section + 1);
    return reinterpret_cast<unsigned char*>(section) + offsets[index];
}
}  // namespace nfs::file
