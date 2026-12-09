#include "game/thread/runtime_locks.h"
#include "platform/imports.h"
#include "game/memory/runtime_memory.h"
#include "game/runtime/thread_record.h"
#include "game/runtime/failure_policy.h"
#include "platform/thread_runtime.h"

#include "platform/files.h"
#include "platform/threads.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::platform {
namespace {

template <class T>
T& Field(void* record, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(record) + offset);
}

struct ThreadState {
    void* record = nullptr;
    bool releasing = false;

    void Release(void* target) {
        if (target == nullptr) {
            return;
        }
        const bool owned = target == record;
        if (owned && releasing) {
            return;
        }
        if (owned) {
            releasing = true;
        }
        // Keep the current record visible to native locale/free callbacks.
        runtime::ThreadRecord::Release(static_cast<runtime::ThreadRecord*>(target));
        if (owned) {
            record = nullptr;
            releasing = false;
        }
    }

    ~ThreadState() {
        Release(record);
    }
};

thread_local ThreadState state;

}  // namespace

bool InitializeThreadRuntime() {
    if (::nfs::thread::ThreadRuntimeLocks::Initialize() == 0) {
        ::nfs::thread::ThreadRuntimeLocks::Shutdown();
        return false;
    }
    state.record = runtime::ThreadRecord::Create();
    if (state.record == nullptr) {
        ::nfs::thread::ThreadRuntimeLocks::Shutdown();
        return false;
    }
    return true;
}

void* ThreadRuntimeRecord() {
    const unsigned saved = files::LastError();
    if (state.record == nullptr) {
        state.record = runtime::ThreadRecord::Create();
        if (state.record == nullptr) {
            runtime::FailurePolicy::ReportAndExit(0x10);
        }
    }
    // Allocation may change the host error word; _getptd preserves it.
    using SetError = void NFS_STDCALL(unsigned);
    (*reinterpret_cast<SetError**>(NFS_IMPORT_AT(SetLastError)))(saved);
    return state.record;
}

void* AdoptThreadRuntimeRecord(void* record) {
    if (record == state.record) {
        return record;
    }
    if (state.record == nullptr) {
        state.record = record;
        Field<unsigned>(record, 0) = CurrentThreadId();
    } else {
        Field<unsigned>(state.record, 0x4c) = Field<unsigned>(record, 0x4c);
        Field<unsigned>(state.record, 0x50) = Field<unsigned>(record, 0x50);
        memory::runtime::Release(record);
    }
    return state.record;
}

void ReleaseThreadRuntimeRecord(void* record) {
    state.Release(record != nullptr ? record : state.record);
}

}  // namespace nfs::platform
