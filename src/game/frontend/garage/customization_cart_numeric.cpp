#include "game/frontend/garage/customization_cart_numeric.h"
#include "game/frontend/garage/garage_widget_numeric.h"
#include "core/hook.h"
#include <bit>
namespace nfs::frontend {
namespace {
bool Exempt(unsigned slot) {
    switch(slot) { case 0x4f: case 0x50: case 0x51: case 0x52:
    case 0x72: case 0x85: case 0x86: case 0x87: return true;
    default: return false; }
}
unsigned TradeIn(GarageCostPart* saved) {
    if (!saved) return 0;
    const int score=std::bit_cast<int>(static_cast<unsigned>(saved->score));
    return static_cast<unsigned>(GarageTradeInPrice(&score));
}
}
int GarageCartNumeric::PendingCost(int mode) {
    unsigned total=0;
    for(auto* carrier=head.next;carrier!=&head;carrier=carrier->next) {
        if(!carrier->marked) continue;
        if(mode==0||mode==2) {
            auto* const part=carrier->selected;
            if(part->heat.stock||!Exempt(part->heat.slot)) {
                if(runtime.BackRoom()) total+=1;
                else total+=carrier->selected->score;
            }
        }
        if(mode==1||(mode==2&&!runtime.BackRoom())) total-=TradeIn(carrier->saved);
    }
    return std::bit_cast<int>(total);
}
void GarageCartNumeric::Settle(GarageCostCarrier& carrier, GarageCostPart& held) {
    if(held.heat.slot==0x72) return;
    if(runtime.BackRoom()) {
        auto* const selected=carrier.selected;
        if(selected->heat.stock) runtime.ReleaseCategory(selected->category);
        else runtime.ReleasePart(selected->heat.slot);
        return;
    }
    auto* const saved=carrier.saved;
    const unsigned price=carrier.selected->score;
    const unsigned owed=price-TradeIn(saved);
    auto& balance=runtime.Balance();
    if(std::bit_cast<int>(owed)>=0) {
        const unsigned current=balance;
        balance=owed>current?0:current-owed;
    } else balance=balance-owed;
}
void GarageCartNumeric::ApplyPendingParts() {
    volatile float* const heat=runtime.CareerHeat();
    for(auto* carrier=head.next;carrier!=&head;carrier=carrier->next) {
        if(!carrier->marked) continue;
        const bool career=(runtime.CareerFlags()&1u)!=0;
        auto* const held=carrier->selected;
        if(career||runtime.AllowHeat()) Settle(*carrier,*held);
        if(held->heat.stock) runtime.CommitLevel(held->category,held->kind);
        else {
            runtime.StorePart(*held);
            runtime.PublishPart(held->heat.slot,held->heat.installedRecord);
            rating.Apply(&held->heat,*heat);
        }
    }
    runtime.ClearCarriers();
    runtime.RefreshGarage();
}
#if defined(__x86_64__)
namespace {
int PendingGarageCost(GarageCartNumeric* cart,int mode) { return cart->PendingCost(mode); }
void ApplyGarageCart(GarageCartNumeric* cart) { cart->ApplyPendingParts(); }
}
NFS_BIND_CODE(0x007aed80, PendingGarageCost);
NFS_BIND_CODE(0x007bab60, ApplyGarageCart);
#endif
} // namespace nfs::frontend
