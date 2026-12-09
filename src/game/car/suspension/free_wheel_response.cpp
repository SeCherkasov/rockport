#include "game/car/suspension/free_wheel_response.h"
#include "game/math/calculation.h"
namespace nfs::car {
namespace {
template <class T> T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
} // namespace
void StepFreeWheel(void* self, float elapsed, const volatile float& responseRate) {
    math::WithPrecision([&]<class Real>() {
        At<unsigned>(self, 0x108) = 0;
        At<unsigned>(self, 0xd4) = 0;
        At<unsigned>(self, 0xe8) = 0;
        At<unsigned>(self, 0x100) = 0;
        const bool running = At<float>(self, 0xcc) > 0 && At<int>(self, 0x104) == 1;
        At<unsigned char>(self, 0x10c) = running ? 1 : 0;
        if (running)
            At<unsigned>(self, 0xd0) = 0;
        else {
            volatile float next =
                (Real(At<float>(self, 0xe0)) / responseRate) * elapsed + At<float>(self, 0xd0);
            At<float>(self, 0xd0) = next;
        }
        At<unsigned>(self, 0xd8) = 0;
        At<unsigned>(self, 0xdc) = 0;
        At<unsigned>(self, 0x110) = 0;
        At<unsigned>(self, 0x114) = 0;
    });
}
} // namespace nfs::car
