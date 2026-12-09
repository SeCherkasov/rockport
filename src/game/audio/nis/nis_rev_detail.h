#pragma once
#include "game/audio/nis/nis_rev_manager.h"
#include "core/opaque.h"
#include "game/file/bfile_system.h"
#include "game/memory/allocation/heap.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/file/original_data/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::str { int Format(char*, const char*, ...); }
namespace nfs::nis { int FindByHash(unsigned); }
namespace nfs::frontend { void NFS_THISCALL Hermes_Message_Deliver(void*); }
namespace nfs::file { void* Open_65f680(void*, unsigned, unsigned); }
namespace nfs::audio {
void* NFS_THISCALL MAIEngineRev_MAIEngineRev(void*, int, int, int, int);
namespace nis_rev_detail {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
template<class T> T Read(void* object, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> void Store(void* object, unsigned offset, T value) {
    *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset) = value;
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return Read<Fn*>(Read<void*>(object, 0), offset);
}
}  // namespace nis_rev_detail
}  // namespace nfs::audio

// Each kernel changes ESP while calling C++; EBP keeps operands and CFA stable.
#define NFS_NIS_PACKET __attribute__((noipa, optimize("no-omit-frame-pointer")))
#define NFS_NIS_CLOBBERS "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)"
