#include "game/file/descriptors/io.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/file/descriptors/registry.h"
#include "game/runtime/thread_errors.h"
#include "platform/files.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#include <bit>

namespace nfs::file {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
void* OsHandle(int handle) { return reinterpret_cast<void*>(DescriptorRegistry::Record(handle).nativeHandle); }
int OsFile(int handle) { return static_cast<char>(DescriptorRegistry::Record(handle).flags); }
void SetOsFile(int handle, int flags) { DescriptorRegistry::Record(handle).flags = static_cast<unsigned char>(flags); }
int PushedBack(int handle) { return DescriptorRegistry::Record(handle).lookAhead; }
void SetPushedBack(int handle, int character) { DescriptorRegistry::Record(handle).lookAhead = static_cast<char>(character); }
}  // namespace

// The caller holds the descriptor's section. Fetch records again after system
// calls: the banks and the byte flags remain shared runtime storage.
int DescriptorIO::ReadLocked(int handle, char* buffer, int count) {
    int   total  = 0;
    char* target = buffer;
    if (count == 0) {
        return 0;
    }
    if ((OsFile(handle) & 0x2) != 0) {
        return 0;
    }
    if ((OsFile(handle) & 0x48) != 0 && PushedBack(handle) != 0xa) {
        *target = static_cast<char>(PushedBack(handle));
        target += 1;
        total += 1;
        count = static_cast<int>(static_cast<unsigned>(count) - 1u);
        SetPushedBack(handle, 0xa);
    }
    unsigned taken = 0;
    if (::nfs::platform::files::Read(OsHandle(handle), target,
                                         static_cast<unsigned>(count), &taken,
                                         nullptr) == 0) {
        const int failure = static_cast<int>(::nfs::platform::files::LastError());
        if (failure == 5) {
            ::nfs::runtime::ThreadErrors::Number() = 9;
            ::nfs::runtime::ThreadErrors::SystemCode() = failure;
            return -1;
        }
        if (failure == 0x6d) {
            return 0;
        }
        ::nfs::runtime::ThreadErrors::RecordSystemError(failure);
        return -1;
    }
    total = static_cast<int>(static_cast<unsigned>(total) + taken);
    if ((OsFile(handle) & 0x80) == 0) {
        return total;
    }
    if (taken != 0 && *buffer == 0xa) {
        SetOsFile(handle, OsFile(handle) | 0x4);
    } else {
        SetOsFile(handle, OsFile(handle) & ~0x4);
    }
    char* write = buffer;
    char* read  = write;
    while (read < buffer + total) {
        if (*read == 0x1a) {
            if ((OsFile(handle) & 0x40) == 0) {
                SetOsFile(handle, OsFile(handle) | 0x2);
            }
            break;
        }
        if (*read != 0xd) {
            *write = *read;
            write += 1;
            read += 1;
            continue;
        }
        if (read < buffer + total - 1) {
            if (read[1] == 0xa) {
                read += 2;
                *write = 0xa;
                write += 1;
            } else {
                *write = *read;
                write += 1;
                read += 1;
            }
            continue;
        }
        read += 1;
        int  failure = 0;
        char extra   = 0;
        if (::nfs::platform::files::Read(OsHandle(handle), &extra, 1, &taken,
                                             nullptr) == 0) {
            failure = static_cast<int>(::nfs::platform::files::LastError());
        }
        if (failure != 0 || taken == 0) {
            *write = 0xd;
            write += 1;
        } else if ((OsFile(handle) & 0x48) != 0) {
            if (extra == 0xa) {
                *write = 0xa;
                write += 1;
            } else {
                *write = 0xd;
                write += 1;
                SetPushedBack(handle, extra);
            }
        } else if (write == buffer && extra == 0xa) {
            *write = 0xa;
            write += 1;
        } else {
            file::DescriptorRegistry::SeekLocked(handle, -1, 1);
            if (extra != 0xa) {
                *write = 0xd;
                write += 1;
            }
        }
    }
    total = static_cast<int>(write - buffer);
    return total;
}

int DescriptorIO::WriteLocked(int handle, const char* buffer, unsigned count) {
    const unsigned cookie = runtime::StackCookie::Capture();
    unsigned written = 0;
    unsigned inserted = written;
    int failure = 0;
    int result;

    if (count == 0) {
        result = 0;
        goto done;
    }

    if ((OsFile(handle) & 0x20) != 0) {
        file::DescriptorRegistry::Seek64Locked(handle, 0, 0, 2);
    }

    if ((OsFile(handle) & 0x80) != 0) {
        // 7dbd9b admits a 0x400-byte chunk; its last LF emits two bytes.
        // Keep that chunk boundary and provide storage for the emitted pair.
        char room[0x401];
        const char* read = buffer;
        unsigned done = 0;
        while (static_cast<unsigned>(read - buffer) < count) {
            char* write = &room[0];
            while (write - &room[0] < 0x400 &&
                   static_cast<unsigned>(read - buffer) < count) {
                const char ch = *read;
                read += 1;
                if (ch == 0xa) {
                    inserted += 1;
                    *write = 0xd;
                    write += 1;
                }
                *write = ch;
                write += 1;
            }
            if (::nfs::platform::files::Write(
                    OsHandle(handle), &room[0],
                    static_cast<unsigned>(write - &room[0]), &done,
                    nullptr) == 0) {
                failure = static_cast<int>(::nfs::platform::files::LastError());
                break;
            }
            written += done;
            if (static_cast<int>(done) < write - &room[0]) {
                break;
            }
        }
    } else {
        unsigned done = 0;
        if (::nfs::platform::files::Write(OsHandle(handle), buffer, count,
                                              &done, nullptr) != 0) {
            failure = 0;
            written = done;
        } else {
            failure = static_cast<int>(::nfs::platform::files::LastError());
        }
    }

    if (written != 0) {
        result = static_cast<int>(written - inserted);
        goto done;
    }

    if (failure != 0) {
        // A handle opened for reading is refused by the system as access
        // denied, and the C library has its own word for that.
        if (failure == 5) {
            ::nfs::runtime::ThreadErrors::Number() = 9;
            ::nfs::runtime::ThreadErrors::SystemCode() = failure;
        } else {
            ::nfs::runtime::ThreadErrors::RecordSystemError(failure);
        }
        result = -1;
        goto done;
    }

    if ((OsFile(handle) & 0x40) != 0 && *buffer == 0x1a) {
        result = 0;
        goto done;
    }

    ::nfs::runtime::ThreadErrors::Number() = 0x1c;
    ::nfs::runtime::ThreadErrors::SystemCode() = 0;
    result = -1;

done:
    return std::bit_cast<int>(runtime::StackCookie::PreserveReply(
        cookie, std::bit_cast<unsigned>(result)));
}

}  // namespace nfs::file

NFS_BIND_CODE(0x007db6c0, nfs::file::DescriptorIO::ReadLocked);
NFS_DIAGNOSTIC_CODE(0x007db6c0, nfs::file::DescriptorIO::ReadLocked);
NFS_BIND_CODE(0x007dbcd0, nfs::file::DescriptorIO::WriteLocked);
NFS_DIAGNOSTIC_CODE(0x007dbcd0, nfs::file::DescriptorIO::WriteLocked);
