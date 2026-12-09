#include "game/save/storage_defaults.h"
#include "game/save/requests.h"
#include "game/save/request_records.h"
#include "game/save/storage.h"

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::save {
namespace {
template <class T>
volatile T& Field(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}
void SetFindName(SaveRequest* request, unsigned name, unsigned extra) {
    request->InitializeName(reinterpret_cast<const char*>(name),
                            reinterpret_cast<const unsigned*>(extra));
}
}

SaveRequest* SaveRequestQueue::SelectAdmissionSlot(bool& started) {
    started = Field<unsigned>(this, offsetof(SaveRequestQueue, mode)) == 0;
    if (started) {
        ResetSlots();
    }
    return RequestAt(started ? 0u : 1u);
}

void SaveRequestQueue::RewindPendingIfIdle() {
    auto* const backend = Field<SaveStorageBackend*>(this, offsetof(SaveRequestQueue, owner));
    if (Field<int>(backend, offsetof(SaveStorageBackend, operation)) == 0) {
        auto& cursor = Field<unsigned>(this, offsetof(SaveRequestQueue, currentIndex));
        cursor = cursor - 1u;
    }
}

void SaveRequestQueue::FinishAdmission(bool started) {
    if (started) {
        Dispatch();
    } else {
        RewindPendingIfIdle();
    }
}

void SaveRequestQueue::BeginLoadNames(unsigned header, unsigned count,
                                      const unsigned* names, unsigned value) {
    Field<unsigned>(this, offsetof(SaveRequestQueue, mode)) = 2;
    ResetSlots();
    RequestAt(0)->InitializeHeader(header);
    if (count != 0) {
        const unsigned name = reinterpret_cast<unsigned>(static_cast<const char* volatile&>(DefaultSaveSearchPatternSlot()));
        SaveRequest* const find = RequestAt(1);
        Field<unsigned>(find, offsetof(SaveRequest, kind)) = 0x40;
        SetFindName(find, name, 0);
        RequestAt(2)->InitializeTable(count,
            reinterpret_cast<const char* const*>(names), value, nullptr);
    }
    Dispatch();
}

void SaveRequestQueue::BeginLoadPairs(unsigned header, unsigned count, const unsigned* pairs) {
    Field<unsigned>(this, offsetof(SaveRequestQueue, mode)) = 2;
    ResetSlots();
    RequestAt(0)->InitializeHeader(header);
    if (count != 0) {
        const unsigned name = reinterpret_cast<unsigned>(static_cast<const char* volatile&>(DefaultSaveSearchPatternSlot()));
        SaveRequest* const find = RequestAt(1);
        Field<unsigned>(find, offsetof(SaveRequest, kind)) = 0x40;
        SetFindName(find, name, 0);
        RequestAt(2)->InitializePairs(count, reinterpret_cast<const SaveRequestPair*>(pairs), 0);
    }
    Dispatch();
}

void SaveRequestQueue::PostLoad(unsigned name, unsigned second, unsigned third,
                                unsigned value, unsigned extra) {
    bool started;
    SaveRequest* const request = SelectAdmissionSlot(started);
    if (started) {
        Field<unsigned>(this, offsetof(SaveRequestQueue, mode)) = 0x10;
    }
    const char* const oneName = reinterpret_cast<const char*>(name);
    request->InitializeTable(1, &oneName, value, reinterpret_cast<const unsigned*>(extra));
    // Each store can alias the request's record pointer: reload it separately.
    auto* record = Field<SaveFileEntry*>(request, 0x10);
    Field<unsigned>(record, offsetof(SaveFileEntry, unk_44)) = second;
    record = Field<SaveFileEntry*>(request, 0x10);
    Field<unsigned>(record, offsetof(SaveFileEntry, unk_48)) = third;
    record = Field<SaveFileEntry*>(request, 0x10);
    Field<unsigned char>(record, offsetof(SaveFileEntry, selected)) = 1;
    FinishAdmission(started);
}

void SaveRequestQueue::PostFind(unsigned name, unsigned extra) {
    bool started;
    SaveRequest* const request = SelectAdmissionSlot(started);
    if (started) {
        Field<unsigned>(this, offsetof(SaveRequestQueue, mode)) = 0x40;
    }
    Field<unsigned>(request, offsetof(SaveRequest, kind)) = 0x40;
    SetFindName(request, name, extra);
    FinishAdmission(started);
}

void SaveRequestQueue::PostPreparation(unsigned first, unsigned second, unsigned third) {
    bool started;
    SaveRequest* const request = SelectAdmissionSlot(started);
    if (started) {
        Field<unsigned>(this, offsetof(SaveRequestQueue, mode)) = 4;
        Field<unsigned>(request, offsetof(SaveRequest, kind)) = 4;
        Field<unsigned>(request, 4) = first;
        Field<unsigned>(request, 8) = second;
        Field<unsigned>(request, 12) = third;
    } else {
        Field<unsigned>(request, 4) = first;
        Field<unsigned>(request, 8) = second;
        Field<unsigned>(request, offsetof(SaveRequest, kind)) = 4;
        Field<unsigned>(request, 12) = third;
    }
    FinishAdmission(started);
}

void SaveRequestQueue::PostSave(unsigned first, unsigned second, unsigned third,
                                 unsigned fourth, unsigned fifth) {
    bool started;
    SaveRequest* const request = SelectAdmissionSlot(started);
    if (started) {
        Field<unsigned>(this, offsetof(SaveRequestQueue, mode)) = 8;
    }
    request->SetKind8(first, second, third, fourth, fifth);
    FinishAdmission(started);
}

void SaveRequestQueue::PostDelete(int kind, const void* handle, int extra) {
    bool started;
    SaveRequest* const request = SelectAdmissionSlot(started);
    if (started) {
        Field<unsigned>(this, offsetof(SaveRequestQueue, mode)) = 0x20;
    }
    request->DescribeDelete(kind, handle, extra);
    FinishAdmission(started);
}

void SaveRequestQueue::PostAutosave(unsigned first, unsigned second, unsigned third,
                                 unsigned fourth, unsigned fifth) {
    bool started;
    SaveRequest* const request = SelectAdmissionSlot(started);
    if (started) {
        Field<unsigned>(this, offsetof(SaveRequestQueue, mode)) = 0x80;
    }
    request->SetKind80(first, second, third, fourth, fifth);
    FinishAdmission(started);
}

void SaveRequestQueue::BeginStatus(unsigned value) {
    if (Field<unsigned>(this, offsetof(SaveRequestQueue, mode)) == 0) {
        ResetSlots();
        Field<unsigned>(this, offsetof(SaveRequestQueue, mode)) = 1;
        SaveRequest* const request = RequestAt(0);
        Field<unsigned>(request, offsetof(SaveRequest, kind)) = 1;
        Field<unsigned>(request, offsetof(SaveRequest, payload)) = value;
        Dispatch();
        return;
    }
    Field<unsigned>(RequestAt(1), offsetof(SaveRequest, kind)) = 0;
    void* const heldListener = Field<void*>(this, offsetof(SaveRequestQueue, listener));
    void* const table = Field<void*>(heldListener, 0);
    using Submit = void NFS_THISCALL(void*, void*);
    Field<Submit*>(table, 0x38)(heldListener, &result);
}

}  // namespace nfs::save
