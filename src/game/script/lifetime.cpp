#include "game/file/cache/bfile_cache.h"
#include "game/memory/runtime_memory.h"
#include "game/script/speedscript.h"

#include "core/hook.h"

namespace nfs::file {
void* ReadWhole(const char* path, int* length, unsigned flags);
}
namespace nfs::memory {
void HeapFree(void* block);
}
namespace nfs::script {

namespace {
template<class T> T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

using ReadFileFn = void*(const char*, int*, unsigned);
using FreeFn = void(void*);

// Public file-entry methods keep the length cell in their own frame.
// Keep the existing call/free order; do not introduce file-buffer RAII.
void ReadAndInitialize(void* self, const char* name, int* length) {
    void* const text = ::nfs::Named<ReadFileFn>(&::nfs::file::ReadWhole)(name, length, 0);
    file::BFileCache::EvictUnused();
    SpeedScript::Init(self, name, text, *length);
    ::nfs::Named<FreeFn>(&::nfs::memory::HeapFree)(text);
}
}  // namespace

// 465AF0: the complete flag word controls the optional reader callback.
void* NFS_THISCALL SpeedScript::Construct(void* self, const char* name, unsigned flag) {
    At<unsigned>(self, 0x264) = 0u;
    if (flag != 0u) {
        At<unsigned>(self, 0x264) = BreakpointCallbackWord();
    }
    int length = 0;
    ReadAndInitialize(self, name, &length);
    return self;
}

// 465890: reuse an existing record without rewriting its callback.
void NFS_THISCALL SpeedScript::LoadFromFile(void* self, const char* name) {
    int length = 0;
    ReadAndInitialize(self, name, &length);
}

// 465B50: publish the whole callback word before loading into this record.
void* NFS_THISCALL SpeedScript::LoadWithCallbackWord(
    void* self, const char* name, unsigned callbackWord) {
    At<unsigned>(self, 0x264) = callbackWord;
    int length = 0;
    ReadAndInitialize(self, name, &length);
    return self;
}

// 461AF0: the count and trailing table are fresh after each release callback.
void NFS_THISCALL SpeedScript::ReleaseBuffers(void* self) {
    if (At<int>(self, 0x0) > 0) {
        int index = 0;
        char* record = reinterpret_cast<char*>(self) + 0x54;
        do {
            ::nfs::memory::runtime::Release(At<void*>(record, 0x0));
            ++index;
            record += 0x54;
        } while (index < At<int>(self, 0x0));
    }
    void* const tail = At<void*>(self, 0x15c);
    if (tail != nullptr) {
        ::nfs::memory::runtime::Release(tail);
    }
}

}  // namespace nfs::script

NFS_BIND_CODE(0x00465af0, nfs::script::SpeedScript::Construct);
NFS_DIAGNOSTIC_CODE(0x00465af0, nfs::script::SpeedScript::Construct);
NFS_BIND_CODE(0x00465890, nfs::script::SpeedScript::LoadFromFile);
NFS_DIAGNOSTIC_CODE(0x00465890, nfs::script::SpeedScript::LoadFromFile);
NFS_BIND_CODE(0x00461af0, nfs::script::SpeedScript::ReleaseBuffers);
NFS_DIAGNOSTIC_CODE(0x00461af0, nfs::script::SpeedScript::ReleaseBuffers);

NFS_BIND_CODE(0x00465b50, nfs::script::SpeedScript::LoadWithCallbackWord);
NFS_DIAGNOSTIC_CODE(0x00465b50, nfs::script::SpeedScript::LoadWithCallbackWord);
