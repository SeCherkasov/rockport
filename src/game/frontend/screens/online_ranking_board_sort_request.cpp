#include "core/original_data/shared/ranking_direction_tokens.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/screens/online_ranking_board.h"
#include "game/net/containers/filtered_list.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned HashUpperUnsigned(const char* text); }
namespace nfs::stl { unsigned NFS_THISCALL StoreFirstWord(unsigned* self, unsigned value); }
namespace nfs::net {
unsigned NFS_THISCALL FieldForPair_7902d0(void* self, int key);
}
namespace nfs::sweep13 { void* GetSingleton_799f50(); }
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

unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}
using QueueTextFn = void NFS_THISCALL(void* self, unsigned key,
                                      const void* text, int a, int b);    // 0x10

// ds:0x0091CADC is the frontend's screen stack; every screen in this band
// reaches it through this one word, and it is the operand of the `mov ecx`
// that precedes each of these calls.
inline void* ScreenStack() {
    return NFS_OBJ(publishedFrontendController);
}

// Resolve the named collection through the current frontend screen stack.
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

using StoreFirstWordFn = decltype(::nfs::stl::StoreFirstWord);

// Retire the glyph selected by the held direction. Name and screen-stack
// reads keep their original positions relative to each attribute callback.
void OnlineRankingBoard::RetireSortArrow(Class_0089F044* self, unsigned direction) {
    const unsigned arrow = ::nfs::str::HashUpperUnsigned(
        reinterpret_cast<const char*>(direction != 0 ? NFS_AT(rankingSortUpToken)
                                                     : NFS_AT(downDirectionToken)));

    const char* owner = At<const char*>(self, 0x10);
    void* collection = ResolveCollection(owner, 0x4f7e6ae9u);
    if (collection != nullptr) {
        void* entry = static_cast<::nfs::frontend::FEObject*>(collection)->FindScript(reinterpret_cast<const void*>(arrow));
        if (entry != nullptr) {
            static_cast<::nfs::frontend::FEObject*>(collection)->MakeScriptCurrent(entry, 0);
            At<unsigned>(entry, 0x10) = 0;
        }
    }
}

// Publish the embedded session view and the held sort word. The singleton and
// selected field are read again after StoreFirstWord, not cached across it.
void OnlineRankingBoard::SubmitSortRequest(Class_0089F044* self, unsigned sort) {
    ::nfs::Named<StoreFirstWordFn>(&::nfs::stl::StoreFirstWord)(
        static_cast<unsigned*>(::nfs::sweep13::GetSingleton_799f50()),
        reinterpret_cast<unsigned>(Bytes(self, 0x2c)));

    const unsigned field = ::nfs::net::FieldForPair_7902d0(
        ::nfs::sweep13::GetSingleton_799f50(),
        self->field_38);
    // The request carries our four-word row comparator as a callback value.
    // Its unread owner word and signed sort word retain the existing profile.
    ::nfs::net::FilteredList::SetSort(reinterpret_cast<void*>(field),
        self, reinterpret_cast<void*>(sort),
        reinterpret_cast<::nfs::net::FilteredList::ValueCompare*>(
            &OnlineRankingBoard::CompareRows));
}

// 0x542070, whole board ECX, no words, void RET0. Unknown cell358 remains a
// borrowed unsigned word; copy FRESH field350 after request callbacks.
void NFS_THISCALL OnlineRankingBoard::RequestColumnSort(Class_0089F044* self) {
    const unsigned column = static_cast<unsigned>(self->field_350);
    if (At<unsigned>(self, 0x358) == column) {
        self->field_35c ^= 0x80000000u;
    } else {
        self->field_35c = 0;
    }

    const unsigned direction = self->field_35c;
    const unsigned sort = column | direction;
    RetireSortArrow(self, direction);

    SubmitSortRequest(self, sort);

    At<unsigned>(self, 0x358) = static_cast<unsigned>(self->field_350);
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(ScreenStack()), 0xf1943ca3u,
        static_cast<const char*>(static_cast<const void*>(self->field_10)), -1, 0xff);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00542070, nfs::frontend::OnlineRankingBoard::RequestColumnSort);
NFS_DIAGNOSTIC_CODE(0x00542070, nfs::frontend::OnlineRankingBoard::RequestColumnSort);
