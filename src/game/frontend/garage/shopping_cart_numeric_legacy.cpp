#include "game/frontend/garage/shopping_cart_numeric.h"
#if defined(__i386__)
#include "core/original.h"
#include "core/original_data/shared/objects.h"
namespace nfs::frontend { namespace {
struct Legacy final:ShoppingCartPublication {
void Caption(ShoppingCartNumeric& row)override { CodeAt<void NFS_THISCALL(void*)>(0x7b63a0)(row.owner); }
void Texture(ElementGeometry* e,unsigned key)override { CodeAt<void(void*,unsigned)>(0x515b90)(e?e->owner:nullptr,key); }
void Integer(ElementGeometry* e,int value)override { CodeAt<int(void*,const char*,...)>(0x515d70)(e?e->owner:nullptr,reinterpret_cast<const char*>(NFS_AT(rdata_0089C2BC,0x14)),value); }
void Empty(ElementGeometry* e)override { CodeAt<int(void*,const char*,...)>(0x515d70)(e?e->owner:nullptr,reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel))); }
};
}
ShoppingCartPublication& LegacyShoppingCartPublication() { static Legacy publication;return publication; }
} // namespace nfs::frontend
#endif
