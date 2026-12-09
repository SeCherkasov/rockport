#include "game/file/filesystem/platform_settings.h"
#include "game/memory/pools/platform_block_transfers.h"
#include "game/string/byte_string.h"
#include "game/file/filesystem/search_paths.h"
#include "game/file/filesystem/system.h"
#include "core/fill.h"
#include "core/opaque.h"

namespace nfs::file {
namespace {
const char* SearchPathSeparator() {
    alignas(4) static constexpr char separator[4] = ";";
    return separator;
}

bool SameText(const char* left, const char* right) {
    for (;;) {
        left = ::nfs::Opaque(left);
        right = ::nfs::Opaque(right);
        if (left[0] != right[0]) {
            return false;
        }
        if (left[0] == '\0') {
            return true;
        }
        if (left[1] != right[1]) {
            return false;
        }
        if (left[1] == '\0') {
            return true;
        }
        left += 2;
        right += 2;
    }
}
}
// 7ed17b: separators are trimmed after splitting; empty entries retain the
// original preceding-byte access. The input may alias the cleared arena.
void SearchPaths::Set(const char* text) {
    FileSystem* const fs = FileSystem::Current();
    ::nfs::memory::PlatformBlockTransfers::Clear(fs->pathStorage, FileSettings().searchPathBytes);
    ::nfs::memory::PlatformBlockTransfers::Clear(fs->searchPaths, FileSettings().searchPathCount * 4u);

    char* const storage = reinterpret_cast<char*>(fs->pathStorage);
    ::nfs::CopyText(storage, text);

    const char** table = fs->searchPaths;
    table[0] = storage;

    unsigned count = 1;
    char* cursor = storage;
    for (;;) {
        char* const semicolon = ::nfs::str::bytes::Find(cursor, ';');
        if (semicolon == nullptr) {
            break;
        }
        const char before = semicolon[-1];
        semicolon[0] = '\0';
        if (before == '/' || before == '\\') {
            semicolon[-1] = '\0';
        }
        table = FileSystem::Current()->searchPaths;
        cursor = semicolon + 1;
        table[count] = cursor;
        ++count;
    }

    table = FileSystem::Current()->searchPaths;
    char* const last = const_cast<char*>(table[count - 1]);
    char* const end = last + ::nfs::TextLength(last);
    if (end[-1] == '/' || end[-1] == '\\') {
        end[-1] = '\0';
    }
}

// 7ed243: only low-byte value 1 means prepend. The arena is joined in place
// before capturing the source used to rebuild it.
void SearchPaths::Add(const char* text, unsigned char prepend) {
    char* cursor = reinterpret_cast<char*>(FileSystem::Current()->pathStorage);
    while (cursor[1] != '\0') {
        while (*cursor != '\0') {
            ++cursor;
        }
        if (cursor[1] == '\0' && cursor[2] != '\0') {
            ++cursor;
        }
        *cursor = ';';
    }
    *cursor = '\0';
    const unsigned size = FileSettings().searchPathBytes;
    char* const block =
        static_cast<char*>(__builtin_alloca((size + 3) & ~3u));
    ::nfs::memory::PlatformBlockTransfers::Clear(block, size);
    const char* const separator = SearchPathSeparator();
    const char* const list = reinterpret_cast<const char*>(FileSystem::Current()->pathStorage);
    const char* first = list;
    const char* last = text;
    if (prepend == 1) {
        first = text;
        last = list;
    }
    ::nfs::CopyText(block, first);
    ::nfs::CopyText(block + ::nfs::TextLength(block), separator);
    ::nfs::CopyText(block + ::nfs::TextLength(block), last);
    Set(block);
}

unsigned char SearchPaths::Remove(const char* name) {
    const int count = FileSettings().searchPathCount;
    FileSystem* const system = FileSystem::Current();
    int index = 0;
    if (count > 0) {
        const char** entry = system->searchPaths;
        do {
            const char* const text = *entry;
            if (text == nullptr) {
                return 0;
            }
            if (SameText(text, name)) {
                break;
            }
            ++index;
            ++entry;
        } while (index < count);
    }
    if (index == count) {
        return 0;
    }
    char* cursor = reinterpret_cast<char*>(system->pathStorage);
    while (cursor[1] != '\0') {
        while (*cursor != '\0') {
            cursor = ::nfs::Opaque(cursor) + 1;
        }
        if (cursor[1] == '\0' && cursor[2] != '\0') {
            ++cursor;
            *cursor = '/';
        }
        *cursor = ';';
    }
    *cursor = '\0';
    const char* const found = ::nfs::str::bytes::FindSubstring(
        reinterpret_cast<char*>(system->pathStorage), name);
    const unsigned size = FileSettings().searchPathBytes;
    char* const block =
        static_cast<char*>(__builtin_alloca((size + 3u) & ~3u));
    ::nfs::memory::PlatformBlockTransfers::Clear(block, size);
    const char* const joined =
        reinterpret_cast<char*>(FileSystem::Current()->pathStorage);
    ::nfs::str::bytes::CopyPadded(
        block, joined, static_cast<unsigned>(found - joined));
    const char* const rest = found + ::nfs::TextLength(name) + 1;
    const unsigned bytes = ::nfs::TextLength(rest) + 1u;
    char* const end = block + ::nfs::TextLength(block);
    ::nfs::CopyBlock(end, rest, bytes);
    Set(block);
    return 1;
}
}  // namespace nfs::file
