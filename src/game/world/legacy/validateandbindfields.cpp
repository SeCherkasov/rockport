#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// ValidateAndBindFields, zWorld.obj.

namespace nfs::sweep03 {

namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}
}  // namespace

// 0x0074b420: streaming record-descriptor parser. `records->0` is a cursor
// into an array of (opcode, length, payload...) records; `records->4`(via
// the array header) marks its end. Opcodes are stored biased by 0xfffc49fe
// so that seven of them land in [0,6]; opcode 4 (and anything out of range)
// is a no-op. Six opcodes validate a payload length against a shape derived
// from `self->8` and remember where the matching payload sits.
void NFS_THISCALL ValidateAndBindFields(void* self, void* records) {
    unsigned char* arr = At<unsigned char*>(records, 0);
    unsigned size = At<unsigned>(arr, 4);
    unsigned char* end = arr + size + 8;
    unsigned char* cursor = arr + 8;
    At<unsigned char*>(records, 0) = cursor;
    if (cursor >= end) {
        return;
    }
    for (;;) {
        unsigned char* rec = At<unsigned char*>(records, 0);
        unsigned op = At<unsigned>(rec, 0) + 0xfffc49feu;
        switch (op) {
            case 0: {
                unsigned char* payload = rec + 8;
                At<void*>(self, 8) = payload;
                ::nfs::StoreWord<unsigned>(self, 0xC, 0);
                ::nfs::StoreWord<unsigned>(self, 0x10, 0);
                ::nfs::StoreWord<unsigned>(self, 0x14, 0);
                ::nfs::StoreWord<unsigned>(self, 0x18, 0);
                ::nfs::StoreWord<unsigned>(self, 0x1C, 0);
                break;
            }
            case 1: {
                void* shape = At<void*>(self, 8);
                if (shape != nullptr) {
                    unsigned want = At<unsigned>(shape, 0x20) << 2;
                    if (At<unsigned>(rec, 4) == want) {
                        At<void*>(self, 0xC) = rec + 8;
                    }
                }
                break;
            }
            case 2: {
                void* shape = At<void*>(self, 8);
                if (shape != nullptr) {
                    unsigned want = At<unsigned>(shape, 0x20) << 2;
                    if (At<unsigned>(rec, 4) == want) {
                        At<void*>(self, 0x10) = rec + 8;
                    }
                }
                break;
            }
            case 3: {
                void* shape = At<void*>(self, 8);
                if (shape != nullptr && At<void*>(self, 0xC) != nullptr &&
                    At<void*>(self, 0x10) != nullptr) {
                    unsigned want = At<unsigned>(shape, 0x1C) * At<unsigned>(shape, 0x18);
                    if (At<unsigned>(rec, 4) == want) {
                        At<void*>(self, 0x14) = rec + 8;
                    }
                }
                break;
            }
            case 5: {
                void* shape = At<void*>(self, 8);
                if (shape != nullptr) {
                    unsigned want = At<unsigned>(shape, 0x14) << 2;
                    if (At<unsigned>(rec, 4) == want) {
                        At<void*>(self, 0x18) = rec + 8;
                    }
                }
                break;
            }
            case 6: {
                void* shape = At<void*>(self, 8);
                if (shape != nullptr) {
                    unsigned want = At<unsigned>(shape, 0x14) << 3;
                    if (At<unsigned>(rec, 4) == want) {
                        At<void*>(self, 0x1C) = rec + 8;
                    }
                }
                break;
            }
            case 4:
            default:
                break;
        }
        unsigned length = At<unsigned>(rec, 4);
        unsigned char* next = rec + length + 8;
        At<unsigned char*>(records, 0) = next;
        if (next >= end) {
            break;
        }
    }
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x0074b420, nfs::sweep03::ValidateAndBindFields);
NFS_DIAGNOSTIC_CODE(0x0074b420, nfs::sweep03::ValidateAndBindFields);
