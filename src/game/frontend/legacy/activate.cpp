#include "game/message/queues/actionqueue.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/eastereggs.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL EasterEggs_ActivateEasterEgg(void* self, unsigned row);
}  // namespace nfs::frontend
namespace nfs::message {
void* NFS_THISCALL Construct_648db0(void* self, int port, unsigned config, unsigned owner, unsigned char live);
}  // namespace nfs::message


namespace nfs::frontend {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0065C210, 129 bytes. EasterEggs::Activate. Builds a 0x28C-byte action
// queue from gFastMem (0x005D29D0, no name) with ActionQueue::ActionQueue
// (0x00648DB0: port 0, config 0x82D21520, owner "movie q" 0x008A8DD0, not
// live), keeps it at +0x04 and enables it (ActionQueue::Enable 0x00644060,
// thiscall(1), ret 0x4) -- on a failed allocation the enable goes to a null
// queue, as in the original. Then clears +0x09, +0x0C, +0x38 and sets the
// active byte +0x08. The EH frame only unwinds the allocation. Thiscall, no
// words, bare ret.
void NFS_THISCALL Activate_65c210(void* self) {
    auto* const easterEggs = static_cast<::nfs::frontend::EasterEggs*>(self);
    using BuildFn = void* NFS_THISCALL(void* self, int port, unsigned config,
                                       unsigned owner, unsigned char live);
    using EnableFn = void NFS_THISCALL(void* self, int on);
    void* const memory = ::nfs::memory::FastMemAlloc(::nfs::memory::kFastMem, 0x28cu, nullptr);
    void* queue = nullptr;
    if (memory != nullptr) {
        queue = ::nfs::message::ActionQueue::Construct(memory, static_cast<int>(0), 0x82d21520u, reinterpret_cast<const void*>(NFS_AT(rdata_008A8DD0)), 0u);
    }
    easterEggs->field_4 = queue;
    ::nfs::CodeAt<EnableFn>(0x00644060u)(::nfs::Opaque(queue), 1);
    easterEggs->field_9 = 0u;
    easterEggs->field_c = 0u;
    easterEggs->field_38 = 0u;
    easterEggs->field_8 = 1u;
}

// 0x0065C410, 238 bytes. EasterEggs update: while active (+0x08) with a
// queue (+0x04) that is not empty (ActionQueue::IsEmpty 0x00633D80), takes
// each action (GetAction 0x00633DC0, thiscall(out), ret 0x4) and, for a
// press (value +0x08 equal to the cell at 0x0089096C: fucompp + test
// ah,0x44 + jp at 0x0065C466) while the 32-byte ring at +0x18 (start +0x3C,
// fill +0x38) has room, records its key byte. A full ring is compared with
// each 0x34-byte code at +0x10 (count +0x14); a match activates that egg
// (EasterEggs::ActivateEasterEgg 0x0065C2E0, thiscall(index), ret 0x4),
// otherwise the oldest key is dropped. Every action is popped (0x00633D90).
// Thiscall, no words, bare ret.
void NFS_THISCALL Update_65c410(void* self) {
    auto* const easterEggs = static_cast<::nfs::frontend::EasterEggs*>(self);
    using EmptyFn = bool NFS_THISCALL(void* queue);
    using GetFn = void NFS_THISCALL(void* queue, void** out);
    using PopFn = void NFS_THISCALL(void* queue);
    using ActivateFn = void NFS_THISCALL(void* self, unsigned index);
    if (easterEggs->field_8 == 0u ||
        easterEggs->field_4 == nullptr ||
        reinterpret_cast<::nfs::message::ActionQueue*>(easterEggs->field_4)->IsEmpty()) {
        return;
    }
    volatile unsigned char* const ring = &At<unsigned char>(self, 0x18u);
    do {
        void* action;
        action = reinterpret_cast<::nfs::message::ActionQueue*>(easterEggs->field_4)->GetAction();
        if (action != nullptr &&
            At<float>(action, 0x08u) == NFS_OBJ(sharedUnitAndBaseInterface, .unity) &&
            easterEggs->field_38 < 0x20u) {
            const unsigned fill = easterEggs->field_38;
            ring[(easterEggs->field_3c + fill) & 0x1fu] =
                static_cast<unsigned char>(At<unsigned>(action, 0x0u));
            easterEggs->field_38 = fill + 1u;
            if (fill + 1u == 0x20u) {
                bool matched = false;
                auto& ringStart = static_cast<volatile EasterEggs*>(easterEggs)->field_3c;
                unsigned count = easterEggs->codeCount;
                if (count != 0) {
                    const volatile auto* const codes = easterEggs->codes;
                    unsigned index = 0;
                    do {
                        const auto& code = codes[index];
                        const unsigned start = ringStart;
                        unsigned j = 0;
                        for (; j < sizeof(code.text); ++j) {
                            const auto expected = static_cast<unsigned char>(code.text[j]);
                            const auto actual = ring[(start + j) & 0x1fu];
                            if (expected != actual) {
                                break;
                            }
                        }
                        if (j == sizeof(code.text)) {
                            ::nfs::Named<ActivateFn>(&::nfs::frontend::EasterEggs_ActivateEasterEgg)(self, index);
                            matched = true;
                            break;
                        }
                        count = easterEggs->codeCount;
                    } while (++index < count);
                }
                if (!matched) {
                    ringStart = (ringStart + 1u) & 0x1fu;
                    easterEggs->field_38 = easterEggs->field_38 - 1u;
                }
            }
        }
        reinterpret_cast<::nfs::message::ActionQueue*>(easterEggs->field_4)->Advance();
    } while (!reinterpret_cast<::nfs::message::ActionQueue*>(easterEggs->field_4)->IsEmpty());
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0065c210, nfs::frontend::Activate_65c210);
NFS_DIAGNOSTIC_CODE(0x0065c210, nfs::frontend::Activate_65c210);
NFS_BIND_CODE(0x0065c410, nfs::frontend::Update_65c410);
NFS_DIAGNOSTIC_CODE(0x0065c410, nfs::frontend::Update_65c410);
