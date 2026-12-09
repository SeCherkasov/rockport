#include "game/frontend/text/keyboard_fitted_text.h"

#include <bit>
#include "game/frontend/widgets/festring.h"
#include "game/frontend/language/text_encoding.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
void MaskWithStars_573060(char*, int, const char*);
void* FindKeyed_585b50(unsigned);
extern "C" unsigned KeyboardFittedMeasureStatus(
    void*, const volatile KeyboardFittedMeasurePacket*, const volatile float*);
}
namespace nfs::str {
short* WidenCopy(short*, const char*);
unsigned WideLength(const unsigned short*);
}

namespace nfs::frontend {
namespace {
unsigned Word(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
volatile unsigned short& Unit(unsigned address) {
    return *reinterpret_cast<volatile unsigned short*>(address);
}
unsigned WideStart(volatile KeyboardFittedTextFrame& frame) {
    return reinterpret_cast<unsigned>(&frame.wide[0]);
}
void RoundWidth(volatile KeyboardFittedTextFrame& frame) {
    // Each walk rounds its actual held integer through precisely one FILD /
    // FSTP32 pair. Repeated measurements reload that actual rounded cell.
    asm volatile("fildl %1\n\tfstps %0" : "=m"(frame.roundedWidth)
                 : "m"(frame.width) : "st", "memory");
}
bool RunIsWider(void* font, unsigned run, unsigned style,
                volatile KeyboardFittedTextFrame& frame,
                volatile KeyboardFittedMeasurePacket& packet) {
    packet.cut = 0;
    packet.limit = 0;
    packet.style = style;
    packet.text = run;
    // ST0 is consumed directly by FCOMP32 inside the boundary, never stored
    // into a C++ long double or a narrowed intermediate.
    return (KeyboardFittedMeasureStatus(font, &packet, &frame.roundedWidth)
            & 0x4100u) == 0;
}
}  // namespace

bool FEKeyboard::PrepareFittedTextBorrowed(
    volatile KeyboardFittedTextFrame& frame, volatile KeyboardFittedPreparation& packet) {
    auto* const fields = static_cast<volatile FEKeyboard*>(this);
    auto* const initial = static_cast<volatile FEString*>(fields->textWidget);
    initial->object.flags = initial->object.flags | 2u;
    const bool masked = fields->textMode == 2u;
    const char* const source = fields->inputText;
    packet.source = Word(source);
    if (masked) {
        packet.capacityOrDestination = 0x40;
        packet.destination = reinterpret_cast<unsigned>(&frame.masked[0]);
        MaskWithStars_573060(reinterpret_cast<char*>(packet.destination),
                            0x40, source);
        FEString* const label = fields->textWidget;
        const char* const format = const_cast<const char*>(&frame.masked[0]);
        packet.publishedFormat = Word(format);
        packet.publishedString = Word(label);
        FEString::Format(label, format);
        return true;
    }

    fields->firstVisibleUnit = 0;
    void* const converter = *reinterpret_cast<void* const volatile*>(NFS_AT(bss_0091CF84));
    auto* const wide = reinterpret_cast<unsigned short*>(WideStart(frame));
    if (converter == nullptr) {
        packet.capacityOrDestination = Word(wide);
        str::WidenCopy(reinterpret_cast<short*>(wide), source);
    } else {
        packet.capacityOrDestination = 0x9c;
        packet.destination = Word(wide);
        language::TextEncoding::Widen(converter, wide, 0x9c,
                                     reinterpret_cast<const unsigned char*>(source));
    }
    return false;
}

void FEKeyboard::FitAndPublishTextBorrowed(
    volatile KeyboardFittedTextFrame& frame, volatile KeyboardFittedMeasurePacket& packet) {
    auto* const fields = static_cast<volatile FEKeyboard*>(this);
    auto* const label = static_cast<volatile FEString*>(fields->textWidget);
    const unsigned fontKey = label->object.field_24;
    packet.cut = fontKey;
    void* const font = FindKeyed_585b50(fontKey);
    const int width = std::bit_cast<int>(label->field_74);
    const unsigned style = label->object.flags;
    unsigned run = WideStart(frame);
    const bool initiallyNonempty = Unit(run) != 0;
    frame.width = width;

    if (initiallyNonempty) {
        RoundWidth(frame);
        for (;;) {
            if (!RunIsWider(font, run, style, frame, packet)) break;
            const unsigned previous = std::bit_cast<unsigned>(fields->firstVisibleUnit);
            run += 8u;
            const unsigned next = previous + 4u;
            const bool nonempty = Unit(run) != 0;
            fields->firstVisibleUnit = std::bit_cast<int>(next);
            if (!nonempty) break;
        }
    }

    // Native signed compares use fresh caret/offset fields after every move.
    for (;;) {
        const int caret = fields->caretOffset;
        const int visible = fields->firstVisibleUnit;
        if (caret >= visible) break;
        const unsigned back = std::bit_cast<unsigned>(fields->firstVisibleUnit) - 4u;
        if ((back & 0x80000000u) != 0) {
            run = WideStart(frame);
            fields->firstVisibleUnit = 0;
        } else {
            run -= 8u;
            fields->firstVisibleUnit = std::bit_cast<int>(back);
        }
    }

    if (Unit(run) != 0) {
        RoundWidth(frame);
        for (;;) {
            if (!RunIsWider(font, run, style, frame, packet)) break;
            const unsigned base = WideStart(frame);
            packet.cut = base;
            const unsigned length = str::WideLength(reinterpret_cast<const unsigned short*>(base));
            Unit(base + length * 2u - 2u) = 0;
            if (Unit(run) == 0) break;
        }
    }

    FEString* const current = fields->textWidget;
    packet.cut = run;
    packet.limit = Word(current);
    FEString::PublishWide(current, reinterpret_cast<const void*>(run));
}
}  // namespace nfs::frontend
