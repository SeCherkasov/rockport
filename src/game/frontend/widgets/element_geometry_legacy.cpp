#include "game/frontend/widgets/element_geometry.h"
#if defined(__i386__)
#include "core/original.h"
namespace nfs::frontend { namespace {
template<class T> T& At(void* p, unsigned o) { return *reinterpret_cast<T*>(static_cast<unsigned char*>(p) + o); }
struct Legacy final : ElementGeometryOwnership {
    FEngFont* FindFont(unsigned key) override { return CodeAt<FEngFont*(unsigned)>(0x585b50)(key); }
    bool Translate(unsigned key, unsigned short* text, unsigned bytes) override {
        return CodeAt<bool(unsigned short*, unsigned, unsigned)>(0x57e920)(text, bytes, key);
    }
    unsigned short TextAddressKey(const unsigned short* text) override { return static_cast<unsigned short>(reinterpret_cast<unsigned>(text)); }
    void Publish(ElementGeometry& element, const unsigned* position) override {
        CodeAt<void NFS_THISCALL(void*, const unsigned*, unsigned)>(0x5b8190)(element.owner, position, 0);
    }
};
}
ElementGeometry LegacyElementGeometry(void* element) {
    static Legacy ownership;
    auto* const placement = At<unsigned char*>(element, 0x2c);
    return {element, At<unsigned>(element, 0x18), At<unsigned>(element, 0x1c), At<unsigned>(element, 0x24),
        reinterpret_cast<volatile float*>(placement + 0x1c), reinterpret_cast<volatile float*>(placement + 0x38),
        At<unsigned>(element, 0x60), At<const unsigned short*>(element, 0x64), At<unsigned>(element, 0x6c),
        At<int>(element, 0x70), At<unsigned>(element, 0x74), ownership};
}
} // namespace nfs::frontend
#endif
