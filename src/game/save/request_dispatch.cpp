#include "game/save/requests.h"
#include "game/save/storage.h"
#include "game/save/storage_records.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::save {
namespace {
template <class T = void>
T* Pointer(unsigned word) { return reinterpret_cast<T*>(word); }

bool Guarded(unsigned word) {
    void* const guard = Pointer(word);
    return guard != nullptr && static_cast<unsigned*>(guard)[3] != 0;
}
}

void SaveRequestQueue::Dispatch() {
    auto* const backend = owner;
    SaveRequest* const request = RequestAt(currentIndex);
    const unsigned kind = request->kind;
    switch (kind) {
    case 1:
        if (mode == 1) {
            ClearOperationFlags();
            backend->BeginMeasure(request->payload[0]);
        } else {
            backend->BeginMeasure(0xffffffffu);
        }
        return;
    case 2:
        ClearOperationFlags();
        backend->SignalReady();
        return;
    case 4: {
        ClearOperationFlags();
        // The third word points to the first; its address is passed onward.
        struct {
            StorageCountedValue value;
            StorageCountedValue* pointer;
        } cursor;
        cursor.value.Initialize();
        cursor.value.value = request->payload[1];
        cursor.pointer = &cursor.value;
        cursor.value.count = 1;
        if (Guarded(request->payload[2])) {
            return;
        }
        backend->SetName(Pointer<const char>(request->payload[0]));
        return;
    }
    case 8:
        ClearOperationFlags();
        if (Guarded(request->payload[4])) {
            return;
        }
        backend->BeginSave(Pointer<const char>(request->payload[0]),
                          Pointer(request->payload[1]), Pointer(request->payload[2]),
                          Pointer<const SaveFileEntry>(request->payload[3]));
        return;
    case 0x10: {
        ClearOperationFlags();
        const unsigned index = request->Completed();
        SaveFileEntry* const entry = request->RecordAt(index);
        request->Completed() = index + 1u;
        if (entry->selected == 0) {
            Complete(1, 9, nullptr);
            return;
        }
        if (entry->metadata[3] == 1u || entry->metadata[0] != 0) {
            backend->PrepareLoad(entry->name, Pointer(entry->unk_44),
                                 Pointer(entry->unk_48), entry->unk_40,
                                 reinterpret_cast<const StorageRequestInfo*>(entry->metadata));
        } else {
            backend->BeginLoad(entry->name, Pointer(entry->unk_44),
                               Pointer(entry->unk_48), entry->unk_40);
        }
        return;
    }
    case 0x20: {
        ClearOperationFlags();
        const int count = static_cast<int>(request->payload[0]);
        if (count == 1) {
            backend->BeginDelete(Pointer<const char>(request->payload[1]),
                                  static_cast<int>(request->payload[3]));
        } else {
            backend->BeginDelete(count,
                                  Pointer<const char* const>(request->payload[2]),
                                  static_cast<int>(request->payload[3]));
        }
        return;
    }
    case 0x40: {
        if (mode != 2) {
            ClearOperationFlags();
        }
        char* const name = reinterpret_cast<char*>(request->payload);
        if (request->payload[19] == 1u || request->payload[16] != 0) {
            backend->FindAlternate(name, reinterpret_cast<const StorageRequestInfo*>(request->payload + 16));
        } else {
            backend->BeginFind(name);
        }
        return;
    }
    case 0x80:
        ClearOperationFlags();
        backend->ConfigureAutosave(static_cast<int>(request->payload[0]));
        return;
    default:
        return;
    }
}
}  // namespace nfs::save

namespace nfs::sweep53 {
void NFS_THISCALL Dispatch_7f6455(void* self) {
    static_cast<save::SaveRequestQueue*>(self)->Dispatch();
}
}
NFS_BIND_CODE(0x007f6455, nfs::sweep53::Dispatch_7f6455);
NFS_DIAGNOSTIC_CODE(0x007f6455, nfs::sweep53::Dispatch_7f6455);
