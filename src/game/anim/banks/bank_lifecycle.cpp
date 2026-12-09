#include "game/anim/banks/bank_dispatch_tables.h"
#include "game/memory/runtime_memory.h"
#include "game/anim/banks/bank.h"

#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
void ReleaseScenePool_445530(void*);

void CAnimBank::ResetFields() {
    present = 0;
    loader = nullptr;
    kind = 0;
    listener = nullptr;
    resource = 0;
    unknown10 = 0;
    unknown1c = 0;
    unknown28 = 0;
    unknown2c = 0;
    unknown30 = 0;
    unknown34 = 0;
}
CAnimBank* CAnimBank::Construct() {
    table = reinterpret_cast<void**>(AnimationBankDispatchTableAddress(8));
    ResetFields();
    return this;
}
void CAnimBank::Destroy() {
    table = reinterpret_cast<void**>(AnimationBankDispatchTableAddress(8));
}
CAnimBank* CAnimBank::Delete(unsigned flags) {
    volatile unsigned word = flags;
    return DeleteArgument(word);
}
CAnimBank* CAnimBank::DeleteArgument(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) ::nfs::memory::runtime::Release(this);
    return this;
}
CNFSAnimBank* CNFSAnimBank::Construct(void* sourceChunk) {
    void* volatile word = sourceChunk;
    return ConstructArgument(word);
}
CNFSAnimBank* CNFSAnimBank::ConstructArgument(void* const volatile& sourceChunk) {
    bank.ResetFields();
    // The chunk argument is read after all base-field stores.
    void* const source = sourceChunk;
    bank.table = reinterpret_cast<void**>(AnimationBankDispatchTableAddress(9));
    chunk = source;
    return this;
}
void CNFSAnimBank::Destroy() { bank.Destroy(); }
CNFSAnimBank* CNFSAnimBank::Delete(unsigned flags) {
    volatile unsigned word = flags;
    return DeleteArgument(word);
}
CNFSAnimBank* CNFSAnimBank::DeleteArgument(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) Named<decltype(ReleaseScenePool_445530)>(&ReleaseScenePool_445530)(this);
    return this;
}
}  // namespace nfs::anim
