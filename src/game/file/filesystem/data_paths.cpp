#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/language/language_catalog.h"
#include "game/string/byte_string.h"
#include "game/file/filesystem/data_location.h"
#include "game/file/async/file_requests.h"
#include "game/file/async/operations.h"
#include "game/file/async/file_sync.h"
#include "game/file/streams/stream.h"
#include "game/string/string.h"
#include "platform/files.h"
#include "core/fill.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/numeric_primitives.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>
namespace nfs::str {
int FormatIgnoringSize(char*, int, const char*, ...);
}
namespace nfs::shape21 { bool StateIsOneOfSix(); }
namespace nfs::file {
bool AdoptSettings(void*);
namespace {
// Only these two members are consumed by path resolution. Adoption fills the
// original 0x50-byte settings record; the other bytes have no local meaning.
struct Settings {
    unsigned bytes;
    unsigned char unk_04[0x30];
    const char* directory;
    unsigned char unk_38[0x18];
};
static_assert(sizeof(Settings) == 0x50);
static_assert(offsetof(Settings, directory) == 0x34);
}
// Completion is collected even after failed Wait; its low word is the handle.
void GameDataLocation::ResolveInstalledFile(char* name) {
    unsigned op = FileRequests::Open(name, 1, 0x64, 0);
    int status = FileOperations::Wait(op);
    FileHandleRecord* answer = reinterpret_cast<FileHandleRecord*>(static_cast<unsigned>(FileOperations::Complete(op)));
    if (status == 1) {
        FileSync::Close(answer, 0x64);
        return;
    }
    Settings record;
    record.bytes = sizeof(record);
    AdoptSettings(&record);
    const char* const directory = record.directory;
    if (directory == nullptr) {
        return;
    }
    char joined[0xc8];
    ::nfs::str::Copy(joined, directory);
    ::nfs::str::Concat(joined, joined, name);
    op = FileRequests::Open(joined, 1, 0x64, 0);
    status = FileOperations::Wait(op);
    answer = reinterpret_cast<FileHandleRecord*>(static_cast<unsigned>(FileOperations::Complete(op)));
    if (status != 1) {
        return;
    }
    FileSync::Close(answer, 0x64);
    ::nfs::str::Copy(name, joined);
}

void GameDataLocation::BuildMoviePath(char* path, int size, const char* name,
                                      int language) {
    // Both literals behind the barrier, or GCC writes one as the other
    // plus eight.
    const char* const region =
        ::nfs::shape21::StateIsOneOfSix()
            ? ::nfs::Opaque(reinterpret_cast<const char*>(NFS_AT(rdata_0089B3BC)))
            : ::nfs::Opaque(reinterpret_cast<const char*>(NFS_AT(rdata_0089B3C4)));
    char drive[0x40];
    char suffix[0x40];
    ::nfs::str::Format(
        suffix, reinterpret_cast<const char*>(NFS_AT(rdata_0089B3B0, 0x8)),
        ::nfs::frontend::language::LanguageCatalog::NameForKey(static_cast<unsigned>(language)));
    ::nfs::str::FormatIgnoringSize(
        path, size, reinterpret_cast<const char*>(NFS_AT(rdata_0089B39C)),
        ::nfs::shared::EmptyText(), name, suffix, region,
        reinterpret_cast<const char*>(NFS_AT(rdata_0089B3B0)));
    Stream* stream = StreamService::Open(
        path, reinterpret_cast<const char*>(NFS_AT(lowercaseRToken)), 0x40);
    if (stream == nullptr) {
        const char letter = SelectedDrive();
        if (letter == 0) {
            return;
        }
        drive[0] = letter;
        drive[1] = ':';
        drive[2] = '\\';
        drive[3] = 0;
        const unsigned length = ::nfs::TextLength(path) + 1;
        ::nfs::CopyBlock(drive + ::nfs::TextLength(drive), path, length);
        stream = StreamService::Open(
            drive, reinterpret_cast<const char*>(NFS_AT(lowercaseRToken)), 0x40);
        if (stream == nullptr) {
            return;
        }
        ::nfs::CopyText(path, drive);
    }
    StreamService::Close(stream);
}

void GameDataLocation::CreateParentDirectories(const char* path) {
    char local[0x104];
    ::nfs::CopyText(local, path);
    char* cut = ::nfs::str::bytes::Find(local, 0x5c);
    for (;;) {
        while (cut != nullptr) {
            cut[0] = 0;
            if (::nfs::platform::files::CreateDirectory(local, nullptr) ==
                0) {
                ::nfs::platform::files::LastError();
            }
            cut[0] = 0x5c;
            cut = ::nfs::str::bytes::Find(cut + 1, 0x5c);
        }
        cut = ::nfs::str::bytes::Find(local, 0x2f);
        if (cut == nullptr) {
            return;
        }
    }
}
}  // namespace nfs::file
