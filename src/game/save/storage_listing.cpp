#include "game/string/byte_string.h"
#include "game/save/storage.h"
#include "game/save/storage_path.h"
#include "game/save/requests.h"
#include "game/file/descriptors/open.h"
#include "game/file/descriptors/registry.h"
#include "game/file/filesystem/directory.h"
#include "core/fill.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include <cstring>
namespace nfs::sweep53 {
int SecondsSince2000_7f4213(int stamp);
}
namespace nfs::net {

void NFS_THISCALL MarkMatches_7f62af(void*, void*);
}

namespace nfs::save {
namespace {
// These words are shared with the front end's directory record.
enum DirectoryRecordWord : unsigned {
    kEntryStatus = 0,
    kEntrySize,
    kPayloadSize,
    kCreatedTime,
    kModifiedTime,
    kAccessedTime,
};
constexpr unsigned kHeaderBytes = sizeof(SaveFileHeader);

// Listings borrow name until the next operation on the shared search record.
constinit file::DirectoryEntry listingScratch{};

static_assert(alignof(file::DirectoryEntry) == 4);
static_assert(offsetof(file::DirectoryEntry, attributes) == 0x00);
static_assert(offsetof(file::DirectoryEntry, created) == 0x04);
static_assert(offsetof(file::DirectoryEntry, accessed) == 0x08);
static_assert(offsetof(file::DirectoryEntry, modified) == 0x0c);
static_assert(offsetof(file::DirectoryEntry, size) == 0x10);

void FinishListing(volatile StorageListing& listing, int handle) {
    listing.status = 9;
    file::DirectorySearch::Close(handle);
    listing.handle = 0;
}
}

void StorageListing::Advance(const char* pattern) {
    auto* const scratch = &listingScratch;
    const volatile file::DirectoryEntry& result = *scratch;
    volatile StorageListing& listing = *this;
    ZeroWordsBlock(scratch, sizeof(*scratch) / sizeof(unsigned));

    const int current = listing.handle;
    const bool first = current == 0;
    if (first) {
        const int opened = file::DirectorySearch::First(pattern, scratch);
        listing.handle = opened;
        if (opened == -1) {
            FinishListing(listing, opened);
            return;
        }
    } else if (file::DirectorySearch::Next(current, scratch) != 0) {
        FinishListing(listing, listing.handle);
        return;
    }

    listing.status = 0;
    listing.isDirectory = (result.attributes >> 4) & 1u;
    volatile StorageFileRecord& record = listing.entry;
    record.name = scratch->name;

    const unsigned size = result.size;
    if (size == 0u) {
        record.unk_04[kEntryStatus] = 8;
        return;
    }
    if (first) {
        const int payload = __builtin_bit_cast(int, size - kHeaderBytes);
        record.unk_04[kEntrySize] = size;
        record.unk_04[kPayloadSize] = payload < 0 ? 0u : static_cast<unsigned>(payload);
        record.unk_04[kEntryStatus] = payload < 0 ? 8u : 0u;
    } else {
        record.unk_04[kEntryStatus] = 0;
        record.unk_04[kEntrySize] = result.size;
        record.unk_04[kPayloadSize] = result.size - kHeaderBytes;
    }

    record.unk_04[kCreatedTime] = sweep53::SecondsSince2000_7f4213(result.created);
    record.unk_04[kModifiedTime] = sweep53::SecondsSince2000_7f4213(result.modified);
    record.unk_04[kAccessedTime] = sweep53::SecondsSince2000_7f4213(result.accessed);
}

void SaveStorageBackend::ProcessFind() {
    auto* const self = this;
    auto* const copy =
    ::nfs::str::bytes::CopyPadded;

    StoragePath pattern;
    JoinStoragePath(pattern, self->rootPath, self->directoryName);
    self->directories.Reset();
    self->directories.Advance(pattern);

    while (self->directories.status == 0) {
        if (self->directories.isDirectory == 1) {
            const char* const name = self->directories.entry.name;
            const bool dot = name[0] == '.' && name[1] == '\0';
            const bool dots =
            !dot && name[0] == '.' && name[1] == '.' && name[2] == '\0';
            // Reserved for local save snapshots, never an in-game profile.
            const bool backups = std::strcmp(name, "backups") == 0;
            if (!dot && !dots && !backups) {
                self->foundFile = 0;
                self->foundDirectory = 1;
                FillWords(self->directoryName, 0u, 8u);
                FillWords(self->selectedName, 0u, 8u);
                copy(self->directoryName, self->directories.entry.name, 0x1f);
                if (self->splitNames == 0) {
                    FillWords(self->fileName, 0u, 8u);
                    copy(self->fileName, self->directoryName, 0x1f);
                }
                self->foundEntry.Reset();
                StoragePath folder;
                JoinStoragePath(folder, self->rootPath, self->directoryName, self->fileName);
                self->files.Reset();
                self->files.Advance(folder);
                if (self->files.status == 0 && self->files.isDirectory == 0) {
                    copy(self->selectedName, self->files.entry.name,
                        0x1f);
                    CopyWords(reinterpret_cast<char*>(&self->foundEntry), reinterpret_cast<char*>(&self->files.entry.name), 9);
                    self->foundFile = 1;
                    file::DirectorySearch::Close(
                        self->files.handle);
                    self->files.handle = 0;
                }
                char joined[0x40];
                char* entryName = nullptr;
                if (self->splitNames == 0) {
                    entryName = self->directoryName;
                } else if (self->foundFile != 0) {
                    FillWords(joined, 0u, 0x10u);
                    JoinStoragePath(joined, self->directoryName, self->selectedName);
                    entryName = joined;
                }
                if (entryName != nullptr) {
                    self->foundEntry.name = entryName;
                    net::MarkMatches_7f62af(
                        self->requests, reinterpret_cast<char*>(&self->foundEntry));
                }
            }
        }
        self->directories.Advance(pattern);
    }

    self->outcome = 0;
    const unsigned char flag = self->splitNames == 0
    ? self->foundDirectory
    : self->foundFile;
    const int code = flag != 0 ? 0 : 9;
    self->operation = 0;
    self->code = code;
    self->requests->Complete(0, code, nullptr);
}
}  // namespace nfs::save
