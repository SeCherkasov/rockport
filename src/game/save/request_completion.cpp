#include "game/save/requests.h"
#include "game/save/storage_consumers.h"

#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/save/realmciface_memcardinterfaceimpl.h"

namespace nfs::net {
void NFS_THISCALL Nothing_7f4cb2(void*, unsigned);
}

namespace nfs::save {
namespace {
struct Words3 { unsigned word[3]; };
static_assert(sizeof(Words3) == 12);
template <class Fn>
Fn* Method(void* target, unsigned offset) {
    return (*static_cast<Fn***>(target))[offset / 4];
}
using OneFn = void NFS_THISCALL(void*, int);
using PtrFn = void NFS_THISCALL(void*, void*);
using TwoFn = void NFS_THISCALL(void*, int, int);
using ThreeFn = void NFS_THISCALL(void*, int, int, unsigned);
using DoneFn = void NFS_THISCALL(void*, int, Words3);
bool Spent(const SaveRequest& entry) {
    const unsigned total = entry.payload[0];
    const unsigned done = entry.payload[1];
    const unsigned mark = entry.payload[2];
    if (mark <= done && total <= mark) { return true; }
    return !(total > done);
}
}

void SaveRequestQueue::Idle() {
    unk_114 = 0;
    unk_110 = 0;
    unk_111 = 0;
}
void SaveRequestQueue::Abort(int code) {
    void* const target = listener;
    Method<OneFn>(target, 0x30)(target, code);
    Idle();
}
void SaveRequestQueue::Confirm(int outcome, int code) {
    if (mode != 0x100u || !Acknowledge(code)) { return; }
    requests[0].payload[0] = static_cast<unsigned>(code);
    void* const target = listener;
    Method<TwoFn>(target, 0x48)(target, outcome, code);
}

void SaveRequestQueue::Complete(int outcome, int code, void* block) {
    const unsigned index = currentIndex;
    SaveRequest* const entry = RequestAt(index);
    const int kind = static_cast<int>(entry->kind);

    switch (kind) {
    case 8: {  // 0x007F66F2
        if (outcome == 0) {
            currentIndex = index + 1u;
            ResetStatus();
            void* const target = listener;
            Method<PtrFn>(target, 0x10)(target, block);
        } else if (outcome == 3) {
            Abort(code);
        } else {
            currentIndex = index + 1u;
            ResetStatus();
            void* const target = listener;
            Method<TwoFn>(target, 0x34)(target, outcome, code);
        }
        Confirm(outcome, code);
        break;
    }
    case 4:     // 0x007F675E
    case 0x80:  // 0x007F6ACA
        if (outcome == 3) {
            Abort(code);
        } else {
            currentIndex = index + 1u;
            ResetStatus();
            void* const target = listener;
            if (kind == 4) {
                Method<TwoFn>(target, 0xc)(target, outcome, code);
            } else {
                Method<ThreeFn>(target, 0x3c)(
                    target, outcome, code, *static_cast<unsigned*>(block));
            }
        }
        Confirm(outcome, code);
        break;
    case 2: {  // 0x007F67AB
        entry->payload[1] = code;
        ::nfs::CopyWords(entry->payload + 2, block, 3u);
        net::Nothing_7f4cb2(owner, entry->payload[2]);
        if (code != 0 && code != 0xb && requests[1].kind != 0u &&
            requests[2].payload[0] != 0u) {
            StorageMemory::Release(requests[2].Records());
            requests[2].payload[3] = 0;
            ResetSlots();
        }
        currentIndex += 1u;
        break;
    }
    case 1: {  // 0x007F6805
        ::nfs::CopyWords(&result, block, 6u);
        if (mode == 1u) {
            if (outcome == 3) {
                void* const target = listener;
                Method<OneFn>(target, 0x30)(target, code);
                Idle();
            } else {
                currentIndex = index + 1u;
                ResetStatus();
                void* const target = listener;
                Method<PtrFn>(target, 0x38)(target, &result);
            }
            break;
        }
        if (unk_118 != 0u) {
            // 0x007F685D..0x007F68B9
            if (Acknowledge(code)) {
                entry->payload[0] = code;
                void* const target = listener;
                Method<TwoFn>(target, 0x48)(target, outcome, code);
                unk_134 = 0u;
            } else if (outcome == 2 && unk_134 == 0u) {
                void* const target = listener;
                Method<TwoFn>(target, 0x48)(target, 2, code);
                unk_134 = 1u;
            }
            if (code != 1) {
                unk_114 = 0u;
                unk_111 = 0u;
            }
        } else if (outcome != 3) {
            // 0x007F68C1..0x007F68F7
            const int shown = code != 2 ? code : 0;
            entry->payload[0] = shown;
            if (outcome == 2) {
                activation = 2u;
            }
            ResetStatus();
            void* const target = listener;
            Method<TwoFn>(target, 0x44)(
                target, shown, static_cast<int>(activation));
            unk_118 = 1u;
        }
        // 0x007F68FE
        if (outcome == 2) {
            unk_134 = 1u;
        }
        if (outcome == 3) {
            Idle();
        } else {
            const unsigned current = currentIndex;
            if (KindAt(current + 1u) != 0) {
                currentIndex = current + 1u;
            }
        }
        break;
    }
    case 0x10: {  // 0x007F694D
        if (outcome == 0) {
            if (Spent(*entry)) {
                entry->ReleaseRecords();
                currentIndex += 1u;
            }
            ResetStatus();
            void* const target = listener;
            Method<PtrFn>(target, 0x1c)(target, block);
        } else if (outcome == 3) {
            if (mode == 2u) {
                entry->payload[2] = 0u;
                currentIndex -= 1u;
            }
            entry->payload[1] = 0u;
            void* const target = listener;
            Method<OneFn>(target, 0x30)(target, code);
            unk_110 = 0u;
            unk_111 = 0u;
            unk_114 = 0u;
        } else {
            if (mode == 2u) {
                // 0x007F69DC..0x007F6A60
                if (code == 1 || code == 3 || code == 4 || code == 6) {
                    entry->ReleaseRecords();
                    currentIndex += 1u;
                } else {
                    unk_114 = 0u;
                    unk_111 = 0u;
                    unk_110 = 0u;
                    if (code == 2) {
                        currentIndex = index - 1u;
                        entry->payload[2] = 0u;
                        entry->payload[1] = 0u;
                        for (unsigned i = 0; i < entry->payload[0];
                             ++i) {
                            entry->RecordAt(i)->selected = 0u;
                        }
                    } else if (Spent(*entry)) {
                        entry->ReleaseRecords();
                        currentIndex += 1u;
                    }
                }
                requests[0].payload[1] = code;
            } else {
                entry->ReleaseRecords();
                currentIndex += 1u;
            }
            // 0x007F6A74
            ResetStatus();
            void* const target = listener;
            Method<TwoFn>(target, 0x34)(target, outcome, code);
        }
        // 0x007F6A89
        if (code == 9 || code == 8 || code == 0xa) {
            code = 0;
        }
        Confirm(outcome, code);
        break;
    }
    case 0x40: {  // 0x007F6B1E
        if (outcome == 0) {
            currentIndex = index + 1u;
            if (mode == 2u) {
                const unsigned char* flag =
                    reinterpret_cast<const unsigned char*>(requests[2].Records()) +
                    0x5c;
                for (unsigned i = 0; requests[2].payload[0] > i; ++i) {
                    if (*flag != 0u) {
                        requests[2].payload[2] = i + 1u;
                    }
                    flag += 0x60;
                }
            } else {
                ResetStatus();
                void* const target = listener;
                Method<OneFn>(target, 0x2c)(target, code);
            }
        } else if (outcome == 3) {
            Abort(code);
        } else {
            // 0x007F6BA0..0x007F6BD4
            const unsigned previousMode = mode;
            if (previousMode == 0x40u ||
                (previousMode == 0x100u && entry->kind == 0x40)) {
                ResetStatus();
                void* const target = listener;
                Method<TwoFn>(target, 0x34)(target, outcome, code);
            } else if (previousMode == 2u) {
                requests[0].payload[1] = code;
            }
            currentIndex += 1u;
        }
        if (code == 9) {
            code = 0;
        }
        Confirm(outcome, code);
        break;
    }
    case 0x20: {  // 0x007F6C0D
        if (outcome == 0) {
            currentIndex = index + 1u;
            ResetStatus();
            void* const target = listener;
            Method<PtrFn>(target, 0x20)(target, block);
        } else if (outcome == 3) {
            Abort(code);
        } else {
            if (outcome == 2) {
                unk_110 = 1u;
            }
            currentIndex = index + 1u;
            ResetStatus();
            void* const target = listener;
            Method<TwoFn>(target, 0x34)(target, outcome, code);
        }
        if (code == 9) {
            code = 0;
        }
        Confirm(outcome, code);
        break;
    }
    default:
        break;
    }

    Continue();
}

void SaveRequestQueue::Continue() {
    const unsigned current = currentIndex;
    if (current < 3u && KindAt(current) != 0) {
        if (owner->operation == 0) {
            Dispatch();
        }
        return;
    }
    const unsigned previousMode = mode;
    if (previousMode == 0x100u) {
        if (current > 0u) {
            do {
                // At index 3 this writes currentIndex itself. Reread after the store.
                KindAt(currentIndex) = 0;
                currentIndex -= 1u;
            } while (currentIndex > 0u);
        }
        Dispatch();
    } else if (previousMode == 2u) {
        void* const target = listener;
        mode = 0u;
        Words3 words;
        words.word[0] = requests[0].payload[2];
        words.word[1] = requests[0].payload[3];
        words.word[2] = requests[0].payload[4];
        Method<DoneFn>(target, 0x8)(
            target, static_cast<int>(requests[0].payload[1]), words);
    } else {
        mode = 0u;
    }
}

}  // namespace nfs::save

namespace nfs::net {
void NFS_THISCALL Report_7f66a8(void* self, int outcome, int code, void* block) {
    static_cast<save::SaveRequestQueue*>(self)->Complete(outcome, code, block);
}
}
NFS_BIND_CODE(0x007f66a8, nfs::net::Report_7f66a8);
NFS_DIAGNOSTIC_CODE(0x007f66a8, nfs::net::Report_7f66a8);
