#include "game/frontend/garage/feshoppingcartitem.h"

#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {

FEShoppingCartItem* FEShoppingCartItem::Initialize(Class_008B751C* part) {
    const unsigned word = reinterpret_cast<unsigned>(part);
    return InitializeArgument(word);
}

FEShoppingCartItem* FEShoppingCartItem::InitializeArgument(const unsigned& part) {
    menuItem.Initialize(1);
    const unsigned captured = static_cast<const volatile unsigned&>(part);
    auto* const fields = static_cast<volatile FEShoppingCartItem*>(this);
    fields->pendingPart = reinterpret_cast<Class_008B751C*>(captured);
    fields->table = NFS_AT(rdata_008B7518, 8);
    return this;
}

void NFS_THISCALL FEShoppingCartItem::DestroyEntry(FEShoppingCartItem* self) {
    static_cast<volatile FEShoppingCartItem*>(self)->table = NFS_AT(rdata_0089B890);
}

}  // namespace nfs::frontend
