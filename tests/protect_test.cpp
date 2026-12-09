// Обе стороны защищённого целого — проверка тем, что они обратны друг другу.
//
// Про эти две функции неизвестно почти ничего: ни как называется структура
// ключей, ни откуда она берётся, ни зачем игре понадобилось прятать целые.
// Известно ровно одно свойство, и оно единственное, на которое опирается код
// вокруг: Decode(Encode(x)) == x при любых ключах и любом x. Оно же — самая
// сильная проверка, какую можно поставить, не заходя в игру: перепутанная
// маска, переставленные множитель со слагаемым или потерянное отрицание
// ломают его сразу.
//
// Ключи берутся псевдослучайные, включая вырожденные: нулевая маска, маска из
// одних единиц, нулевые множители. Ни один из этих случаев не должен ломать
// обратимость — обе половины меняют только свою сторону маски, и это верно и
// тогда, когда сторона пуста.

#include "game/protect/value.h"

#include <cstdio>

namespace {

unsigned Next(unsigned& state) {
    state = state * 1664525u + 1013904223u;
    return state;
}

int failures = 0;

void Check(const nfs::protect::Keys& keys, unsigned value) {
    const unsigned encoded = nfs::protect::Encode(&keys, value);
    const unsigned back = nfs::protect::Decode(&keys, encoded);
    if (back != value) {
        std::printf("  не сходится: маска %08x значение %08x -> %08x -> %08x\n",
                    keys.mask, value, encoded, back);
        ++failures;
    }
}

}  // namespace

int main() {
    unsigned state = 0x12345678u;
    nfs::protect::Keys keys{};

    const unsigned masks[] = {0u, 0xffffffffu, 0x0000ffffu, 0xaaaaaaaau, 0x1u};
    for (unsigned mask : masks) {
        keys.mask = mask;
        keys.mul_18 = Next(state);
        keys.add_1c = Next(state);
        keys.mul_20 = Next(state);
        keys.add_24 = Next(state);
        keys.add_28 = Next(state);
        keys.mul_2c = Next(state);
        keys.add_30 = Next(state);
        keys.mul_34 = Next(state);
        for (int i = 0; i < 4096; ++i) {
            Check(keys, Next(state));
        }
        Check(keys, 0u);
        Check(keys, 0xffffffffu);
    }

    // И на полностью случайных ключах, маску в том числе.
    for (int round = 0; round < 512; ++round) {
        keys.mask = Next(state);
        keys.mul_18 = Next(state);
        keys.add_1c = Next(state);
        keys.mul_20 = Next(state);
        keys.add_24 = Next(state);
        keys.add_28 = Next(state);
        keys.mul_2c = Next(state);
        keys.add_30 = Next(state);
        keys.mul_34 = Next(state);
        for (int i = 0; i < 64; ++i) {
            Check(keys, Next(state));
        }
    }

    // Нулевые множители: обе половины вырождаются в тождество, но обратимость
    // от этого не должна зависеть.
    keys = nfs::protect::Keys{};
    keys.mask = 0x0f0f0f0fu;
    for (int i = 0; i < 256; ++i) {
        Check(keys, Next(state));
    }

    if (failures != 0) {
        std::printf("protect_test: ОШИБОК %d\n", failures);
        return 1;
    }
    std::printf("protect_test: ок\n");
    return 0;
}
