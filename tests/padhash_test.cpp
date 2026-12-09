// Проверка HashUpper (0x00460BC0) — единственное в круге, что можно
// проверить без игры.
//
// Проверка не круговая. Константы ниже взяты из дерева сравнений внутри
// 0x0063CD80: их туда положил компилятор EA в 2005 году, и наш код на них
// никак не влияет. Имена устройств восстановлены отдельно — по строкам
// DirectInput, которые перечисляет тот же движок. Если наша реализация хеша
// отличается от оригинальной хоть одним шагом, ни одна из одиннадцати пар не
// сойдётся.
//
// Пустая строка проверяется отдельно: игра хеширует её всякий раз, когда
// геймпад не подключён, и ответ 0xFFFFFFFF — это «ни одно устройство», а не
// «устройство номер ноль».

#include "game/string/string.h"

#include <cstdio>
#include <cstring>

namespace {

struct Case {
    const char* name;
    unsigned expected;
};

// Одиннадцать имён продуктов DirectInput и константы, с которыми оригинал их
// сравнивает.
const Case kCases[] = {
    { "Logitech WingMan RumblePad USB",          0x2829b425u },
    { "XBOX 360 For Windows (Controller)",       0x3f5996e0u },
    { "Logitech Driving Force USB",              0x5fb6ccbau },
    { "Logitech WingMan Precision USB Gamepad",  0x48c6c364u },
    { "Logitech Dual Action USB",                0x6006c8bcu },
    { "Logitech Cordless Rumblepad 2 USB",       0x2e19c5a5u },
    { "Logitech RumblePad 2 USB",                0x89e99e26u },
    { "Logitech WingMan Cordless Gamepad USB",   0x79046f57u },
    { "Logitech MOMO Racing USB",                0xadde9f04u },
    { "Logitech WingMan Formula Force GP USB",   0xb84bc4e5u },
    { "Logitech WingMan Gamepad Extreme (USB)",  0xb7c24363u },
};

int g_failures = 0;

void Check(const char* what, unsigned got, unsigned expected) {
    if (got != expected) {
        std::printf("  ПРОВАЛ %s: получили %08x, ждали %08x\n", what, got,
                    expected);
        ++g_failures;
    }
}

}  // namespace

int main() {
    for (const Case& c : kCases) {
        Check(c.name, nfs::str::HashUpper(c.name), c.expected);
    }

    // Пустая строка — это затравка, не тронутая ничем.
    Check("\"\"", nfs::str::HashUpper(""), 0xFFFFFFFFu);

    // Свёртка регистра касается только 'a'..'z'. Цифры, пробелы и скобки
    // проходят как есть — если бы оригинал делал `and 0x5F` без диапазонной
    // проверки, '2' превратилась бы в 0x12, а '(' в 0x08, и имена с ними
    // («RumblePad 2», «(Controller)») разошлись бы с константами. Пары выше
    // это уже ловят; здесь то же самое сказано прямо.
    Check("регистр", nfs::str::HashUpper("abc"), nfs::str::HashUpper("ABC"));
    if (nfs::str::HashUpper("2") == nfs::str::HashUpper("\x12")) {
        std::printf("  ПРОВАЛ: свёртка регистра задела цифру\n");
        ++g_failures;
    }

    // Знаковое расширение байта. В именах продуктов такого не бывает, но
    // оригинал берёт байт через movsx, и наша реализация обязана тоже:
    // 0x80 добавляет -128, а не +128.
    {
        const char high[] = { '\x80', '\0' };
        Check("movsx", nfs::str::HashUpper(high),
              0xFFFFFFFFu * 0x21u + static_cast<unsigned>(-128));
    }

    if (g_failures != 0) {
        std::printf("padhash_test: провалов %d\n", g_failures);
        return 1;
    }
    std::printf("padhash_test: ок (%zu имён)\n",
                sizeof(kCases) / sizeof(kCases[0]));
    return 0;
}
