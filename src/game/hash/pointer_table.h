#pragma once

namespace nfs::hash {

// A pair of key words selects an opaque value. The representation is shared
// with existing message and resource records until their consumers migrate.
class PointerTable {
public:
    struct Slot {
        unsigned keyLow;
        unsigned keyHigh;
        void* value;
        unsigned probeCount;

        bool Empty() const { return value == this; }
        bool Matches(unsigned low, unsigned high) const;
        void Clear();
    };

    unsigned FindSlot(unsigned low, unsigned high) const;
    void* Find(unsigned low, unsigned high) const;
    bool Insert(unsigned low, unsigned high, void* value);
    bool InsertAndRehash(unsigned low, unsigned high, void* value);
    void* Take(unsigned index);
    void Rehash(unsigned capacity);
    void Rebuild(Slot* previous, unsigned count, bool release);
    unsigned CloseGap(unsigned home, unsigned hole);
    void Release();

private:
    Slot* slots_;
    unsigned capacity_;
    unsigned size_;
    unsigned flags_;

    friend struct PointerTableLayout;
};
static_assert(sizeof(PointerTable) == 0x10);
static_assert(sizeof(PointerTable::Slot) == 0x10);

}  // namespace nfs::hash
