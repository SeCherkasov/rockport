// MD5 (0x00650410 и его четыре спутника) против векторов RFC 1321.
//
// Это вторая после padhash_test проверка в проекте, которая доказывает
// восстановленный код без запуска игры, и доказывает больше: вектора взяты не
// из бинарника, а из стандарта, так что сойтись они могут только если наша
// реализация — действительно MD5, и если раскладка контекста (длина, состояние,
// блок, флаг) прочитана верно. Ошибка в любом из пяти сдвигов, в порядке
// констант, в дополнении или в записи счётчика бит развалит хотя бы один
// вектор.
//
// Хостовая сборка проверяет тот же hex-алфавит, что и самостоятельная игра.

#include "game/hash/md5.h"

#include <cstdio>
#include <cstring>

namespace {

int g_failures = 0;

struct Vector {
    const char* input;
    const char* expected;
};

// Приложение A.5 RFC 1321, все семь.
const Vector kVectors[] = {
    { "", "d41d8cd98f00b204e9800998ecf8427e" },
    { "a", "0cc175b9c0f1b6a831c399e269772661" },
    { "abc", "900150983cd24fb0d6963f7d28e17f72" },
    { "message digest", "f96b697d7cb7938d525a2f31aaf161d0" },
    { "abcdefghijklmnopqrstuvwxyz", "c3fcd3d76192e4007dfb496cca67e13b" },
    { "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789",
      "d174ab98d277d9f5a5611c2c9f419d9f" },
    { "123456789012345678901234567890123456789012345678901234567890"
      "12345678901234567890",
      "57edf4a22be3c955ac49da2e2107b67a" },
};

// Свежий контекст. Флаг «готово» выставлен: именно так первый Update узнаёт,
// что состояние надо инициализировать — сама функция этого не делает нигде
// больше, и контекст, розданный с нулевым флагом, продолжил бы чужой хеш.
void Reset(nfs::hash::Md5& ctx) {
    std::memset(&ctx, 0, sizeof(ctx));
    ctx.finished = 1;
}

void Check(const char* what, const char* got, const char* expected) {
    if (got == nullptr || std::strcmp(got, expected) != 0) {
        std::printf("  ПРОВАЛ %s:\n    получили %s\n    ждали    %s\n", what,
                    got != nullptr ? got : "(null)", expected);
        ++g_failures;
    }
}

}  // namespace

int main() {
    nfs::hash::Md5 ctx;

    // Пустая строка: Update ничего не кладёт, длина остаётся нулём, и обе
    // выдачи обязаны ответить null — оригинал проверяет счётчик байт, а не
    // флаг. Сам хеш пустой строки при этом получить можно только через
    // Finish напрямую, что тест и делает.
    Reset(ctx);
    nfs::hash::Md5Update(&ctx, "", -1);
    if (nfs::hash::Md5DigestText(&ctx) != nullptr) {
        std::printf("  ПРОВАЛ: пустой ввод обязан давать null\n");
        ++g_failures;
    }
    Reset(ctx);
    ctx.length = 0;
    ctx.state[0] = 0x67452301u;
    ctx.state[1] = 0xefcdab89u;
    ctx.state[2] = 0x98badcfeu;
    ctx.state[3] = 0x10325476u;
    ctx.finished = 0;
    nfs::hash::Md5Finish(&ctx);
    Check("\"\" (через Finish)", ctx.text, kVectors[0].expected);

    // Остальные шесть — обычным путём.
    for (unsigned i = 1; i < sizeof(kVectors) / sizeof(kVectors[0]); ++i) {
        Reset(ctx);
        nfs::hash::Md5Update(&ctx, kVectors[i].input, -1);
        Check(kVectors[i].input, nfs::hash::Md5DigestText(&ctx),
              kVectors[i].expected);
    }

    // Длина, переданная явно, обязана давать то же, что и измеренная.
    Reset(ctx);
    nfs::hash::Md5Update(&ctx, "abc", 3);
    Check("abc (длина явно)", nfs::hash::Md5DigestText(&ctx),
          kVectors[2].expected);

    // Кормление по одному байту — проверка границы блока: 64-байтовый рубеж
    // должен приходиться ровно туда же, куда при разовой подаче.
    Reset(ctx);
    for (const char* p = kVectors[6].input; *p != '\0'; ++p) {
        nfs::hash::Md5Update(&ctx, p, 1);
    }
    Check("80 цифр по одному байту", nfs::hash::Md5DigestText(&ctx),
          kVectors[6].expected);

    // Ровно 64 байта: дополнение обязано занять целый лишний блок.
    {
        char block[65];
        std::memset(block, 'x', 64);
        block[64] = '\0';
        Reset(ctx);
        nfs::hash::Md5Update(&ctx, block, 64);
        Check("64 x 'x'", nfs::hash::Md5DigestText(&ctx),
              "c1bb4f81d892b2d57947682aeb252456");
    }

    // Ровно 56 байт: длина попадает в тот блок, где начинается дополнение.
    {
        char block[57];
        std::memset(block, 'y', 56);
        block[56] = '\0';
        Reset(ctx);
        nfs::hash::Md5Update(&ctx, block, 56);
        Check("56 y", nfs::hash::Md5DigestText(&ctx),
              "6c830a5d23df58dbe0171eb5639bf3e4");
    }

    // Байты и текст обязаны совпадать между собой.
    Reset(ctx);
    nfs::hash::Md5Update(&ctx, "abc", -1);
    const unsigned char* const bytes = nfs::hash::Md5Digest(&ctx);
    char text[33];
    for (int i = 0; i < 16; ++i) {
        std::sprintf(text + i * 2, "%02x", bytes[i]);
    }
    Check("байты против текста", text, kVectors[2].expected);

    // Повторный Update после выдачи обязан начать заново, а не продолжить.
    nfs::hash::Md5Update(&ctx, "abc", -1);
    Check("повторный Update", nfs::hash::Md5DigestText(&ctx),
          kVectors[2].expected);

    if (g_failures != 0) {
        std::printf("md5_test: провалов %d\n", g_failures);
        return 1;
    }
    std::printf("md5_test: ок\n");
    return 0;
}
