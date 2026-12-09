#include "game/frontend/scripts/fereflist.h"
#include "game/frontend/widgets/feobject.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::math {
bool WithinEpsilon3(const float* first, const float* second);
float* NFS_THISCALL PublishQuaternionProduct(const void* self, float* result,
                                             const float* other);
}

namespace nfs::frontend {
unsigned NFS_STDCALL SizeForKind_5b13d0(unsigned kind);
bool CloseEnoughColor(const int* first, const int* second);

namespace {
template <class T>
struct __attribute__((may_alias)) Cell {
    T value;
};

template <class T>
volatile T& At(void* base, unsigned offset) {
    return reinterpret_cast<volatile Cell<T>*>(
        reinterpret_cast<unsigned>(base) + offset)->value;
}

template <class T>
T Read(const void* base, int offset) {
    T value;
    __builtin_memcpy(&value,
                     reinterpret_cast<const void*>(
                         reinterpret_cast<unsigned>(base) +
                         static_cast<unsigned>(offset)),
                     sizeof value);
    return value;
}

template <class T>
void Write(void* base, int offset, T value) {
    __builtin_memcpy(reinterpret_cast<void*>(
                         reinterpret_cast<unsigned>(base) +
                         static_cast<unsigned>(offset)),
                     &value, sizeof value);
}

// Preserve the native FLD32 point when two values must survive a provider call.
long double LoadFloat(const float* source) {
    long double value;
    __asm__ volatile("flds %1" : "=t"(value) : "m"(*source) : "memory");
    return value;
}

long double SubtractFloat(const float* first, const float* second) {
    long double value;
    __asm__ volatile("flds %1\n\tfsubs %2" : "=t"(value)
                     : "m"(*first), "m"(*second) : "memory");
    return value;
}

unsigned char* TrackSlot(FEObject* object, unsigned kind) {
    const unsigned offset = SizeForKind_5b13d0(kind);
    const unsigned base = static_cast<volatile FEObject*>(object)->trackData;
    return reinterpret_cast<unsigned char*>(base + offset);
}

int TrackSelector(unsigned kind) {
    return *reinterpret_cast<const volatile int*>(
        NFS_AT_INT(rdata_008A2BE8) + kind * 4u);
}
}  // namespace

unsigned FEObject::ApplyCurrentTrackOffsets() {
    auto* const fields = static_cast<volatile FEObject*>(this);
    const auto* const block =
        static_cast<const unsigned char*>(fields->currentScript);
    unsigned char* track =
        reinterpret_cast<const volatile Cell<unsigned char*>*>(block + 0x20)->value;
    unsigned count =
        reinterpret_cast<const volatile Cell<unsigned>*>(block + 0x1c)->value;
    if (count == 0) {
        return 0;
    }

    do {
        Write<unsigned char>(track, 3,
                             static_cast<unsigned char>(
                                 Read<unsigned char>(track, 3) & 0x7f));

        const unsigned char kind = Read<unsigned char>(track, 2);
        if (kind == 3 || kind == 4) {
            unsigned char* const entry =
                reinterpret_cast<unsigned char*>(
                    fields->trackData +
                    static_cast<unsigned>(Read<signed char>(track, 7) * 4));

            unsigned char* target;
            if (Read<unsigned char>(track, 0x2c) != 0) {
                target = static_cast<unsigned char*>(
                    FERefList::ResolveHead(
                        static_cast<FERefList*>(Read<void*>(track, 0x30))));
            } else {
                target = Read<unsigned char*>(track, 0x30);
            }

            if (target != nullptr) {
                const unsigned shape =
                    static_cast<unsigned>(Read<unsigned char>(track, 0)) - 1u;
                if (shape <= 5u) {
                    switch (shape) {
                        case 0:
                            Write<unsigned>(target, 0x10,
                                            Read<unsigned>(entry, 0) -
                                                Read<unsigned>(track, 0x18));
                            break;
                        case 1:
                            Write<float>(target, 0x10,
                                         Read<float>(entry, 0) -
                                             Read<float>(track, 0x18));
                            break;
                        case 2: {
                            const long double first = SubtractFloat(
                                reinterpret_cast<const float*>(entry),
                                reinterpret_cast<const float*>(track + 0x18));
                            const long double second = SubtractFloat(
                                reinterpret_cast<const float*>(entry + 4),
                                reinterpret_cast<const float*>(track + 0x1c));
                            Write<float>(target, 0x10, first);
                            Write<float>(target, 0x14, second);
                            break;
                        }
                        case 3: {
                            const long double first = SubtractFloat(
                                reinterpret_cast<const float*>(entry),
                                reinterpret_cast<const float*>(track + 0x18));
                            const long double second = SubtractFloat(
                                reinterpret_cast<const float*>(entry + 4),
                                reinterpret_cast<const float*>(track + 0x1c));
                            volatile float third = SubtractFloat(
                                reinterpret_cast<const float*>(entry + 8),
                                reinterpret_cast<const float*>(track + 0x20));
                            const unsigned roundedThird =
                                *reinterpret_cast<const volatile NativeWord*>(&third);
                            Write<unsigned>(target, 0x18, roundedThird);
                            Write<float>(target, 0x10, first);
                            Write<float>(target, 0x14, second);
                            break;
                        }
                        case 4: {
                            float turned[4];
                            turned[0] = -LoadFloat(
                                reinterpret_cast<const float*>(track + 0x18));
                            turned[1] = -LoadFloat(
                                reinterpret_cast<const float*>(track + 0x1c));
                            turned[2] = -LoadFloat(
                                reinterpret_cast<const float*>(track + 0x20));
                            Write<unsigned>(turned, 12,
                                            Read<unsigned>(track, 0x24));
                            float made[4];
                            const unsigned char* const answer =
                                static_cast<const unsigned char*>(
                                    ::nfs::CodeAt<void* NFS_THISCALL(
                                        void*, void*, void*)>(0x005ad0f0u)(
                                        entry, made, turned));
                            Write<unsigned>(target, 0x10,
                                            Read<unsigned>(answer, 0));
                            Write<unsigned>(target, 0x14,
                                            Read<unsigned>(answer, 4));
                            Write<unsigned>(target, 0x18,
                                            Read<unsigned>(answer, 8));
                            Write<unsigned>(target, 0x1c,
                                            Read<unsigned>(answer, 0xc));
                            break;
                        }
                        default: {
                            float made[4];
                            const unsigned char* const answer =
                                static_cast<const unsigned char*>(
                                    ::nfs::CodeAt<void* NFS_THISCALL(
                                        void*, void*, void*)>(0x005b2ea0u)(
                                        entry, made, track + 0x18));
                            Write<unsigned>(target, 0x1c,
                                            Read<unsigned>(answer, 0xc));
                            Write<unsigned>(target, 0x18,
                                            Read<unsigned>(answer, 8));
                            Write<unsigned>(target, 0x14,
                                            Read<unsigned>(answer, 4));
                            Write<unsigned>(target, 0x10,
                                            Read<unsigned>(answer, 0));
                            break;
                        }
                    }
                }
            }
        }

        track = reinterpret_cast<unsigned char*>(
            reinterpret_cast<unsigned>(track) + 0x38u);
        --count;
    } while (count != 0);
    return 0;
}

void* FEObject::WriteVector3(unsigned kind, const float* value,
                            unsigned char additive) {
    unsigned valueWord = reinterpret_cast<unsigned>(value);
    return WriteVector3Borrowed(&kind, &valueWord, &additive);
}

void* FEObject::WriteVector3Borrowed(
    const volatile unsigned* kind, volatile NativeWord* valueCell,
    const volatile unsigned char* additive) {
    const float* const value = reinterpret_cast<const float*>(*valueCell);
    auto* const fields = static_cast<volatile FEObject*>(this);
    void* node = fields->scripts;
    while (node != nullptr) {
        const int wanted = TrackSelector(*kind);
        const unsigned count = At<unsigned>(node, 0x1c);
        *valueCell = static_cast<unsigned>(wanted);

        if (count != 0) {
            unsigned char* const base = At<unsigned char*>(node, 0x20);
            unsigned index = 0;
            for (;;) {
                auto* const record = reinterpret_cast<unsigned char*>(
                    reinterpret_cast<unsigned>(base) + index * 0x38u);
                if (static_cast<int>(At<signed char>(record, 7)) ==
                    static_cast<int>(*valueCell)) {
                    if (record != nullptr) {
                        if (*additive != 0) {
                            ::nfs::StoreWord<float>(record, 0x18,
                                value[0] + At<float>(record, 0x18));
                            ::nfs::StoreWord<float>(record, 0x1c,
                                value[1] + At<float>(record, 0x1c));
                            ::nfs::StoreWord<float>(record, 0x20,
                                value[2] + At<float>(record, 0x20));
                        } else {
                            At<unsigned>(record, 0x18) =
                                Read<unsigned>(value, 0);
                            At<unsigned>(record, 0x1c) =
                                Read<unsigned>(value, 4);
                            At<unsigned>(record, 0x20) =
                                Read<unsigned>(value, 8);
                        }
                        At<unsigned char>(record, 0x3) &= 0x7f;
                    }
                    break;
                }
                ++index;
                if (index >= count) {
                    break;
                }
            }
        }

        node = At<void*>(node, 0x4);
    }

    const bool add = *additive != 0;
    unsigned char* const slot = TrackSlot(this, *kind);
    if (add) {
        ::nfs::StoreWord<float>(slot, 0x0, At<float>(slot, 0x0) + value[0]);
        ::nfs::StoreWord<float>(slot, 0x4, value[1] + At<float>(slot, 0x4));
        ::nfs::StoreWord<float>(slot, 0x8, value[2] + At<float>(slot, 0x8));
    } else {
        At<unsigned>(slot, 0x0) = Read<unsigned>(value, 0);
        At<unsigned>(slot, 0x4) = Read<unsigned>(value, 4);
        At<unsigned>(slot, 0x8) = Read<unsigned>(value, 8);
    }
    return slot;
}

void* FEObject::WriteVector2(unsigned kind, const float* value,
                            unsigned char additive) {
    unsigned valueWord = reinterpret_cast<unsigned>(value);
    return WriteVector2Borrowed(&kind, &valueWord, &additive);
}

void* FEObject::WriteVector2Borrowed(
    const volatile unsigned* kind, const volatile NativeWord* valueCell,
    const volatile unsigned char* additive) {
    const float* value = reinterpret_cast<const float*>(*valueCell);
    auto* const fields = static_cast<volatile FEObject*>(this);
    void* node = fields->scripts;
    while (node != nullptr) {
        const int wanted = TrackSelector(*kind);
        const unsigned count = At<unsigned>(node, 0x1c);

        if (count != 0) {
            bool found = false;
            unsigned char* const base = At<unsigned char*>(node, 0x20);
            unsigned index = 0;
            for (;;) {
                auto* const record = reinterpret_cast<unsigned char*>(
                    reinterpret_cast<unsigned>(base) + index * 0x38u);
                if (static_cast<int>(At<signed char>(record, 7)) ==
                    wanted) {
                    if (record != nullptr) {
                        const unsigned char add = *additive;
                        value = reinterpret_cast<const float*>(*valueCell);
                        found = true;
                        if (add != 0) {
                            const long double second = LoadFloat(value + 1);
                            const long double first = LoadFloat(value);
                            ::nfs::StoreWord<float>(record, 0x18,
                                first + At<float>(record, 0x18));
                            ::nfs::StoreWord<float>(record, 0x1c,
                                second + At<float>(record, 0x1c));
                        } else {
                            At<unsigned>(record, 0x18) =
                                Read<unsigned>(value, 0);
                            At<unsigned>(record, 0x1c) =
                                Read<unsigned>(value, 4);
                        }
                        At<unsigned char>(record, 0x3) &= 0x7f;
                    }
                    break;
                }
                ++index;
                if (index >= count) {
                    break;
                }
            }
            if (!found) {
                value = reinterpret_cast<const float*>(*valueCell);
            }
        }

        node = At<void*>(node, 0x4);
    }

    if (*additive != 0) {
        const unsigned selectedKind = *kind;
        const long double first = LoadFloat(value);
        const long double second = LoadFloat(value + 1);
        unsigned char* const slot = TrackSlot(this, selectedKind);
        ::nfs::StoreWord<float>(slot, 0x0, first + At<float>(slot, 0x0));
        ::nfs::StoreWord<float>(slot, 0x4, second + At<float>(slot, 0x4));
        return slot;
    }

    unsigned char* const slot = TrackSlot(this, *kind);
    At<unsigned>(slot, 0x0) = Read<unsigned>(value, 0);
    At<unsigned>(slot, 0x4) = Read<unsigned>(value, 4);
    return slot;
}

void* FEObject::WriteWord4(unsigned kind, const int* value,
                            unsigned char additive) {
    unsigned valueWord = reinterpret_cast<unsigned>(value);
    return WriteWord4Borrowed(&kind, &valueWord, &additive);
}

void* FEObject::WriteWord4Borrowed(
    const volatile unsigned* kind, volatile NativeWord* valueCell,
    const volatile unsigned char* additive) {
    auto* const fields = static_cast<volatile FEObject*>(this);
    void* node = fields->scripts;
    const int* const value = reinterpret_cast<const int*>(*valueCell);
    while (node != nullptr) {
        const int wanted = TrackSelector(*kind);
        const unsigned count = At<unsigned>(node, 0x1c);
        *valueCell = static_cast<unsigned>(wanted);

        if (count != 0) {
            unsigned char* const base = At<unsigned char*>(node, 0x20);
            unsigned index = 0;
            for (;;) {
                auto* const record = reinterpret_cast<unsigned char*>(
                    reinterpret_cast<unsigned>(base) + index * 0x38u);
                if (static_cast<int>(At<signed char>(record, 7)) ==
                    static_cast<int>(*valueCell)) {
                    if (record != nullptr) {
                        if (*additive != 0) {
                            const unsigned third = Read<unsigned>(value, 8);
                            const unsigned currentThird = At<unsigned>(record, 0x20);
                            const unsigned second = At<unsigned>(record, 0x1c);
                            const unsigned first = At<unsigned>(record, 0x18);
                            At<unsigned>(record, 0x20) = currentThird + third;
                            At<unsigned>(record, 0x1c) = second + Read<unsigned>(value, 4);
                            const unsigned sum = first + Read<unsigned>(value, 0);
                            const unsigned fourth = At<unsigned>(record, 0x24);
                            At<unsigned>(record, 0x18) = sum;
                            At<unsigned>(record, 0x24) = fourth + Read<unsigned>(value, 12);
                        } else {
                            At<unsigned>(record, 0x24) = Read<unsigned>(value, 12);
                            At<unsigned>(record, 0x20) = Read<unsigned>(value, 8);
                            At<unsigned>(record, 0x1c) = Read<unsigned>(value, 4);
                            At<unsigned>(record, 0x18) = Read<unsigned>(value, 0);
                        }
                        At<unsigned char>(record, 0x3) &= 0x7f;
                    }
                    break;
                }
                ++index;
                if (index >= count) {
                    break;
                }
            }
        }

        node = At<void*>(node, 0x4);
    }

    const bool add = *additive != 0;
    unsigned char* const slot = TrackSlot(this, *kind);
    if (add) {
        const unsigned third = Read<unsigned>(value, 8);
        const unsigned currentThird = At<unsigned>(slot, 8);
        const unsigned second = At<unsigned>(slot, 4);
        At<unsigned>(slot, 8) = currentThird + third;
        const unsigned addSecond = Read<unsigned>(value, 4);
        const unsigned first = At<unsigned>(slot, 0);
        At<unsigned>(slot, 4) = second + addSecond;
        const unsigned sum = first + Read<unsigned>(value, 0);
        const unsigned fourth = At<unsigned>(slot, 12);
        At<unsigned>(slot, 0) = sum;
        At<unsigned>(slot, 12) = fourth + Read<unsigned>(value, 12);
    } else {
        At<unsigned>(slot, 0xc) = Read<unsigned>(value, 12);
        At<unsigned>(slot, 0x8) = Read<unsigned>(value, 8);
        At<unsigned>(slot, 0x4) = Read<unsigned>(value, 4);
        At<unsigned>(slot, 0x0) = Read<unsigned>(value, 0);
    }
    return slot;
}

template <unsigned Store, unsigned Kind>
void FEObject::PublishVector3(const float* value, unsigned char additive) {
    if (static_cast<int>(static_cast<volatile FEObject*>(this)->kind) < 0x100) {
        PublishVector3Active<Store, Kind>(this, value, additive);
    }
}

void FEObject::PublishQuaternion(const float* value, unsigned char compose) {
    if (static_cast<int>(static_cast<volatile FEObject*>(this)->kind) < 0x100) {
        PublishQuaternionBorrowed(value, &compose);
    }
}

unsigned FEObject::PublishQuaternionBorrowed(
    const float* value, const volatile unsigned char* compose) {
    auto* const fields = static_cast<volatile FEObject*>(this);
    const unsigned flags = fields->flags;
    void* node = fields->scripts;
    fields->flags = flags | 0x400000u;
    while (node != nullptr) {
        const unsigned count = At<unsigned>(node, 0x1c);
        if (count != 0) {
            unsigned char* const base = At<unsigned char*>(node, 0x20);
            unsigned index = 0;
            for (;;) {
                auto* const record = reinterpret_cast<unsigned char*>(
                    reinterpret_cast<unsigned>(base) + index * 0x38u);
                if ((At<unsigned>(record, 0x4) & 0xff000000u) == 0x0a000000u) {
                    if (record != nullptr) {
                        unsigned char* const field = record + 0x18;
                        if (*compose != 0) {
                            float product[4];
                            const float* const answer =
                                math::PublishQuaternionProduct(field, product,
                                                               value);
                            At<unsigned>(field, 0x0) =
                                Read<unsigned>(answer, 0);
                            At<unsigned>(field, 0x4) =
                                Read<unsigned>(answer, 4);
                            At<unsigned>(field, 0x8) =
                                Read<unsigned>(answer, 8);
                            At<unsigned>(field, 0xc) =
                                Read<unsigned>(answer, 12);
                        } else {
                            At<unsigned>(field, 0x0) =
                                Read<unsigned>(value, 0);
                            At<unsigned>(field, 0x4) =
                                Read<unsigned>(value, 4);
                            At<unsigned>(field, 0x8) =
                                Read<unsigned>(value, 8);
                            At<unsigned>(field, 0xc) =
                                Read<unsigned>(value, 12);
                        }
                        At<unsigned char>(record, 0x3) &= 0x7f;
                    }
                    break;
                }
                ++index;
                if (index >= count) {
                    break;
                }
            }
        }
        node = At<void*>(node, 0x4);
    }

    const bool composeFinal = *compose != 0;
    auto* const slot =
        reinterpret_cast<unsigned char*>(fields->trackData + 0x28u);
    if (composeFinal) {
        float product[4];
        const float* const answer =
            math::PublishQuaternionProduct(slot, product, value);
        At<unsigned>(slot, 0x0) = Read<unsigned>(answer, 0);
        At<unsigned>(slot, 0x4) = Read<unsigned>(answer, 4);
        At<unsigned>(slot, 0x8) = Read<unsigned>(answer, 8);
        const unsigned fourth = Read<unsigned>(answer, 12);
        At<unsigned>(slot, 0xc) = fourth;
        return fourth;
    }
    At<unsigned>(slot, 0x0) = Read<unsigned>(value, 0);
    At<unsigned>(slot, 0x4) = Read<unsigned>(value, 4);
    At<unsigned>(slot, 0x8) = Read<unsigned>(value, 8);
    At<unsigned>(slot, 0xc) = Read<unsigned>(value, 12);
    return reinterpret_cast<unsigned>(slot);
}

void FEObject::SetColor(const int* color, unsigned char additive) {
    if (static_cast<int>(static_cast<volatile FEObject*>(this)->kind) < 0x100) {
        WriteColor(color, additive);
    }
}

void* FEObject::WriteColor(const int* color, unsigned char additive) {
    return SetColorActive(this, color, additive);
}

template void FEObject::PublishVector3<0x10, 1>(const float*, unsigned char);
template void FEObject::PublishVector3<0x1c, 2>(const float*, unsigned char);
template void FEObject::PublishVector3<0x38, 4>(const float*, unsigned char);

void* NFS_THISCALL FEObject::WriteVector3Storage(
    FEObject* object, unsigned kind, const float* value, unsigned additive) {
    return object->WriteVector3Borrowed(
        &kind, reinterpret_cast<volatile NativeWord*>(&value),
        reinterpret_cast<const volatile unsigned char*>(&additive));
}

void* NFS_THISCALL FEObject::WriteVector2Storage(
    FEObject* object, unsigned kind, const float* value, unsigned additive) {
    return object->WriteVector2Borrowed(
        &kind, reinterpret_cast<const volatile NativeWord*>(&value),
        reinterpret_cast<const volatile unsigned char*>(&additive));
}

void* NFS_THISCALL FEObject::WriteWord4Storage(
    FEObject* object, unsigned kind, const int* value, unsigned additive) {
    return object->WriteWord4Borrowed(
        &kind, reinterpret_cast<volatile NativeWord*>(&value),
        reinterpret_cast<const volatile unsigned char*>(&additive));
}

template <unsigned Store, unsigned Kind>
unsigned NFS_THISCALL FEObject::PublishVector3Active(
    FEObject* object, const float* value, unsigned additive) {
    const unsigned heldAdditive = *static_cast<const volatile unsigned*>(&additive);
    const float* const heldValue = *static_cast<const float* const volatile*>(&value);
    return object->PublishVector3Values<Store, Kind>(heldValue, heldAdditive);
}

template <unsigned Store, unsigned Kind>
unsigned FEObject::PublishVector3Values(const float* heldValue, unsigned heldAdditive) {
    float zero[3];
    const float* against;
    if (static_cast<unsigned char>(heldAdditive) != 0) {
        zero[0] = 0.0f;
        zero[1] = 0.0f;
        zero[2] = 0.0f;
        against = zero;
    } else {
        against = reinterpret_cast<const float*>(
            static_cast<volatile FEObject*>(this)->trackData + Store);
    }
    if (!math::WithinEpsilon3(heldValue, against)) {
        static_cast<volatile FEObject*>(this)->flags |= 0x400000u;
    }
    return reinterpret_cast<unsigned>(WriteVector3Storage(
        this, Kind, heldValue, heldAdditive));
}

template <unsigned Store, unsigned Kind>
unsigned NFS_THISCALL FEObject::PublishVector3Storage(
    FEObject*, const float*, unsigned) {
    __asm__ volatile(
        "cmpl $0x100, 0x18(%%ecx)\n\t"
        "jge 1f\n\t"
        "jmp %P0\n\t"
        "1: ret $8"
        :: "i"(&PublishVector3Active<Store, Kind>));
    __builtin_unreachable();
}

unsigned NFS_THISCALL FEObject::PublishQuaternionActive(
    FEObject* object, const float* value, unsigned compose) {
    const float* const heldValue = *static_cast<const float* const volatile*>(&value);
    return object->PublishQuaternionBorrowed(
        heldValue, reinterpret_cast<const volatile unsigned char*>(&compose));
}

unsigned NFS_THISCALL FEObject::PublishQuaternionStorage(
    FEObject*, const float*, unsigned) {
    __asm__ volatile(
        "cmpl $0x100, 0x18(%%ecx)\n\t"
        "jge 1f\n\t"
        "jmp %P0\n\t"
        "1: ret $8"
        :: "i"(&PublishQuaternionActive));
    __builtin_unreachable();
}

void* NFS_THISCALL FEObject::SetColorActive(
    FEObject* object, const int* color, unsigned additive) {
    const unsigned heldAdditive = *static_cast<const volatile unsigned*>(&additive);
    const int* const heldColor = *static_cast<const int* const volatile*>(&color);
    return object->SetColorValues(heldColor, heldAdditive);
}

void* FEObject::SetColorValues(const int* heldColor, unsigned heldAdditive) {
    // The forwarding packet retains the whole flags word, although only BL is tested.
    auto* const fields = static_cast<volatile FEObject*>(this);
    bool close;
    if (static_cast<unsigned char>(heldAdditive) != 0) {
        int zero[4];
        zero[3] = 0;
        zero[2] = 0;
        zero[1] = 0;
        zero[0] = 0;
        close = CloseEnoughColor(heldColor, zero);
    } else {
        close = CloseEnoughColor(heldColor, reinterpret_cast<const int*>(fields->trackData));
    }
    if (!close) {
        fields->flags |= 0x400000u;
    }
    return WriteWord4Storage(this, 0, heldColor, heldAdditive);
}

void* NFS_THISCALL FEObject::SetColorStorage(FEObject*, const int*, unsigned) {
    __asm__ volatile(
        "cmpl $0x100, 0x18(%%ecx)\n\t"
        "jge 1f\n\t"
        "jmp %P0\n\t"
        "1: ret $8"
        :: "i"(&SetColorActive));
    __builtin_unreachable();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b7de0, nfs::frontend::FEObject::WriteVector3Storage);
NFS_DIAGNOSTIC_CODE(0x005b7de0, nfs::frontend::FEObject::WriteVector3Storage);
NFS_BIND_CODE(0x005b7ee0, nfs::frontend::FEObject::WriteVector2Storage);
NFS_DIAGNOSTIC_CODE(0x005b7ee0, nfs::frontend::FEObject::WriteVector2Storage);
NFS_BIND_CODE(0x005b7fe0, nfs::frontend::FEObject::WriteWord4Storage);
NFS_DIAGNOSTIC_CODE(0x005b7fe0, nfs::frontend::FEObject::WriteWord4Storage);
NFS_BIND_CODE(0x005b8120, nfs::frontend::FEObject::PublishVector3Storage<0x10, 1>);
NFS_DIAGNOSTIC_CODE(0x005b8120, nfs::frontend::FEObject::PublishVector3Storage<0x10, 1>);
NFS_BIND_CODE(0x005b8190, nfs::frontend::FEObject::PublishVector3Storage<0x1c, 2>);
NFS_DIAGNOSTIC_CODE(0x005b8190, nfs::frontend::FEObject::PublishVector3Storage<0x1c, 2>);
NFS_BIND_CODE(0x005b8320, nfs::frontend::FEObject::PublishVector3Storage<0x38, 4>);
NFS_DIAGNOSTIC_CODE(0x005b8320, nfs::frontend::FEObject::PublishVector3Storage<0x38, 4>);
NFS_BIND_CODE(0x005b8200, nfs::frontend::FEObject::PublishQuaternionStorage);
NFS_DIAGNOSTIC_CODE(0x005b8200, nfs::frontend::FEObject::PublishQuaternionStorage);
NFS_BIND_CODE(0x005b8390, nfs::frontend::FEObject::SetColorStorage);
NFS_DIAGNOSTIC_CODE(0x005b8390, nfs::frontend::FEObject::SetColorStorage);
