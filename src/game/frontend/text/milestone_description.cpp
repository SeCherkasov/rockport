#include "game/frontend/text/milestone_description.h"
#include "game/frontend/animation/elapsed_time.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
namespace nfs::frontend {
void GameMilestoneWording::Numbers(char* out, double amount, double limit, bool open) {
    const memory::GameFormatArgument values[] = {
        memory::GameFormatArgument::Number(open ? amount : limit),
        memory::GameFormatArgument::Number(limit)};
    memory::GameFormatArguments arguments(values);
    memory::FormatGameString(out, open ? "%$0.0f/%$0.0f" : "%$0.0f",
                             arguments, environment_, timing_);
}
void GameMilestoneWording::Words(char* out, const char* amount, const char* limit, bool open) {
    const memory::GameFormatArgument values[] = {
        memory::GameFormatArgument::Pointer(open ? amount : limit),
        memory::GameFormatArgument::Pointer(limit)};
    memory::GameFormatArguments arguments(values);
    memory::FormatGameString(out, open ? "%s/%s" : "%s", arguments, environment_, timing_);
}
void GameMilestoneWording::Count(char* out, int value) {
    const memory::GameFormatArgument values[] = {memory::GameFormatArgument::Word(unsigned(value))};
    memory::GameFormatArguments arguments(values);
    memory::FormatGameString(out, "%$d", arguments, environment_, timing_);
}
void DescribeMilestone(MilestoneWording& wording, char* out, unsigned name, unsigned amountWord, unsigned limitWord, unsigned open) {
    const unsigned char armed = static_cast<unsigned char>(open);
    float amount = std::bit_cast<float>(amountWord), limit = std::bit_cast<float>(limitWord);
    if (armed && amount > limit) amount = limit;
    if (name != 0x33fa23au && name != 0x5392e4fdu) {
        wording.Numbers(out, amount, limit, armed);
        return;
    }
    math::WithPrecision([&]<class Real>() {
        const auto round = [](math::Calculation x) { return math::RoundCalculation<Real>(x); };
        if (name == 0x5392e4fdu && amount == 0) {
            math::Calculation reading;
            if (wording.Headroom(reading)) {
                const float remaining = math::StoreCalculation32(round(math::Calculation(limit) - reading));
                // 401DC0 returns its second argument unless the first is greater.
                amount = 0.0f > remaining ? 0.0f : remaining;
            }
        }
        int first = math::IntegerConversion::ToInt32(round(round(math::Calculation(amount) * 4000) + 0.5));
        char firstText[16]; FormatElapsedTimeText(first, firstText, 4);
        int second = math::IntegerConversion::ToInt32(round(round(math::Calculation(limit) * 4000) + 0.5));
        char secondText[16]; FormatElapsedTimeText(second, secondText, 4);
        wording.Words(out, firstText, secondText, armed);
    });
}
} // namespace nfs::frontend
