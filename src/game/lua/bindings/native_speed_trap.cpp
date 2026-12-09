#include "game/lua/bindings/native_speed_trap.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
namespace nfs::lua {
namespace {
math::Calculation Scale(unsigned raw, float factor) {
    return math::WithPrecision([&]<class Real> {
        volatile math::Calculation loaded = std::bit_cast<float>(raw);
        return math::RoundCalculation<Real>(loaded * factor);
    });
}
unsigned Word(math::Calculation value) {
    return std::bit_cast<unsigned>(math::StoreCalculation32(value));
}
void StoreRaceResults(void* definition, SpeedTrapArguments& args, unsigned scaled,
                       const SpeedTrapSource& source) {
    void* const ctx = source.context;
    const void* const parameters = source.currentRace(ctx)->parameters;
    for (unsigned i=0; i<source.trapCount(ctx, parameters); ++i) {
        const unsigned key = source.trapKey(ctx, parameters, i);
        if (key == source.collection(ctx, definition)) {
            void* const racer = args.racer;
            race::RacerInfo* const info = source.racerInfo(ctx, source.currentRace(ctx), racer);
            if (!info) continue;
            auto& live = static_cast<volatile race::RacerInfo&>(*info);
            const unsigned filled = live.unk_74;
            if (std::bit_cast<float>(static_cast<unsigned>(live.unk_78[filled])) == 0.0f)
                live.unk_74 = filled + 1u;
            live.unk_78[i] = scaled;
            live.unk_b8[i] = live.position;
        }
    }
}
}
// 60A7B0 through notification/photo publication and the 5DC790 counted grid.
void NotifyScriptSpeedTrap(SpeedTrapArguments& args, const SpeedTrapSource& source) {
    void* const ctx = source.context;
    void* const subject = args.subject;
    const unsigned rawSpeed = args.speed;
    const unsigned handle = source.racerHandle(ctx, args.racer);
    const unsigned collection = subject ? source.collection(ctx, subject) : 0u;
    source.triggerEvent(ctx, collection, handle, rawSpeed);
    source.trackSpeed(ctx, rawSpeed);
    const auto wide = Scale(args.speed, 0.27778f);
    volatile float scaled = math::StoreCalculation32(wide);
    args.speed = Word(wide);
    SpeedTrapState* record = source.firstTrap(ctx);
    void* const definition = args.definition;
    const unsigned wanted = source.collection(ctx, definition);
    for (; record; record = source.nextTrap(ctx, record)) {
        if (static_cast<volatile SpeedTrapState*>(record)->collectionKey == wanted) {
            auto& trap = static_cast<volatile SpeedTrapState&>(*record);
            if ((static_cast<unsigned char>(trap.flags) & 1u) && (trap.flags & 2u)) {
                const unsigned flags = trap.flags;
                trap.flags = static_cast<unsigned short>((flags & 0xfffdu) | 4u);
                trap.triggeredValueBits = args.speed;
                source.refreshBin(ctx, trap.binNumber);
                source.refreshIcons(ctx);
            }
            break;
        }
    }
    SpeedTrapRace* const race = source.currentRace(ctx);
    if (!race) return;
    if (static_cast<volatile SpeedTrapRace*>(race)->phase == 0) {
        const int* const bounty = source.openBounty(ctx, record);
        volatile float reward = bounty ? math::StoreCalculation32(*bounty) : 0.0f;
        source.releaseBounty(ctx);
        const unsigned rewardWord = std::bit_cast<unsigned>(static_cast<float>(reward));
        volatile math::Calculation photo = Scale(rawSpeed, 0.27778f);
        *source.photoReward = rewardWord;
        *source.photoActive = 1;
        *source.photoSpeed = math::StoreCalculation32(photo);
        source.queuePhoto(ctx);
        source.challengeCompleted(ctx);
        return;
    }
    const void* const parameters = race->parameters;
    if (parameters && source.raceType(ctx, parameters) == 5)
        StoreRaceResults(definition, args, std::bit_cast<unsigned>(static_cast<float>(scaled)), source);
    void* const sink = source.messageSink(ctx, args.racer);
    if (!sink) return;
    const unsigned speed = args.speed;
    const bool metric = source.metric(ctx) != 0;
    args.display = Word(Scale(speed, metric ? 3.6f : 2.23699f));
    const char* const unit = source.localize(ctx, metric ? 0x8569a25fu : 0x8569ab44u);
    volatile math::Calculation displayed = std::bit_cast<float>(static_cast<unsigned>(args.display));
    char text[0x40];
    source.format(ctx, text, static_cast<double>(displayed), unit);
    source.post(ctx, sink, text);
}
}
