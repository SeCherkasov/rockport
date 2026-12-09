#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/online/online_connection_flow_detail.h"

namespace nfs::frontend {
using namespace connection_flow_detail;

void OnlineConnectionFlow::RegisterStage(unsigned nameSlot, unsigned update, unsigned destination) {
    const char* name = Cell<const char* volatile>(nameSlot);
    // Native EBP retains this name across lookup and allocation.
    asm volatile("" : "+r"(name) : : "memory");
    if (FindByName_520260(this, name) != nullptr) return;
    auto* const block = static_cast<OnlineConnectionStage*>(memory::runtime::Allocate(sizeof(OnlineConnectionStage)));
    if (block != nullptr) {
        static_cast<volatile OnlineConnectionStage*>(block)->package = name;
        static_cast<volatile OnlineConnectionStage*>(block)->updateHandler = update;
        static_cast<volatile OnlineConnectionStage*>(block)->destinationHandler = destination;
    }
    auto* stage = block;
    // Keep the original null splice distinct from the guarded payload writes.
    asm volatile("" : "+r"(stage) : : "memory");
    OnlineConnectionStage* const tail = View(this)->stages.previous;
    // Allocation failure deliberately follows the native null splice; no new
    // recovery policy is added to the original list implementation.
    static_cast<volatile OnlineConnectionLinks*>(&tail->links)->next = stage;
    View(this)->stages.previous = stage;
    static_cast<volatile OnlineConnectionLinks*>(&stage->links)->previous = tail;
    static_cast<volatile OnlineConnectionLinks*>(&stage->links)->next = Anchor(this);
}

void OnlineConnectionFlow::OpenStage(const char* package) {
    auto* const stage = static_cast<OnlineConnectionStage*>(FindByName_520260(this, package));
    View(this)->current = stage;
    const char* const selected = static_cast<volatile OnlineConnectionStage*>(stage)->package;
    ::nfs::frontend::ScreenPackageStack::Switch(Engine(), reinterpret_cast<unsigned char*>(const_cast<char*>(selected)), nullptr, nullptr, 0);
}

void OnlineConnectionFlow::ClearStages() {
    OnlineConnectionStage* stage = View(this)->stages.next;
    while (stage != Anchor(this)) {
        OnlineConnectionStage* const next = static_cast<volatile OnlineConnectionStage*>(stage)->links.next;
        OnlineConnectionStage* const previous = static_cast<volatile OnlineConnectionStage*>(stage)->links.previous;
        static_cast<volatile OnlineConnectionLinks*>(&previous->links)->next = next;
        static_cast<volatile OnlineConnectionLinks*>(&next->links)->previous = previous;
        memory::runtime::Release(stage);
        stage = View(this)->stages.next;
    }
}

void OnlineConnectionFlow::Destroy() {
    View(this)->table = NFS_AT(rdata_0089E7A0, 0xc);
    ClearStages();
}

OnlineConnectionFlow* OnlineConnectionFlow::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0)
        memory::runtime::Release(this);
    return this;
}
} // namespace nfs::frontend
