#include "game/runtime/diagnostics/diagnostic_report.h"
#include "platform/imports.h"
#include "game/file/descriptors/registry.h"
#include "game/file/descriptors/io.h"
#include "game/file/descriptors/open.h"
#include "game/file/streams/buffers.h"
#include "game/runtime/thread_errors.h"
#include "platform/threads.h"
#include "platform/runtime_cleanup.h"
#include "platform/files.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"


namespace nfs::file {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using FileTypeFn    = unsigned NFS_STDCALL(void*);

// What the system is told about who may inherit the handle.
struct Inheritance {
    unsigned length;
    void* descriptor;
    int inherited;
};
static_assert(sizeof(Inheritance) == 0xc);

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// The report asks for an int3 and execution can continue afterward.
inline void Breakpoint() { __asm__ volatile("int3"); }

inline void ReportOrBreak(int line, const char* text) {
    if (::nfs::runtime::DiagnosticReport::Report(2, Text(NFS_AT(rdata_008BD238)), line,
                                             nullptr, text) == 1) {
        Breakpoint();
    }
}

// The mode that a program built one way or the other opens a file in when the
// mode string says nothing about it.
inline constexpr auto kCommode = NFS_DATA_LOCATION(bss_009BAF4C);

}  // namespace

// 0x007E48F0, 1198 bytes. cdecl, bare `ret`. Six arguments: somewhere to say
// the slot was taken, somewhere to put the handle, the path, the flags the C
// library was given, the sharing mode and the permissions. It answers the
// handle, or -1 with `errno` set.
int DescriptorOpen::OpenLocked(int* taken, int* out, const char* path, int oflag,
                    int shflag, int pmode) {
    Inheritance about;
    about.length = 0xc;
    about.descriptor = nullptr;

    int osflags;
    if ((oflag & 0x80) != 0) {
        about.inherited = 0;
        osflags = 0x10;
    } else {
        about.inherited = 1;
        osflags = 0x0;
    }

    // Neither binary nor text asked for outright: the program's own default.
    if ((oflag & 0x8000) == 0) {
        if ((oflag & 0x4000) != 0) {
            osflags |= 0x80;
        } else if (Global<int>(NFS_AT(bss_009BAF58)) != 0x8000) {
            osflags |= 0x80;
        }
    }

    unsigned access;
    switch (oflag & 0x3) {
        case 0:
            access = 0x80000000u;
            break;
        case 1:
            access = 0x40000000u;
            break;
        case 2:
            access = 0xc0000000u;
            break;
        default:
            ::nfs::runtime::ThreadErrors::Number() = 0x16;
            ::nfs::runtime::ThreadErrors::SystemCode() = 0;
            return -1;
    }

    unsigned share;
    switch (shflag) {
        case 0x10:
            share = 0;
            break;
        case 0x20:
            share = 1;
            break;
        case 0x30:
            share = 2;
            break;
        case 0x40:
            share = 3;
            break;
        default:
            ::nfs::runtime::ThreadErrors::Number() = 0x16;
            ::nfs::runtime::ThreadErrors::SystemCode() = 0;
            return -1;
    }

    unsigned made;
    switch (oflag & 0x700) {
        case 0x000:
        case 0x400:
            made = 3;
            break;
        case 0x100:
            made = 4;
            break;
        case 0x500:
        case 0x700:
            made = 1;
            break;
        case 0x200:
        case 0x600:
            made = 5;
            break;
        case 0x300:
            made = 2;
            break;
        default:
            ::nfs::runtime::ThreadErrors::Number() = 0x16;
            ::nfs::runtime::ThreadErrors::SystemCode() = 0;
            return -1;
    }

    unsigned attributes = 0x80;
    // A file being created without the write bit surviving the mask is made
    // read-only.
    if ((oflag & 0x100) != 0 &&
        ((~NFS_OBJ(bss_009BAA1C) & static_cast<unsigned>(pmode)) &
         0x80u) == 0) {
        attributes = 1;
    }
    if ((oflag & 0x40) != 0) {
        attributes |= 0x4000000u;
        access |= 0x10000u;
        if (Global<int>(NFS_AT(bss_009BAA20)) == 2) {
            share |= 0x4u;
        }
    }
    if ((oflag & 0x1000) != 0) {
        attributes |= 0x100u;
    }
    if ((oflag & 0x20) != 0) {
        attributes |= 0x8000000u;
    } else if ((oflag & 0x10) != 0) {
        attributes |= 0x10000000u;
    }

    const int handle = file::DescriptorRegistry::Allocate();
    if (handle == -1) {
        ::nfs::runtime::ThreadErrors::Number() = 0x18;
        ::nfs::runtime::ThreadErrors::SystemCode() = 0;
        return -1;
    }
    *taken = 1;
    *out = handle;

    void* const opened = ::nfs::platform::files::Open(
        path, access, share, &about, made, attributes, nullptr);
    if (opened == reinterpret_cast<void*>(-1)) {
        ::nfs::runtime::ThreadErrors::RecordSystemError(
            static_cast<int>(::nfs::platform::files::LastError()));
        return -1;
    }

    const unsigned kind = Global<FileTypeFn*>(NFS_IMPORT_AT(GetFileType))(opened);
    if (kind == 0) {
        ::nfs::platform::CloseHandle(opened);
        ::nfs::runtime::ThreadErrors::RecordSystemError(
            static_cast<int>(::nfs::platform::files::LastError()));
        return -1;
    }
    if (kind == 2) {
        osflags |= 0x40;
    } else if (kind == 3) {
        osflags |= 0x8;
    }

    file::DescriptorRegistry::BindNativeHandle(handle, reinterpret_cast<int>(opened));
    osflags |= 0x1;
    file::DescriptorRegistry::Record(handle).flags = static_cast<unsigned char>(osflags);

    // A text file opened for writing has whatever end-of-file mark an older
    // program left at its end taken off, so that writing carries on from the
    // text rather than from after the mark.
    if ((osflags & 0x48) == 0 && (osflags & 0x80) != 0 && (oflag & 0x2) != 0) {
        long where = file::DescriptorRegistry::SeekLocked(handle, -1, 2);
        if (where == -1) {
            // A pipe cannot be seek't in, and that is not a failure.
            if (::nfs::runtime::ThreadErrors::SystemCode() != 0x83) {
                file::DescriptorRegistry::CloseLocked(handle);
                return -1;
            }
        } else {
            char last = 0;
            if (DescriptorIO::ReadLocked(handle, &last, 1) == 0 &&
                last == 0x1a) {
                if (DescriptorRegistry::ResizeLocked(handle, static_cast<int>(where)) ==
                    -1) {
                    file::DescriptorRegistry::CloseLocked(handle);
                    return -1;
                }
            }
            where = file::DescriptorRegistry::SeekLocked(handle, 0, 0);
            if (where == -1) {
                file::DescriptorRegistry::CloseLocked(handle);
                return -1;
            }
        }
    }

    if ((osflags & 0x48) == 0 && (oflag & 0x8) != 0) {
        file::DescriptorRegistry::Record(handle).flags =
            static_cast<unsigned char>(file::DescriptorRegistry::Record(handle).flags | 0x20);
    }
    return handle;
}

namespace {
struct OpenOperation {
    const char* path;
    int flags;
    int sharing;
    int permissions;
    int taken = 0;
    int descriptor;
    int result = -1;
};
void RunOpen(void* payload) {
    auto& operation = *static_cast<OpenOperation*>(payload);
    operation.result = DescriptorOpen::OpenLocked(&operation.taken,
        &operation.descriptor, operation.path, operation.flags,
        operation.sharing, operation.permissions);
}
void UnlockOpen(void* payload) {
    auto& operation = *static_cast<OpenOperation*>(payload);
    if (operation.taken != 0) DescriptorRegistry::Unlock(operation.descriptor);
}
}  // namespace

int DescriptorOpen::OpenShared(const char* path, int flags, int sharing, int permissions) {
    OpenOperation operation{path, flags, sharing, permissions};
    // 7e4889 arms before the worker; 7e48c1 tests taken before unlocking.
    // Keep the payload publication visible even if the worker never returns.
    platform::RunWithRuntimeCleanup(RunOpen, UnlockOpen, &operation);
    return operation.result;
}

int DescriptorOpen::Open(const char* path, int flags, int permissions) {
    return OpenShared(path, flags, 0x40, permissions);
}

namespace {
__attribute__((noipa)) Stream* OpenByModeSlots(const char* filename,
    const char** modeWord, int shflag, Stream** streamWord) {
    int streamflag = Global<int>(NFS_LOCATION_ADDRESS(kCommode));
    int commitflag = 0;
    int scanflag = 0;

    if (filename == nullptr) {
        ReportOrBreak(0x44, Text(NFS_AT(rdata_008BD240)));
    }
    if (*modeWord == nullptr) {
        ReportOrBreak(0x45, Text(NFS_AT(rdata_008B8B30)));
    }
    if (*streamWord == nullptr) {
        ReportOrBreak(0x46, Text(NFS_AT(rdata_008B8AD0)));
    }

    int fileflag;
    switch (**modeWord) {
        case 'r':
            fileflag = 0x000;
            streamflag |= 0x01;
            break;
        case 'w':
            fileflag = 0x301;
            streamflag |= 0x02;
            break;
        case 'a':
            fileflag = 0x109;
            streamflag |= 0x02;
            break;
        default:
            return nullptr;
    }

    int whileflag = 1;
    for (;;) {
        // Publish the raw cursor word in the true incoming mode slot.
        // The next byte is read even after a duplicate stopped the scan.
        int next;
        asm volatile(
            "movl %[mode], %%eax\n\t"
            "addl $1, %%eax\n\t"
            "movl %%eax, %[mode]\n\t"
            "movl %[mode], %%ecx\n\t"
            "movsbl (%%ecx), %[next]"
            : [mode] "+m"(*modeWord), [next] "=d"(next)
            :
            : "eax", "ecx", "cc", "memory");
        if (next == 0 || whileflag == 0) {
            break;
        }
        // Keep the original second per-use read before modifier dispatch.
        int modifier;
        asm volatile(
            "movl %[mode], %%eax\n\t"
            "movsbl (%%eax), %[modifier]"
            : [modifier] "=c"(modifier)
            : [mode] "m"(*modeWord)
            : "eax", "memory");
        switch (modifier) {
            case '+':
                if ((fileflag & 0x0002) != 0) {
                    whileflag = 0;
                } else {
                    fileflag |= 0x0002;
                    fileflag &= ~0x0001;
                    streamflag |= 0x0080;
                    streamflag &= ~0x0003;
                }
                break;
            case 'b':
                if ((fileflag & 0xc000) != 0) {
                    whileflag = 0;
                } else {
                    fileflag |= 0x8000;
                }
                break;
            case 't':
                if ((fileflag & 0xc000) != 0) {
                    whileflag = 0;
                } else {
                    fileflag |= 0x4000;
                }
                break;
            case 'c':
                if (commitflag != 0) {
                    whileflag = 0;
                } else {
                    commitflag = 1;
                    streamflag |= 0x4000;
                }
                break;
            case 'n':
                if (commitflag != 0) {
                    whileflag = 0;
                } else {
                    commitflag = 1;
                    streamflag &= ~0x4000;
                }
                break;
            case 'S':
                if (scanflag != 0) {
                    whileflag = 0;
                } else {
                    scanflag = 1;
                    fileflag |= 0x0020;
                }
                break;
            case 'R':
                if (scanflag != 0) {
                    whileflag = 0;
                } else {
                    scanflag = 1;
                    fileflag |= 0x0010;
                }
                break;
            case 'T':
                if ((fileflag & 0x1000) != 0) {
                    whileflag = 0;
                } else {
                    fileflag |= 0x1000;
                }
                break;
            case 'D':
                if ((fileflag & 0x0040) != 0) {
                    whileflag = 0;
                } else {
                    fileflag |= 0x0040;
                }
                break;
            default:
                whileflag = 0;
                break;
        }
    }

    const int filedes =
        DescriptorOpen::OpenShared(filename, fileflag, shflag, 0x1a4);
    if (filedes < 0) {
        return nullptr;
    }

    // Refetch the incoming stream word after opening and after the shared
    // counter increment. Volatile field writes retain the publication order,
    // including when stream storage aliases a raw argument slot.
    StreamBuffers::RecordRequest();
    Stream* const answer = *reinterpret_cast<Stream* volatile*>(streamWord);
    volatile Stream* const destination = answer;
    destination->flag = streamflag;
    destination->count = 0;
    destination->ptr = nullptr;
    destination->base = nullptr;
    destination->tmpname = nullptr;
    destination->file = filedes;
    return answer;
}

}  // namespace

// Preserve the incoming cursor and stream slots for typed and legacy calls.
__attribute__((naked, noipa)) Stream* DescriptorOpen::OpenByMode(const char*, const char*, int, Stream*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "lea edx,[esp+16]\n\t"
        "lea eax,[esp+8]\n\t"
        "push edx\n\t"
        "push DWORD PTR [esp+16]\n\t"
        "push eax\n\t"
        "push DWORD PTR [esp+16]\n\t"
        "call %c0\n\t"
        "add esp,16\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        : : "i"(&file::OpenByModeSlots) : "memory");
}
int DescriptorOpen::OpenVariadic(const char* path, int flags, ...) {
    __builtin_va_list rest;
    __builtin_va_start(rest, flags);
    // The native fronts consume this word even when flags do not use it.
    const volatile int permissions = __builtin_va_arg(rest, int);
    __builtin_va_end(rest);
    return Open(path, flags, permissions);
}
int DescriptorOpen::OpenSharedVariadic(const char* path, int flags, int sharing, ...) {
    __builtin_va_list rest;
    __builtin_va_start(rest, sharing);
    const volatile int permissions = __builtin_va_arg(rest, int);
    __builtin_va_end(rest);
    return OpenShared(path, flags, sharing, permissions);
}
}  // namespace nfs::file

NFS_BIND_CODE(0x007e48f0, nfs::file::DescriptorOpen::OpenLocked);
NFS_DIAGNOSTIC_CODE(0x007e48f0, nfs::file::DescriptorOpen::OpenLocked);
NFS_BIND_CODE(0x007e4790, nfs::file::DescriptorOpen::OpenVariadic);
NFS_DIAGNOSTIC_CODE(0x007e4790, nfs::file::DescriptorOpen::OpenVariadic);
NFS_BIND_CODE(0x007e4840, nfs::file::DescriptorOpen::OpenSharedVariadic);
NFS_DIAGNOSTIC_CODE(0x007e4840, nfs::file::DescriptorOpen::OpenSharedVariadic);
NFS_BIND_CODE(0x007d76f0, nfs::file::DescriptorOpen::OpenByMode);
NFS_DIAGNOSTIC_CODE(0x007d76f0, nfs::file::DescriptorOpen::OpenByMode);
