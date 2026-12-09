#include "game/memory/pools/platform_block_transfers.h"
#include "core/original_data/location.h"
#include "game/egami/pixel_depth.h"
#include "game/egami/shape_memory.h"
#include "game/thread/thread_output.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/egami/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// The texel-depth tables of the EAGL renderer and the shape-clone row that
// stands on them, 0x007EA930..0x007EC0B0 -- the same library whose assertions
// name D:\\env\\egami\\realgraph\\6\\source\\shape\\cmn\\shpclone.cpp.
//
// Two families. The first is a set of pure lookups over a texel depth --
// DepthToTextureType, DepthToClutType and the two block descriptions -- which
// MSVC compiled into byte-index arrays plus a jump table; the tables are data
// sitting behind each function in the image and are read here as a plain
// switch. The second is the clone row: five functions that allocate a copy of
// one element, run the type's own copy body on it and stamp the same flag bit,
// differing only in the name string, the size delta and the copy body.
//
// They shared a file with the KERNEL32 wrappers and the async-file requests
// only because MSVC gave all three the same stretch of the image.

namespace nfs::egami {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The game's import slots, by the address the original loads them from.
using CloseHandleFn         = int NFS_STDCALL(void*);
using CreateEventFn         = void* NFS_STDCALL(void*, int, int, const char*);
using GetCurrentThreadFn    = void* NFS_STDCALL();
using GetCurrentThreadIdFn  = unsigned NFS_STDCALL();
using GetExitCodeThreadFn   = int NFS_STDCALL(void*, unsigned*);
using PerfCounterFn         = int NFS_STDCALL(long long*);
using RegCloseKeyFn         = int NFS_STDCALL(void*);
using RegOpenKeyFn          = int NFS_STDCALL(void*, const char*, void**);
using RegQueryValueFn       = int NFS_STDCALL(void*, const char*, unsigned*,
                                              unsigned*, void*, unsigned*);
using ResumeThreadFn        = unsigned NFS_STDCALL(void*);
using SetEventFn            = int NFS_STDCALL(void*);
using SetThreadPriorityFn   = int NFS_STDCALL(void*, int);
using SleepExFn             = unsigned NFS_STDCALL(unsigned, int);
using TerminateThreadFn     = int NFS_STDCALL(void*, unsigned);
using WaitForSingleFn       = unsigned NFS_STDCALL(void*, unsigned);

int CloseHandle(void* handle) {
    return ::nfs::platform::CloseHandle(handle);
}

void* CreateEvent(void* attributes, int manual, int initial, const char* name) {
    return ::nfs::platform::CreateEvent(attributes, manual, initial,
                                                  name);
}

void* GetCurrentThread() {
    return ::nfs::platform::CurrentThread();
}

unsigned GetCurrentThreadId() {
    return ::nfs::platform::CurrentThreadId();
}

int GetExitCodeThread(void* handle, unsigned* code) {
    return ::nfs::platform::ThreadExitCode(handle, code);
}

unsigned ResumeThread(void* handle) {
    return ::nfs::platform::ResumeThread(handle);
}

int SetEvent(void* handle) {
    return ::nfs::platform::SetEvent(handle);
}

int SetThreadPriority(void* handle, int priority) {
    return ::nfs::platform::SetThreadPriority(handle, priority);
}

unsigned SleepEx(unsigned milliseconds, int alertable) {
    return ::nfs::platform::SleepAlertable(milliseconds, alertable);
}

int TerminateThread(void* handle, unsigned code) {
    return ::nfs::platform::TerminateThread(handle, code);
}

unsigned WaitForSingleObject(void* handle, unsigned milliseconds) {
    return ::nfs::platform::WaitForObject(handle, milliseconds);
}

// The one-line diagnostic the depth tables fall back on. It is a printf on the
// game's own output hook; two arguments, cdecl, the caller cleans up.
void Complain(const char* format, unsigned value) {
    ::nfs::thread::ThreadOutput::Printf(format, value);
}

// The element allocator of shpclone.cpp, seven arguments, cdecl.
void* AllocateElement(const char* what, unsigned size, unsigned a3, unsigned a4,
                      void* source, const char* file, unsigned line) {
    return ::nfs::egami::ShapeMemory::AllocateOwned(
        what, size, a3, a4, source, file, line);
}

// 0x007F0DF9 and 0x007F0E0F: the block reset and the block copy the platform
// layer routes through a function pointer. Neither is ours.
void* ResetBlock(void* block, unsigned size) {
    return ::nfs::memory::PlatformBlockTransfers::Clear(block, size);
}

void* CopyBlock(void* destination, const void* source, unsigned size) {
    return ::nfs::memory::PlatformBlockTransfers::Copy(
        destination, source, size);
}

// The string table shpclone.cpp names itself by.
const char* const kCloneFile = reinterpret_cast<const char*>(NFS_AT(rdata_008C1C30));

}  // namespace

// 0x007EA930. Whether a texel depth is one this platform can carry.
//
// The byte at 0x008C1798 indexed by the low byte of the code gives the depth
// itself; four codes are refused outright before the depth is even looked at,
// and of the depths only 8, 15, 16 and 32 pass. MSVC wrote the last test as a
// byte index array behind the function feeding a two-entry jump table, which
// is a switch whose every arm answers one of two constants.
bool IsDepthSupported(unsigned code) {
    unsigned const depth = PixelDepth(code);
    if (code == 0x60u || code == 0x61u || code == 0x62u || code == 0x68u) {
        return false;
    }
    unsigned const index = depth - 8u;
    if (index > 0x18u) {
        return false;
    }
    return index == 0u || index == 7u || index == 8u || index == 0x18u;
}

// 0x007EB150. TexelType::DepthToTextureType.
int DepthToTextureType(unsigned depth) {
    switch (depth) {
        case 4u:  return 0x79;
        case 8u:  return 0x7b;
        case 15u: return 0x7e;
        case 16u: return 0x78;
        case 24u: return 0x7f;
        case 32u: return 0x7d;
        default:  break;
    }
    Complain(reinterpret_cast<const char*>(NFS_AT(rdata_008C1A60)), depth);
    return 0;
}

// 0x007EB1F0. TexelType::DepthToClutType. The same shape over a shorter range:
// the index array starts at depth 15, not at 4.
int DepthToClutType(unsigned depth) {
    switch (depth) {
        case 15u: return 0x2d;
        case 16u: return 0x29;
        case 24u: return 0x2f;
        case 32u: return 0x2a;
        default:  break;
    }
    Complain(reinterpret_cast<const char*>(NFS_AT(rdata_008C1AC0)), depth);
    return 0;
}

// The shpclone.cpp row: 0x007EB2F0, 0x007EB3D0, 0x007EB580, 0x007EB680 and
// 0x007EB750, one per element kind.
//
// Each allocates a block the size of the element's own payload plus a fixed
// delta, runs the kind's copy body on the fresh block with the original as
// this, then clears bit 10 of the first word and puts it straight back --
// written that way in the original, and kept that way here -- and zeroes the
// second word. The answer is the new block.
//
// Name, line and the two middle arguments of the allocator are all the
// instruction stream carries; nothing about them can be derived from the
// object, so they are template parameters.
template <auto Name, unsigned Line, unsigned Delta, unsigned Third,
          unsigned Fourth, unsigned Body>
void* NFS_THISCALL CloneElement(void* self, void* source) {
    void* const copy = AllocateElement(
        reinterpret_cast<const char*>(Name.Address()), At<unsigned>(self, 0xc) + Delta,
        Third, Fourth, source, kCloneFile, Line);
    CodeAt<void NFS_THISCALL(void*, void*)>(Body)(self, copy);
    unsigned& flags = At<unsigned>(copy, 0x0);
    flags = (flags & 0xfffffbffu) | 0x400u;
    At<unsigned>(copy, 0x4) = 0u;
    return copy;
}

// 0x007EBAB0. The offset of the element's payload inside its block, which the
// element's own type decides.
//
// The type is asked for through 0x007E8CA0, and a type of 0x100 makes the
// original ask again -- the loop is in the bytes, not a reading of them, and
// is kept. The small answers 0x02, 0x04 and 0x10 put the payload 0x20 in, the
// large ones 0x20 and 0x80 put it 0x10 in, everything else has none.
unsigned NFS_THISCALL PayloadEnd(void* self) {
    for (;;) {
        int const kind =
            ::nfs::CodeAt<int NFS_THISCALL(void*)>(0x007e8ca0u)(self);
        if (kind > 0x10) {
            if (kind == 0x20 || kind == 0x80) {
                return At<unsigned>(self, 0xc) + 0x10u;
            }
            if (kind != 0x100) {
                return 0u;
            }
            continue;
        }
        if (kind == 0x10 || kind == 2 || kind == 4) {
            return At<unsigned>(self, 0xc) + 0x20u;
        }
        return 0u;
    }
}

// 0x007EBB00. The same table without the object: the payload offset alone.
// Here 0x100 answers 0x20 outright, so there is no second call and no loop.
unsigned NFS_THISCALL PayloadOffset(void* self) {
    int const kind = ::nfs::CodeAt<int NFS_THISCALL(void*)>(0x007e8ca0u)(self);
    if (kind > 0x10) {
        if (kind == 0x20 || kind == 0x80) {
            return 0x10u;
        }
        if (kind == 0x100) {
            return 0x20u;
        }
        return 0u;
    }
    if (kind == 0x10 || kind == 2 || kind == 4) {
        return 0x20u;
    }
    return 0u;
}

// 0x007EBF50. The block geometry of a compressed texel format: bytes per
// block, and the block's width and height in units of four.
//
// The three words are filled with the fallback {1, 1, 0} before the switch is
// entered, on every path including the default one, and the arms overwrite
// them. Written the other way the default would leave the caller's words
// alone, which is not what the original does.
unsigned* DescribeBlock(unsigned format, unsigned* out) {
    out[0] = 1u;
    out[1] = 1u;
    out[2] = 0u;
    switch (format) {
        case 8u:  out[0] = 1u; out[1] = 2u; out[2] = 1u; break;
        case 9u:  out[0] = 2u; out[1] = 2u; out[2] = 1u; break;
        case 10u: out[0] = 4u; out[1] = 2u; out[2] = 1u; break;
        case 11u: out[0] = 8u; out[1] = 2u; out[2] = 1u; break;
        case 12u: out[0] = 1u; out[1] = 2u; out[2] = 2u; break;
        case 13u: out[0] = 2u; out[1] = 2u; out[2] = 2u; break;
        case 14u: out[0] = 4u; out[1] = 2u; out[2] = 2u; break;
        case 15u: out[0] = 8u; out[1] = 2u; out[2] = 2u; break;
        default:  break;
    }
    return out;
}

// 0x007EC030. The identity over the compressed formats 8..15, and 9 for
// anything else.
int BlockFormatOf(unsigned format) {
    switch (format) {
        case 8u:  return 8;
        case 9u:  return 9;
        case 10u: return 10;
        case 11u: return 11;
        case 12u: return 12;
        case 13u: return 13;
        case 14u: return 14;
        case 15u: return 15;
        default:  break;
    }
    return 9;
}

// 0x007EC0B0. How many bytes a compressed surface of this size takes: the
// pixel count divided by the pixels one block covers. Signed division, and
// the third word of the description takes no part in it.
int CompressedSize(unsigned format, int width, int height) {
    unsigned block[3];
    DescribeBlock(format, block);
    return (width * height) /
           static_cast<int>(block[1] * block[0]);
}

}  // namespace nfs::egami

NFS_BIND_CODE(0x007ea930, nfs::egami::IsDepthSupported);
NFS_DIAGNOSTIC_CODE(0x007ea930, nfs::egami::IsDepthSupported);
NFS_BIND_CODE(0x007eb150, nfs::egami::DepthToTextureType);
NFS_DIAGNOSTIC_CODE(0x007eb150, nfs::egami::DepthToTextureType);
NFS_BIND_CODE(0x007eb1f0, nfs::egami::DepthToClutType);
NFS_DIAGNOSTIC_CODE(0x007eb1f0, nfs::egami::DepthToClutType);
NFS_BIND_CODE(0x007eb2f0, nfs::egami::CloneElement<NFS_COPY_LOCATION(rdata_008C1C18), 0x39, 0x20, 0x80, 0x20, 0x007eb270>);
NFS_DIAGNOSTIC_CODE(0x007eb2f0, nfs::egami::CloneElement<NFS_COPY_LOCATION(rdata_008C1C18), 0x39, 0x20, 0x80, 0x20, 0x007eb270>);
NFS_BIND_CODE(0x007eb3d0, nfs::egami::CloneElement<NFS_COPY_LOCATION(rdata_008C1C68), 0x68, 0x20, 0x10, 0x20, 0x007eb350>);
NFS_DIAGNOSTIC_CODE(0x007eb3d0, nfs::egami::CloneElement<NFS_COPY_LOCATION(rdata_008C1C68), 0x68, 0x20, 0x10, 0x20, 0x007eb350>);
NFS_BIND_CODE(0x007eb580, nfs::egami::CloneElement<NFS_COPY_LOCATION(rdata_008C1C90), 0xc3, 0x20, 0x10, 0x20, 0x007eb500>);
NFS_DIAGNOSTIC_CODE(0x007eb580, nfs::egami::CloneElement<NFS_COPY_LOCATION(rdata_008C1C90), 0xc3, 0x20, 0x10, 0x20, 0x007eb500>);
NFS_BIND_CODE(0x007eb680, nfs::egami::CloneElement<NFS_COPY_LOCATION(rdata_008C1CAC), 0xf4, 0x10, 0x10, 0x10, 0x007eb5e0>);
NFS_DIAGNOSTIC_CODE(0x007eb680, nfs::egami::CloneElement<NFS_COPY_LOCATION(rdata_008C1CAC), 0xf4, 0x10, 0x10, 0x10, 0x007eb5e0>);
NFS_BIND_CODE(0x007eb750, nfs::egami::CloneElement<NFS_COPY_LOCATION(rdata_008C1CC0), 0x120, 0x10, 0x10, 0x10, 0x007eb6e0>);
NFS_DIAGNOSTIC_CODE(0x007eb750, nfs::egami::CloneElement<NFS_COPY_LOCATION(rdata_008C1CC0), 0x120, 0x10, 0x10, 0x10, 0x007eb6e0>);
NFS_BIND_CODE(0x007ebab0, nfs::egami::PayloadEnd);
NFS_DIAGNOSTIC_CODE(0x007ebab0, nfs::egami::PayloadEnd);
NFS_BIND_CODE(0x007ebb00, nfs::egami::PayloadOffset);
NFS_DIAGNOSTIC_CODE(0x007ebb00, nfs::egami::PayloadOffset);
NFS_BIND_CODE(0x007ebf50, nfs::egami::DescribeBlock);
NFS_DIAGNOSTIC_CODE(0x007ebf50, nfs::egami::DescribeBlock);
NFS_BIND_CODE(0x007ec030, nfs::egami::BlockFormatOf);
NFS_DIAGNOSTIC_CODE(0x007ec030, nfs::egami::BlockFormatOf);
NFS_BIND_CODE(0x007ec0b0, nfs::egami::CompressedSize);
NFS_DIAGNOSTIC_CODE(0x007ec0b0, nfs::egami::CompressedSize);
