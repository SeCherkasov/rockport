#include <stdio.h>
#include <string.h>

#include "case.h"
#include "image.h"

namespace nfs::diff {
namespace {

Registration* g_first = nullptr;

}  // namespace

Registration::Registration(const char* name, Address address, Body body)
    : name_(name), address_(address), body_(body), next_(g_first) {
    g_first = this;
}

int CompareFloats(const char* what, const float* ours, const float* theirs,
                  unsigned count) {
    int bad = 0;
    for (unsigned index = 0; index < count; ++index) {
        if (memcmp(&ours[index], &theirs[index], sizeof(float)) == 0) {
            continue;
        }
        if (bad == 0) { printf("    %s:\n", what); }
        printf("      [%2u]  оригинал %14.6g (%08x)   наша %14.6g (%08x)\n",
               index, static_cast<double>(theirs[index]),
               __builtin_bit_cast(unsigned, theirs[index]),
               static_cast<double>(ours[index]),
               __builtin_bit_cast(unsigned, ours[index]));
        ++bad;
    }
    return bad;
}

int CompareWords(const char* what, const void* ours, const void* theirs,
                 unsigned bytes) {
    const unsigned char* left = static_cast<const unsigned char*>(ours);
    const unsigned char* right = static_cast<const unsigned char*>(theirs);
    int bad = 0;
    unsigned index = 0;
    for (; index + sizeof(unsigned) <= bytes; index += sizeof(unsigned)) {
        unsigned a = 0;
        unsigned b = 0;
        memcpy(&a, left + index, sizeof a);
        memcpy(&b, right + index, sizeof b);
        if (a == b) { continue; }
        if (bad == 0) { printf("    %s:\n", what); }
        printf("      +0x%02x  оригинал %08x   наша %08x\n", index, b, a);
        ++bad;
    }
    // Хвост короче слова. Раньше деление отбрасывало его целиком, и сверка
    // однобайтового ответа не сравнивала ничего — молча возвращая «совпало».
    for (; index < bytes; ++index) {
        if (left[index] == right[index]) { continue; }
        if (bad == 0) { printf("    %s:\n", what); }
        printf("      +0x%02x  оригинал %02x   наша %02x\n",
               index, right[index], left[index]);
        ++bad;
    }
    return bad;
}

int RunAll() {
    int total = 0;
    int cases = 0;
    for (const Registration* it = g_first; it != nullptr; it = it->next_) {
        const int bad = it->body_();
        total += bad;
        ++cases;
        printf("  %-28s 0x%08x  %s\n", it->name_, it->address_,
               bad == 0 ? "сходится" : "РАСХОЖДЕНИЕ");
    }
    printf("разборов: %d, расхождений: %d\n", cases, total);
    return total;
}

}  // namespace nfs::diff

int main(int argc, char** argv) {
    // Без этого вывод буферизуется, и упавший разбор уносит с собой хвост
    // буфера: видно, что стенд упал, но не видно, на чём.
    setvbuf(stdout, nullptr, _IONBF, 0);

    if (argc < 2) {
        printf("нужен путь к speed.exe (в виде, понятном Windows-стороне)\n");
        return 2;
    }

    if (const char* why = nfs::diff::MapImage(argv[1])) {
        printf("образ не разложен: %s\n  %s\n", why, argv[1]);
        return 2;
    }

    return nfs::diff::RunAll() == 0 ? 0 : 1;
}
