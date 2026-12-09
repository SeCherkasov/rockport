#pragma once
#include "game/frontend/text/fengfont.h"
namespace nfs::frontend {
struct ElementGeometry;
struct ElementGeometryOwnership {
    virtual ~ElementGeometryOwnership() = default;
    virtual FEngFont* FindFont(unsigned key) = 0;
    virtual bool Translate(unsigned key, unsigned short* text, unsigned bytes) = 0;
    virtual unsigned short TextAddressKey(const unsigned short* text) = 0;
    virtual void Publish(ElementGeometry&, const unsigned* position) = 0;
};
// These are live borrowed fields, not a copy of the i686 object layout.
struct ElementGeometry {
    void* owner;
    const volatile unsigned& kind;
    const volatile unsigned& style;
    const volatile unsigned& fontKey;
    volatile float* position;
    volatile float* extent;
    const volatile unsigned& textKey;
    const unsigned short* const volatile& text;
    const volatile unsigned& alignment;
    const volatile int& lineAdvance;
    const volatile unsigned& width;
    ElementGeometryOwnership& ownership;
};
void ElementOrigin(ElementGeometry*, float* x, float* y);
void ElementFarCorner(ElementGeometry*, float* x, float* y);
void ElementExtent(ElementGeometry*, float* x, float* y);
void PlaceElementOrigin(ElementGeometry*, float x, float y);
void PostElementRecord(ElementGeometry*, float x, float y);
#if defined(__i386__)
ElementGeometry LegacyElementGeometry(void*);
#endif
} // namespace nfs::frontend
