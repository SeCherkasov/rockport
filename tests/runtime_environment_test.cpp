#include "platform/runtime_environment.h"

#include <cassert>
#include <cstdlib>
#include <cstring>
#include <unordered_set>

int main() {
    char first[] = "NAME=value with spaces";
    char second[] = "EMPTY=";
    char hidden[] = "=C:=C:\\game";
    char* source[] = {first, hidden, second, nullptr};
    // Fail every allocation position, including the pointer array, then
    // verify success. No host string may be freed or borrowed on either path.
    for (unsigned failure = 0; failure <= 3; ++failure) {
        unsigned calls = 0;
        std::unordered_set<void*> owned;
        auto allocate = [&](unsigned bytes) -> void* {
            if (calls++ == failure) return nullptr;
            void* block = std::malloc(bytes);
            assert(block != nullptr);
            owned.insert(block);
            return block;
        };
        auto release = [&](void* block) {
            assert(owned.erase(block) == 1);
            std::free(block);
        };
        char** copy = nfs::platform::detail::CopyEnvironment(source, allocate, release);
        if (failure < 3) {
            assert(copy == nullptr);
        } else {
            assert(copy != nullptr && copy[2] == nullptr);
            assert(copy[0] != first && copy[1] != second);
            assert(std::strcmp(copy[0], first) == 0);
            assert(std::strcmp(copy[1], second) == 0);
            copy[0][0] = 'X';
            assert(first[0] == 'N');
            release(copy[0]);
            release(copy[1]);
            release(copy);
        }
        assert(owned.empty());
    }
    for (char** empty : {static_cast<char**>(nullptr), source + 3}) {
        char** copy = nfs::platform::detail::CopyEnvironment(empty,
            [](unsigned bytes) { return std::malloc(bytes); },
            [](void* block) { std::free(block); });
        assert(copy != nullptr && copy[0] == nullptr);
        std::free(copy);
    }
}
