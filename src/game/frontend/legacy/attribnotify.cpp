#include "game/frontend/engine/frontend_controller_slot.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// 0x0052B130, 0x0052B1D0 and 0x0052B2A0: three listeners of the same shape,
// registered somewhere with five arguments and reading two of them.
//
// The first thing each does is answer the question it was called about: it
// takes no interest in anything but one kind, 0x0C407210, and returns at once
// for the rest. Then it writes a hash into one global -- that hash is the only
// thing separating the three, and two of them write the same one -- and goes
// looking for a widget by the name it was handed, exactly the way
// frontend/pingcircles.cpp does: find the owner by name, find the widget in it
// by a key, then make one of its entries current and put its counter back to
// zero. Every one of those steps is ours already and is called by name.
//
// The five arguments are in the signature because the original takes them off
// the stack itself. Three are never read.

namespace nfs::frontend {
// frontend/nodewalk.cpp
void* NFS_THISCALL LookupName(void* self, const char* name);
void* NFS_THISCALL FindByMatcher(void* self, const void* key);
void SelectEntryByKey(void* self, const void* key, char alsoClear);
}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

constexpr auto kRegistry = NFS_DATA_LOCATION(publishedFrontendController);
constexpr auto kAnswered = NFS_DATA_LOCATION(bss_0091CA2C);

// The one kind these three answer to, and the two keys every one of them uses.
constexpr unsigned kKind = 0x0c407210u;
constexpr unsigned kWidgetKey = 0x47ff4e7cu;
constexpr unsigned kEntryKey = 0xde6eff34u;

}  // namespace

template <unsigned Answer>
void NFS_STDCALL NotifyWidget(const char* name, unsigned kind, unsigned,
                              unsigned, unsigned) {
    if (kind != kKind) {
        return;
    }
    *reinterpret_cast<unsigned*>(NFS_LOCATION_ADDRESS(kAnswered)) = Answer;
    if (name == nullptr) {
        return;
    }

    void* const owner =
        LookupName(*reinterpret_cast<void**>(NFS_LOCATION_ADDRESS(kRegistry)), name);
    if (owner == nullptr) {
        return;
    }
    void* const widget =
        FindByMatcher(owner, reinterpret_cast<const void*>(kWidgetKey));
    SelectEntryByKey(widget, reinterpret_cast<const void*>(kEntryKey), 1);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0052b130, nfs::frontend::NotifyWidget<0xfdae152fu>);
NFS_DIAGNOSTIC_CODE(0x0052b130, nfs::frontend::NotifyWidget<0xfdae152fu>);
NFS_BIND_CODE(0x0052b1d0, nfs::frontend::NotifyWidget<0xfdae152fu>);
NFS_DIAGNOSTIC_CODE(0x0052b1d0, nfs::frontend::NotifyWidget<0xfdae152fu>);
NFS_BIND_CODE(0x0052b2a0, nfs::frontend::NotifyWidget<0x33195cf0u>);
NFS_DIAGNOSTIC_CODE(0x0052b2a0, nfs::frontend::NotifyWidget<0x33195cf0u>);
