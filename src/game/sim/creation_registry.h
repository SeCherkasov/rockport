#pragma once

namespace nfs::sim {

// Object and activity creation use separate keyed factory lists. Each factory
// sees a three-word header followed by one untouched physical stack word.
class CreationRegistry final {
public:
    struct __attribute__((may_alias)) Entry {
        unsigned volatile key;
        unsigned volatile callback;
        Entry* volatile next;
    };

    static void* __attribute__((naked)) CreateObject(
        unsigned key, unsigned first, unsigned second, const void* parameters);
    static void* __attribute__((naked)) CreateActivity(
        unsigned key, unsigned first, unsigned second, unsigned third);

private:
    friend struct CreationRegistryStartup;
    static Entry* Find(Entry* entry, unsigned key);
    static Entry* Prepare(Entry* first, volatile unsigned* arguments,
                          volatile unsigned* packet);
    static Entry* PrepareObject(volatile unsigned* arguments,
                                volatile unsigned* packet);
    static Entry* PrepareActivity(volatile unsigned* arguments,
                                  volatile unsigned* packet);
};

}  // namespace nfs::sim
