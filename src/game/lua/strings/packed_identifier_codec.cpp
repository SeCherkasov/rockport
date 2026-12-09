#include "game/lua/strings/packed_identifier_codec.h"

namespace nfs::lua {
namespace {
unsigned Bits(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }

class IdentifierEncoder {
public:
    IdentifierEncoder(const char* text, unsigned char* volatile& outputCell)
        : input_(Bits(text)), outputCell_(outputCell) {}

    int Run() {
        for (;;) {
            const int character = static_cast<signed char>(
                *reinterpret_cast<const volatile unsigned char*>(input_));
            ++input_;
            if (!AppendCharacter(character)) return 0;
            DrainBytes(character != 0 ? 7u : 0u);
            if (character == 0) return __builtin_bit_cast(int, written_);
        }
    }

private:
    void AppendCode(unsigned code) {
        bits_ |= code << pending_;
        pending_ += 5u;
    }
    bool AppendCharacter(int character) {
        if (character == 0) {
            AppendCode(0);
        } else if (character >= 'a' && character <= 'z') {
            AppendCode(static_cast<unsigned>(character - 'a' + 1));
        } else if (character >= 'A' && character <= 'Z') {
            AppendCode(28);
            AppendCode(static_cast<unsigned>(character - 'A' + 1));
        } else if (character == '_') {
            AppendCode(27);
        } else {
            return false;
        }
        return true;
    }
    void DrainBytes(unsigned keep) {
        if (pending_ <= keep) return;
        unsigned bytes = ((pending_ - keep - 1u) >> 3) + 1u;
        written_ += bytes;
        pending_ -= bytes * 8u;
        do {
            // A store can overlap the incoming cursor word or the input text.
            // Native reloads that word each byte, then writes back held out+1.
            unsigned char* const output = outputCell_;
            if (output != nullptr) {
                *static_cast<volatile unsigned char*>(output) = static_cast<unsigned char>(bits_);
                outputCell_ = reinterpret_cast<unsigned char*>(Bits(output) + 1u);
            }
            // The five-bit reservoir never exceeds seventeen live bits.
            bits_ >>= 8;
        } while (--bytes != 0);
    }

    unsigned input_;
    unsigned char* volatile& outputCell_;
    unsigned bits_ = 0;
    unsigned pending_ = 0;
    unsigned written_ = 0;
};

class IdentifierDecoder {
public:
    IdentifierDecoder(const unsigned char* input, unsigned char* output)
        : begin_(Bits(input)), input_(begin_), output_(Bits(output)) {}

    int Run() {
        for (;;) {
            const unsigned code = ReadCode();
            if (code == 0) {
                Emit(0);
                return __builtin_bit_cast(int, input_ - begin_);
            }
            if (code <= 26) {
                Emit(static_cast<unsigned char>(code + (uppercase_ ? 0x40u : 0x60u)));
                uppercase_ = false;
            } else if (code == 27) {
                Emit('_');
            } else if (code == 28) {
                uppercase_ = true;
            }
            // Underscores and ignored codes29..31 retain the uppercase marker.
        }
    }

private:
    unsigned ReadCode() {
        if (pending_ < 5) {
            const unsigned byte = *reinterpret_cast<const volatile unsigned char*>(input_);
            bits_ |= byte << pending_;
            ++input_;
            pending_ += 8u;
        }
        const unsigned code = bits_ & 31u;
        bits_ >>= 5;
        pending_ -= 5u;
        return code;
    }
    void Emit(unsigned char character) {
        *reinterpret_cast<volatile unsigned char*>(output_) = character;
        ++output_;
    }

    const unsigned begin_;
    unsigned input_;
    unsigned output_;
    unsigned bits_ = 0;
    unsigned pending_ = 0;
    bool uppercase_ = false;
};
}  // namespace

int PackedIdentifierCodec::Encode(const char* text, unsigned char* output) {
    unsigned char* volatile outputCell = output;
    return EncodeIncoming(text, outputCell);
}
int PackedIdentifierCodec::EncodeIncoming(const char* text, unsigned char* volatile& outputCell) {
    IdentifierEncoder encoder(text, outputCell);
    return encoder.Run();
}
int PackedIdentifierCodec::Decode(const unsigned char* input, unsigned char* output) {
    IdentifierDecoder decoder(input, output);
    return decoder.Run();
}
}  // namespace nfs::lua
