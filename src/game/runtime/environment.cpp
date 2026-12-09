#include "game/runtime/diagnostics/diagnostic_report.h"
#include "platform/imports.h"
#include "game/string/locale/text.h"
#include "game/runtime/environment.h"
#include "core/hook.h"
#include "game/runtime/failure_policy.h"
#include "game/thread/runtime_locks.h"
#include "game/memory/runtime_memory.h"
#include "game/string/byte_string.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "core/opaque.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::runtime {
namespace {
struct EnvironmentBlocks {
    char** volatile narrow;
    char** volatile initialNarrow;
    void** volatile wide;
};
constinit EnvironmentBlocks blocks{};
constinit int initialized = 0;

inline volatile int& InitializedFlag() {
    return initialized;
}
using WideToNarrow = int NFS_STDCALL(unsigned, unsigned long, const void*, int, char*, int, const char*, int*);
WideToNarrow* WideToNarrowImport() { return *OpaqueAt<WideToNarrow*>(NFS_IMPORT_AT(WideCharToMultiByte)); }
using SetHostVariable = int NFS_STDCALL(const char*, const char*);
SetHostVariable* SetEnvironmentVariable() { return *OpaqueAt<SetHostVariable*>(NFS_IMPORT_AT(SetEnvironmentVariableA)); }
struct Lookup { const char* name; char* value = nullptr; };
void FindLocked(void* payload) {
    auto& lookup = *static_cast<Lookup*>(payload);
    lookup.value = Environment::Find(lookup.name);
}
void UnlockEnvironment(void*) { thread::ThreadRuntimeLocks::Unlock(7); }
}

void Environment::InstallNarrowBlock(char** block) {
    blocks.narrow = block;
    InitializedFlag() = 1;
}

void Environment::CaptureInitialBlock() {
    blocks.initialNarrow = blocks.narrow;
}

char* Environment::Read(const char* name) {
    thread::ThreadRuntimeLocks::Lock(7);
    Lookup lookup{name};
    // Original 0x7e5a50 arms its finally only after acquiring lock 7.
    platform::RunWithRuntimeCleanup(FindLocked, UnlockEnvironment, &lookup);
    return lookup.value;
}

char* Environment::Find(const char* name) {
    char** entry = blocks.narrow;
    if (InitializedFlag() == 0) {
        return nullptr;
    }
    if (entry == nullptr && blocks.wide != nullptr) {
        if (Environment::ImportWide() != 0) {
            return nullptr;
        }
        entry = blocks.narrow;
    }
    if (entry == nullptr || name == nullptr) {
        return nullptr;
    }
    const unsigned length = str::bytes::Length(name);
    for (; *entry != nullptr; ++entry) {
        if (str::bytes::Length(*entry) > length &&
            (*entry)[length] == '=' &&
            str::LocaleText::CompareBounded(*entry, name, length) == 0) {
            return *entry + length + 1;
        }
    }
    return nullptr;
}

int Environment::FindSlot(const char* name, unsigned length) {
    char** const base = blocks.narrow;
    char** entry = base;
    for (; *entry != nullptr; ++entry) {
        if (str::LocaleText::CompareBounded(name, *entry, length) != 0) {
            continue;
        }
        if ((*entry)[length] == '=' || (*entry)[length] == 0) {
            return static_cast<int>(entry - base);
        }
    }
    return -static_cast<int>(entry - base);
}

int Environment::ImportWide() {
    char* narrow = nullptr;
    void** wide = blocks.wide;
    while (*wide != nullptr) {
        const int needed = WideToNarrowImport()(0u, 0u, *wide, -1, nullptr, 0,
                                                nullptr, nullptr);
        if (needed == 0) {
            return -1;
        }
        narrow = static_cast<char*>(
            ::nfs::memory::runtime::Allocate(static_cast<unsigned>(needed)));
        if (narrow == nullptr) {
            return -1;
        }
        if (WideToNarrowImport()(0u, 0u, *wide, -1, narrow, needed, nullptr,
                                 nullptr) == 0) {
            ::nfs::memory::runtime::Release(narrow);
            return -1;
        }
        if (Assign(&narrow, 0) < 0 &&
            narrow != nullptr) {
            ::nfs::memory::runtime::Release(narrow);
            narrow = nullptr;
        }
        ++wide;
    }
    return 0;
}

char** Environment::Clone(char** source) {
    int count = 0;

    if (source == nullptr) {
        return nullptr;
    }

    char** walk = source;
    for (;;) {
        char* const entry = *walk;
        ++walk;
        if (entry == nullptr) {
            break;
        }
        ++count;
    }

    char** const table = static_cast<char**>(memory::runtime::Allocate(static_cast<unsigned>(count) * 4u + 4u));
    char** const answer = table;
    if (table == nullptr) {
        FailurePolicy::ReportAndExit(9);
    }

    walk = source;
    char** cursor = table;
    while (*walk != nullptr) {
        *cursor = static_cast<char*>(
            memory::runtime::Allocate(::nfs::str::bytes::Length(*walk) + 1u));
        if (*cursor != nullptr) {
            str::bytes::Copy(*cursor, *walk);
        }
        ++walk;
        ++cursor;
    }
    *cursor = nullptr;

    return answer;
}

int Environment::Assign(char** option, int primary) {
    int result = 0;

    if (option == nullptr) {
        if (::nfs::runtime::DiagnosticReport::Report(2, OpaqueAt<const char>(NFS_AT(rdata_008BF1BC)), 0x5a,
                                          nullptr, OpaqueAt<const char>(NFS_AT(rdata_008BF1C8))) == 1) {
            __asm__ volatile("int3");
        }
        return -1;
    }

    char* const entry = *option;
    if (entry == nullptr) {
        return -1;
    }
    char* const equal = str::LocaleText::FindCharacter(entry, '=');
    if (equal == nullptr || equal == entry) {
        return -1;
    }

    // A name with nothing behind the '=' is a removal, not a setting.
    const int removing = equal[1] == '\0' ? 1 : 0;

    // The loader's block is shared until the first write; take a copy of it
    // before anything here starts editing entries.
    if (blocks.narrow == blocks.initialNarrow) {
        blocks.narrow = Clone(blocks.narrow);
    }

    if (blocks.narrow == nullptr) {
        if (primary != 0 && blocks.wide != nullptr) {
            // The wide block is there and this call speaks for it, so the
            // narrow one is built out of it rather than started empty.
            if (ImportWide() != 0) {
                return -1;
            }
        } else {
            // Nothing to remove from a block that does not exist.
            if (removing != 0) {
                return 0;
            }
            if (blocks.narrow == nullptr) {
                blocks.narrow = static_cast<char**>(memory::runtime::Allocate(4u));
                if (blocks.narrow == nullptr) {
                    return -1;
                }
                *blocks.narrow = nullptr;
            }
            if (blocks.wide == nullptr) {
                blocks.wide = static_cast<void**>(memory::runtime::Allocate(4u));
                if (blocks.wide == nullptr) {
                    return -1;
                }
                *blocks.wide = nullptr;
            }
        }
    }

    char** block = blocks.narrow;
    int index = FindSlot(
        entry, static_cast<unsigned>(equal - entry));

    if (index >= 0 && block[0] != nullptr) {
        // The name is already in the block: its old string goes back to the
        // heap either way, and what follows decides what stands in its place.
        memory::runtime::Release(block[index]);
        if (removing != 0) {
            for (; block[index] != nullptr; ++index) {
                block[index] = block[index + 1];
            }
            block = static_cast<char**>(memory::runtime::Resize(blocks.narrow, static_cast<unsigned>(index) * 4u, true));
            // A shrink that fails leaves the block where it was, which is
            // still correct: it is merely longer than it needs to be.
            if (block != nullptr) {
                blocks.narrow = block;
            }
        } else {
            block[index] = entry;
            *option = nullptr;
        }
    } else if (removing != 0) {
        // Nothing to remove, so the string the caller handed over is simply
        // dropped -- and it is this path that frees it rather than the tail.
        memory::runtime::Release(entry);
        *option = nullptr;
        return 0;
    } else {
        // A miss answers minus the length of the block, so the sign comes off
        // and what is left is where the terminator stands.
        if (index < 0) {
            index = -index;
        }
        block = static_cast<char**>(memory::runtime::Resize(blocks.narrow, static_cast<unsigned>(index) * 4u + 8u, true));
        if (block == nullptr) {
            return -1;
        }
        block[index] = entry;
        block[index + 1] = nullptr;
        *option = nullptr;
        blocks.narrow = block;
    }

    if (primary != 0) {
        // Win32 wants the name and the value apart, so a copy is cut in two
        // at the '='. Two bytes more than the text is what the original asks
        // for: the terminator of the name and the terminator of the value.
        char* const copy = static_cast<char*>(memory::runtime::Allocate(::nfs::str::bytes::Length(entry) + 2u));
        if (copy != nullptr) {
            ::nfs::str::bytes::Copy(copy, entry);
            char* value = copy + (equal - entry);
            *value = '\0';
            ++value;
            if (SetEnvironmentVariable()(
                    copy, removing != 0 ? nullptr : value) == 0) {
                result = -1;
            }
            memory::runtime::Release(copy);
        }
    }

    if (removing != 0) {
        memory::runtime::Release(entry);
    }
    return result;
}
}

NFS_BIND_CODE(0x007e5a50, nfs::runtime::Environment::Read);
NFS_DIAGNOSTIC_CODE(0x007e5a50, nfs::runtime::Environment::Read);
NFS_BIND_CODE(0x007e76a0, nfs::runtime::Environment::Assign);
NFS_DIAGNOSTIC_CODE(0x007e76a0, nfs::runtime::Environment::Assign);
NFS_BIND_CODE(0x007e5ac0, nfs::runtime::Environment::Find);
NFS_DIAGNOSTIC_CODE(0x007e5ac0, nfs::runtime::Environment::Find);
NFS_BIND_CODE(0x007e7a20, nfs::runtime::Environment::FindSlot);
NFS_DIAGNOSTIC_CODE(0x007e7a20, nfs::runtime::Environment::FindSlot);
NFS_BIND_CODE(0x007e6fa0, nfs::runtime::Environment::ImportWide);
NFS_DIAGNOSTIC_CODE(0x007e6fa0, nfs::runtime::Environment::ImportWide);
NFS_BIND_CODE(0x007e7aa0, nfs::runtime::Environment::Clone);
NFS_DIAGNOSTIC_CODE(0x007e7aa0, nfs::runtime::Environment::Clone);
