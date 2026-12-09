#include "game/anim/banks/bank.h"

#include "core/original.h"
#include "game/string/string.h"
#include "game/anim/original_data/objects.h"

namespace nfs::anim {
namespace {
struct BankAnimationListener;
using CountAnimations = int NFS_THISCALL(BankAnimationListener*);
using AnimationName = const char* NFS_THISCALL(BankAnimationListener*, int);
using AnimationEntry = void* NFS_THISCALL(BankAnimationListener*, int);
struct __attribute__((may_alias)) BankAnimationListenerTable {
    void* unknown00;
    CountAnimations* volatile count;
    void* unknown08;
    AnimationEntry* volatile entry;
    AnimationName* volatile name;
};
struct __attribute__((may_alias)) BankAnimationListener {
    BankAnimationListenerTable* volatile table;
};
static_assert(offsetof(BankAnimationListenerTable, count) == 4);
static_assert(offsetof(BankAnimationListenerTable, entry) == 0xc);
static_assert(offsetof(BankAnimationListenerTable, name) == 0x10);

BankLink* Head() { return reinterpret_cast<BankLink*>(NFS_AT(data_0090DB24)); }
CAnimBank* BankOf(BankLink* link) {
    return link != nullptr ? reinterpret_cast<CAnimBank*>(reinterpret_cast<unsigned>(link) - 4u) : nullptr;
}
}  // namespace

bool AnimationBanks::IsLoaded(unsigned key) {
    volatile unsigned word = key;
    return IsLoadedArgument(word);
}
bool AnimationBanks::IsLoadedArgument(const volatile unsigned& word) {
    BankLink* const sentinel = Head();
    for (BankLink* link = sentinel->next; link != sentinel;) {
        CAnimBank* const bank = BankOf(link);
        auto* const listener = static_cast<BankAnimationListener*>(bank->listener);
        if (listener != nullptr) {
            const int count = listener->table->count(listener);
            for (int index = 0; index < count; ++index) {
                const char* const name = listener->table->name(listener, index);
                const unsigned hash = str::Hash(name);
                // Each hash callback precedes the original caller's key-cell read.
                const unsigned key = word;
                if (key != hash) continue;
                auto* const current = static_cast<BankAnimationListener*>(bank->listener);
                const int currentCount = current->table->count(current);
                if (index < currentCount && current->table->entry(current, index) != nullptr) {
                    return true;
                }
            }
        }
        link = bank->links.next;
    }
    return false;
}
}  // namespace nfs::anim
