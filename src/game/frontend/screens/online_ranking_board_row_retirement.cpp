#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/screens/online_ranking_board.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
int FormatIgnoringSize(char* destination, int size, const char* format, ...);
unsigned HashUpperUnsigned(const char* text);
}
namespace nfs::frontend {
void* NFS_THISCALL LookupName(void* self, const char* name);
void* NFS_THISCALL FindByMatcher(void* self, const void* key);

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// ds:0x0091CADC is the frontend's screen stack; every screen in this band
// reaches it through this one word, and it is the operand of the `mov ecx`
// that precedes each of these calls.
inline void* ScreenStack() {
    return NFS_OBJ(publishedFrontendController);
}

// Resolve the row collection through the current frontend screen stack.
void* ResolveCollection(const char* name, unsigned collection) {
    if (name == nullptr) {
        return nullptr;
    }
    void* node = ::nfs::frontend::LookupName(ScreenStack(), name);
    if (node == nullptr) {
        return nullptr;
    }
    return ::nfs::frontend::FindByMatcher(
        node, reinterpret_cast<const void*>(collection));
}

}  // namespace

// The public operation owns the POS%d scratch through every callback. Read
// the board name only after formatting/hashing; preserve the null lookup path
// and retire the entry before clearing its payload word. No ownership changes.
void NFS_THISCALL OnlineRankingBoard::RetirePosition(Class_0089F044* self, int index) {
    char name[0x20];
    ::nfs::str::FormatIgnoringSize(name, 0x20,
                                   reinterpret_cast<const char*>(NFS_AT(rdata_0089C32C)),
                                   index + 1);
    const unsigned key = ::nfs::str::HashUpperUnsigned(name);

    void* collection =
        ResolveCollection(At<const char*>(self, 0x10), 0x551015cdu);
    if (collection != nullptr) {
        void* entry = static_cast<::nfs::frontend::FEObject*>(collection)->FindScript(reinterpret_cast<const void*>(key));
        if (entry != nullptr) {
            static_cast<::nfs::frontend::FEObject*>(collection)->MakeScriptCurrent(entry, 0);
            At<unsigned>(entry, 0x10) = 0;
        }
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00541f70, nfs::frontend::OnlineRankingBoard::RetirePosition);
NFS_DIAGNOSTIC_CODE(0x00541f70, nfs::frontend::OnlineRankingBoard::RetirePosition);
