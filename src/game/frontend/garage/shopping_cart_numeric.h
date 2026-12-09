#pragma once
#include "game/frontend/widgets/element_geometry.h"
namespace nfs::frontend {
struct ShoppingCartPrice { volatile int score; };
struct ShoppingCartPart {
    ShoppingCartPrice* volatile price;
    ShoppingCartPrice* volatile counter;
    volatile unsigned char enabled;
};
struct ShoppingCartNumeric;
struct ShoppingCartPublication {
    virtual ~ShoppingCartPublication() = default;
    virtual void Caption(ShoppingCartNumeric&) = 0;
    virtual void Texture(ElementGeometry*, unsigned key) = 0;
    virtual void Integer(ElementGeometry*, int value) = 0;
    virtual void Empty(ElementGeometry*) = 0;
};
// Views refer to the live row and to the garage's current pending-part node.
struct ShoppingCartNumeric {
    void* owner;
    const volatile float& x;
    const volatile float& y;
    const volatile float& dataX;
    const volatile float& backingOffsetX;
    const volatile float& backingOffsetY;
    ElementGeometry* volatile& image;
    ElementGeometry* volatile& name;
    ElementGeometry* volatile& amount;
    ElementGeometry* volatile& data;
    ElementGeometry* volatile& backing;
    ShoppingCartPart* volatile& pending;
    const volatile unsigned char& careerFlags;
    const volatile unsigned char& allowHeat;
    const volatile unsigned char& backRoom;
    ShoppingCartPublication& publication;
    void Layout();
    void Refresh();
    bool PricesVisible() const;
};
} // namespace nfs::frontend
#if defined(__i386__)
namespace nfs::frontend { ShoppingCartPublication& LegacyShoppingCartPublication(); }
#endif
