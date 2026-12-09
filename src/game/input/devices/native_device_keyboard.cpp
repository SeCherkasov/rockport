#include "game/input/devices/native_device.h"
#include "game/input/library/input_device_vtables.h"
#include "game/input/library/input_library_memory.h"

#include "core/original.h"
#include "game/file/filesystem/platform_services.h"
#include "game/input/controller.h"
#include "game/input/devices/device_manager.h"
#include "game/input/events/device_event_queue.h"
#include "game/input/devices/native_device_formats.h"
#include "platform/input.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {

namespace {
bool KeyBit(int key, unsigned char bit) {
    const short state = ::nfs::platform::input::KeyState(key);
    return (static_cast<unsigned char>(state) & bit) != 0;
}

// The character a pressed key types: `key` is the DirectInput scan code,
// `code` the virtual key it maps to. The keypad's extended keys keep the
// scan code instead; digits and letters type themselves (lowered unless
// Caps Lock is on), a few control keys and the keypad operators have
// their own; Shift gives the US layout's shifted punctuation or flips the
// case, and Num Lock turns the keypad's movement keys into digits.
unsigned CharacterForKey(unsigned key, unsigned code) {
    unsigned typed = 0;
    switch (key) {
    case 0x9c:
        typed = 0xd;
        break;
    case 0xb5:
    case 0xc7:
    case 0xc8:
    case 0xc9:
    case 0xcb:
    case 0xcd:
    case 0xcf:
    case 0xd0:
    case 0xd1:
    case 0xd2:
    case 0xd3:
        code = key;
        break;
    default:
        break;
    }

    switch (code) {
    case 0x6a:
        typed = '*';
        break;
    case 0x6b:
        typed = '+';
        break;
    case 0x6d:
        typed = '-';
        break;
    case 0xb5:
        typed = '/';
        break;
    case 0x8:
    case 0x9:
    case 0xd:
    case 0x1b:
    case 0x20:
        typed = code;
        break;
    default:
        break;
    }
    if ((code >= 'A' && code <= 'Z') || (code >= '0' && code <= '9')) {
        typed = code;
    }

    if (!KeyBit(0x14, 0x1) && typed >= 'A' && typed <= 'Z') {
        typed += 0x20;
    }

    if (KeyBit(0x10, 0x80)) {
        switch (code) {
        case 0x30: typed = ')'; break;
        case 0x31: typed = '!'; break;
        case 0x32: typed = '@'; break;
        case 0x33: typed = '#'; break;
        case 0x34: typed = '$'; break;
        case 0x35: typed = '%'; break;
        case 0x36: typed = '^'; break;
        case 0x37: typed = '&'; break;
        case 0x38: typed = '*'; break;
        case 0x39: typed = '('; break;
        case 0xba: typed = ':'; break;
        case 0xbb: typed = '+'; break;
        case 0xbc: typed = '<'; break;
        case 0xbd: typed = '_'; break;
        case 0xbe: typed = '>'; break;
        case 0xbf: typed = '?'; break;
        case 0xc0: typed = '~'; break;
        case 0xdb: typed = '{'; break;
        case 0xdc: typed = '|'; break;
        case 0xdd: typed = '}'; break;
        case 0xde: typed = '"'; break;
        default:
            if (typed >= 'A' && typed <= 'Z') {
                typed += 0x20;
            } else if (typed >= 'a' && typed <= 'z') {
                typed -= 0x20;
            }
            break;
        }
    } else {
        switch (code) {
        case 0xba: typed = ';'; break;
        case 0xbb: typed = '='; break;
        case 0xbc: typed = ','; break;
        case 0xbd: typed = '-'; break;
        case 0xbe: typed = '.'; break;
        case 0xbf: typed = '/'; break;
        case 0xc0: typed = '`'; break;
        case 0xdb: typed = '['; break;
        case 0xdc: typed = '\\'; break;
        case 0xdd: typed = ']'; break;
        case 0xde: typed = '\''; break;
        default: break;
        }
    }

    if (KeyBit(0x90, 0x1)) {
        switch (code) {
        case 0xc: typed = '5'; break;
        case 0x21: typed = '9'; break;
        case 0x22: typed = '3'; break;
        case 0x23: typed = '1'; break;
        case 0x24: typed = '7'; break;
        case 0x25: typed = '4'; break;
        case 0x26: typed = '8'; break;
        case 0x27: typed = '6'; break;
        case 0x28: typed = '2'; break;
        case 0x2d: typed = '0'; break;
        case 0x2e: typed = '.'; break;
        default: break;
        }
    }
    return typed;
}

}  // namespace

void NativeKeyboard::Initialize(DeviceManager* owner, const void* const& descriptor) {
    const unsigned ownerWord = reinterpret_cast<unsigned>(owner);
    connection.Initialize(1u, ownerWord);
    void* const format = KeyboardFormat();
    const void* const capturedDescriptor =
        static_cast<const void* const volatile&>(descriptor);
    auto* const fields = static_cast<volatile NativeKeyboard*>(this);
    fields->state.vtable = InputDeviceVtableAddress(InputDeviceTable::NativeKeyboard);
    connection.Open(capturedDescriptor, format);
    InputLibraryMemory::Fill(keys, 0, 0x100u);
    connection.Acquire();
    InputLibraryMemory::Fill(keys, 0, 0x100u);
    DeviceManager* const currentOwner = fields->manager;
    currentOwner->state.AddDevice(&state);
}

void NativeKeyboard::Destroy() {
    auto* const fields = static_cast<volatile NativeKeyboard*>(this);
    fields->state.vtable = InputDeviceVtableAddress(InputDeviceTable::NativeKeyboard);
    connection.Release();
    DeviceManager* const owner = fields->manager;
    owner->state.RemoveDevice(&state);
    connection.Destroy();
}

void* NativeKeyboard::Delete(const unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0u) {
        InputLibraryMemory::FreeSized(this, 0x46cu);
    }
    return this;
}

int NFS_THISCALL NativeKeyboard::Poll(NativeKeyboard* keyboard) {
    auto* const fields = static_cast<volatile NativeKeyboard*>(keyboard);
    if (fields->driver == nullptr) {
        return 5;
    }
    alignas(4) unsigned char current[0x100];
    InputLibraryMemory::Fill(current, 0, sizeof current);
    void* const device = fields->driver;
    const int result = platform::input::ReadDeviceState(device, sizeof current, current);
    controller::ProcessDeviceState(sizeof current, current, result == 0);
    if (result != 0) {
        const unsigned table = fields->state.vtable;
        using LostDevice = void NFS_THISCALL(void*);
        auto* const callback = *reinterpret_cast<LostDevice* const volatile*>(table + 8u);
        callback(keyboard);
        return 0;
    }
    DeviceManager* const owner = fields->manager;
    DeviceEventQueue* const queue = static_cast<volatile DeviceManager*>(owner)->state.events;
    if (queue == nullptr) {
        return 0;
    }

    unsigned eventWords[9];
    auto* const event = reinterpret_cast<DeviceEvent*>(eventWords);
    auto* const payload = static_cast<volatile unsigned*>(eventWords);
    event->Initialize();
    InputLibraryMemory::Fill(eventWords, 0, 0x24u);
    payload[1] = reinterpret_cast<unsigned>(keyboard);
    payload[5] = ::nfs::file::CurrentTick();
    const volatile unsigned char* const sample = current;
    for (unsigned key = 0u; key != 0x100u; ++key) {
        if (sample[key] == fields->keys[key]) {
            continue;
        }
        const unsigned value = sample[key];
        fields->keys[key] = static_cast<unsigned char>(value);
        payload[3] = 1u;
        payload[4] = key;
        payload[2] = (~(value >> 7) & 1u) | 2u;
        payload[7] = 0u;
        void* const layout = platform::input::KeyboardLayout(0u);
        const unsigned code = platform::input::MapKeyForLayout(key, 1u, layout) & 0xffu;
        payload[6] = code;
        unsigned modifiers = 0u;
        if (fields->keys[0x2a] != 0u || fields->keys[0x36] != 0u) {
            modifiers = 1u;
        }
        if (fields->keys[0x1d] != 0u || fields->keys[0x9d] != 0u) {
            modifiers |= 2u;
        }
        if (fields->keys[0x38] != 0u || fields->keys[0xb8] != 0u) {
            modifiers |= 4u;
        }
        if ((sample[key] & 0x80u) != 0u) {
            payload[7] = CharacterForKey(key, code);
        }
        payload[8] = modifiers;
        queue->Post(event);
    }
    event->Destroy();
    return 0;
}

unsigned NativeKeyboard::KeyState(unsigned key) {
    const unsigned address = reinterpret_cast<unsigned>(this) + 0x234u + key;
    return *reinterpret_cast<const volatile unsigned char*>(address);
}

}  // namespace nfs::input
