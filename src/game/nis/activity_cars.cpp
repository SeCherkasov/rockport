#include "game/sim/cinematic_storage.h"
#include "game/containers/ordered_tree_cursor.h"
#include "game/nis/nisactivity.h"

#include "core/opaque.h"
#include "core/original.h"
#include "game/memory/pools/fast_memory.h"
#include "core/original_data/shared/objects.h"

namespace nfs::nis {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
void** Table(void* object) { return *reinterpret_cast<void** volatile*>(object); }
template<class Fn> Fn* Entry(void** table, unsigned offset) { return reinterpret_cast<Fn*>(reinterpret_cast<void* volatile*>(table)[offset / 4]); }
using Call = void NFS_THISCALL(void*);
using Flag = void NFS_THISCALL(void*, unsigned);
using Accept = unsigned char NFS_THISCALL(void*, void*);
using Ready = unsigned char NFS_THISCALL(void*);
using EraseNode = void** NFS_THISCALL(NISCarTree*, void**, NISCarNode*);
using FindInterface = void* NFS_THISCALL(void*, const void*);
struct __attribute__((may_alias)) CarIdentity {
    unsigned unknown00;
    unsigned volatile id;
};
struct __attribute__((may_alias)) CarInterfaces {
    unsigned unknown00;
    void* volatile interfaces;
};
void* FindIn(void* car, unsigned key) {
    void* const interfaces = static_cast<CarInterfaces*>(car)->interfaces;
    return CodeAt<FindInterface>(0x005d59f0u)(interfaces, reinterpret_cast<const void*>(key));
}
}  // namespace

void NISActivity::RemoveCar(void* car) { RemoveCarArgument(car); }
void NISActivity::RemoveCarArgument(void* const volatile& carWord) {
    auto* const head = cars.head;
    NISCarNode* node = head->left;
    if (node == head) return;
    void* const car = carWord;
    do {
        auto* const cell = node->cell;
        void* const held = cell->held;
        bool same;
        if (car != nullptr) {
            same = false;
            if (held != nullptr) {
                const volatile unsigned wanted = static_cast<CarIdentity*>(car)->id;
                same = wanted == static_cast<CarIdentity*>(held)->id;
            }
        } else {
            same = held == nullptr;
        }
        if (same) {
            void* after;
            CodeAt<EraseNode>(0x006fb250u)(&cars, &after, node);
            // A null/null match intentionally reaches this callback as native.
            void* const target = Opaque(car);
            Entry<Flag>(Table(target), 0xc0)(target, 0u);
            if (cell->held != nullptr) cell->held = nullptr;
            memory::FastMem::Global().Free(cell, 8u, nullptr);
            return;
        }
        reinterpret_cast<::nfs::containers::OrderedTreeCursor*>(&node)->Next(
            ::nfs::containers::OrderedTreeNilByte::Byte15);
    } while (node != head);
}

void NISActivity::KeepCar(unsigned key, void* car) {
    unsigned carWord = reinterpret_cast<unsigned>(car);
    KeepCarArguments(key, carWord);
}
void NISActivity::KeepCarArguments(volatile unsigned& key, volatile unsigned& carWord) {
    void* const car = reinterpret_cast<void*>(carWord);
    void* const owner = &activity.activityInterface;
    if (Entry<Accept>(Table(owner), 8)(owner, car) == 0) return;
    Entry<Flag>(Table(car), 0xc0)(car, 1u);
    Entry<Flag>(Table(car), 0x94)(car, 0u);
    // Find writes its result over the physical incoming car cell, not the saved car.
    cars.Find(&carWord, &key);
    auto* const found = reinterpret_cast<NISCarNode*>(carWord);
    if (found != cars.head) {
        auto* const cell = found->cell;
        if (cell != nullptr) {
            if (cell->held != nullptr) cell->held = nullptr;
            memory::FastMem::Global().Free(cell, 8u, nullptr);
        }
    }
    auto* const fresh = static_cast<NISCarCell*>(memory::FastMem::Global().Allocate(8u, nullptr));
    if (fresh != nullptr) {
        fresh->held = car;
        *reinterpret_cast<volatile unsigned*>(&fresh->unknown04) = 0;
    }
    *cars.Index(&key) = fresh;
}

void NISActivity::ResumeCars() {
    void* const playback = this->playback;
    if (playback != nullptr) {
        Entry<Flag>(Table(playback), 0x5c)(playback, 0u);
        void* const again = this->playback;
        const unsigned clock = Global<volatile unsigned>(::nfs::sim::CinematicClockAddress());
        Entry<Flag>(Table(again), 0x58)(again, clock);
    }
    auto* const initialHead = cars.head;
    NISCarNode* node = initialHead->left;
    if (node != initialHead) do {
        auto* const cell = node->cell;
        if (cell != nullptr) {
            void* const car = cell->held;
            if (car != nullptr) {
                Entry<Flag>(Table(car), 0xc0)(car, 1u);
                void* const first = FindIn(cell->held, CodeAddress(0x00445650u));
                if (first != nullptr) Entry<Call>(Table(first), 0x1c)(first);
                void* const second = FindIn(cell->held, CodeAddress(0x00405000u));
                if (second != nullptr) Entry<Call>(Table(second), 0x10)(second);
            }
        }
        reinterpret_cast<::nfs::containers::OrderedTreeCursor*>(&node)->Next(
            ::nfs::containers::OrderedTreeNilByte::Byte15);
    } while (node != cars.head);
}
void NISActivity::LatchReady() {
    void* const face = &firstInterface;
    if (Entry<Ready>(Table(face), 0x38)(face) != 0 && ready == 0) ready = 1;
}
}  // namespace nfs::nis
