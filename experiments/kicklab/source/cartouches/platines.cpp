// SPDX-License-Identifier: AGPL-3.0-or-later
// Two turntables on the last loop of a track, with the moves of Beat Juggling.
#include "machine.hpp"
#include "Pattern.h"
#include <array>
#include <atomic>

namespace cart {
const std::vector<LabsProduct> products = {{"platines", "Platines", "Rythme", "passe-passe sur la boucle", LABS_EFFECT}};
namespace {
enum Action { Left, Right, Back, Reverse, Scratch, Backspin, Stop, Wind, Roll, Mute, ActionCount };
const juce::StringArray& actionNames() {
    static const auto names = list({"Platine A", "Platine B", "Temps 1", "Envers", "Scratch", "Backspin", "Stop",
                                    "Démarrage", "Roulement", "Silence"});
    return names;
}
constexpr int Steps = 16;
struct Routine {
    const char* name;
    const char* steps; // one letter for each step, in the order of Action
    int division;      // 0 double-croche, 1 croche, 2 noire
};
// A B 1 E S K T D R -
const Routine routines[] = {{"Passe-passe", "AABBAABBAABBABAB", 1},   {"Deux temps", "AAAABBBBAAAABBBB", 1},
                            {"Doublé", "ABABABABABABABAB", 0},        {"Triplé", "AABAABAABAABAABB", 0},
                            {"Retour kick", "AA1AAA1AAA1AA1A1", 1},   {"Scratch de fin", "AAAABBBBAAAASSSS", 1},
                            {"Backspin", "AAAABBBBAAAABBKK", 1},       {"Arrêt net", "AAAAAAAABBBBBBTT", 1},
                            {"À l'envers", "AAAAEEAABBBBEEBB", 1},     {"Roulement", "AAAABBBBAAAARRRR", 1},
                            {"Hachoir", "A-B-A-B-A-B-AABB", 0},        {"Tout à la fois", "ABABSSEEABABKKRR", 1},
                            {"Chuter, repartir", "AAAATTDDBBBBTTDD", 1}, {"Platine A", "AAAAAAAAAAAAAAAA", 1}};
int actionOf(char letter) {
    static const juce::String letters("AB1ESKTDR-");
    return std::max(0, letters.indexOfChar(juce::juce_wchar(letter)));
}

class Turntables : public juce::AudioProcessor {
public:
    Turntables()
        : AudioProcessor(BusesProperties()
                             .withInput("In", juce::AudioChannelSet::stereo())
                             .withOutput("Out", juce::AudioChannelSet::stereo())) {
        add(bars = new juce::AudioParameterChoice({"bars", 1}, "BOUCLE", list({"1 mesure", "2 mesures", "4 mesures"}), 0));
        add(division = new juce::AudioParameterChoice({"division", 1}, "PAS", list({"1/16", "1/8", "1/4"}), 1));
        add(shift = new juce::AudioParameterInt({"shift", 1}, fr("DÉCALAGE B"), 0, 16, 2));
        add(hold = new juce::AudioParameterChoice({"hold", 1}, "TENIR", list({"Non", "Oui"}), 0));
        add(level = new juce::AudioParameterFloat({"right", 1}, "NIVEAU B", 0.f, 1.5f, 1.f));
        add(chance = new juce::AudioParameterFloat({"chance", 1}, "CHANCE", 0.f, 100.f, 100.f));
        add(mix = new juce::AudioParameterFloat({"mix", 1}, fr("MÉLANGE"), 0.f, 100.f, 100.f));
        for (int i = 0; i < Steps; ++i)
            add(steps[size_t(i)] = new juce::AudioParameterChoice({"s" + juce::String(i + 1), 1}, "PAS " + juce::String(i + 1),
                                                                  actionNames(), 0));
        for (int i = 0; i < Steps; ++i)
            add(force[size_t(i)] = new juce::AudioParameterFloat({"f" + juce::String(i + 1), 1}, "FORCE " + juce::String(i + 1),
                                                                 0.f, 100.f, 40.f));
        load(0);
    }
    void add(juce::RangedAudioParameter* parameter) { addParameter(parameter); }
    void load(int index) {
        const auto& routine = routines[size_t(index)];
        *division = routine.division;
        for (int i = 0; i < Steps; ++i)
            *steps[size_t(i)] = actionOf(routine.steps[i]);
    }
    const juce::String getName() const override { return "Platines"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override { return true; }
    void prepareToPlay(double rate, int) override {
        // Four bars at the slowest tempo that LABS ONE can play.
        for (auto& side : records)
            side.setSize(2, int(rate * 16. * 60. / 40.) + 8, false, true);
        filled = {};
        lastBeat = -1.;
    }
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override {
        double tempo = 120., beat = 0.;
        bool playing = false;
        if (auto* head = getPlayHead())
            if (const auto position = head->getPosition()) {
                tempo = juce::jlimit(40., 400., position->getBpm().orFallback(120.));
                beat = position->getPpqPosition().orFallback(0.);
                playing = position->getIsPlaying();
            }
        auto *left = buffer.getWritePointer(0), *right = buffer.getWritePointer(1);
        const int frames = buffer.getNumSamples();
        if (!playing) {
            lastBeat = -1.;
            filled[size_t(recording)] = 0;
            return;
        }
        const double spq = getSampleRate() * 60. / tempo;
        const int loopBeats = 4 << bars->getIndex();
        const int length = std::min(int(std::lround(loopBeats * spq)), records[0].getNumSamples() - 1);
        const double stepBeats = division->getIndex() == 0 ? .25 : division->getIndex() == 1 ? .5 : 1.;
        if (length != loopLength || (lastBeat >= 0. && std::abs(beat - lastBeat) > .05)) {
            // Another tempo, another length or a jump: the records are of no use any more.
            loopLength = length;
            filled = {};
            current = {};
        }
        const float wet = mix->get() * .01f;
        for (int frame = 0; frame < frames; ++frame) {
            const double now = beat + frame / spq;
            const double inLoop = now - std::floor(now / loopBeats) * loopBeats;
            const int at = juce::jlimit(0, length - 1, int(inLoop * spq));
            if (at < writeAt && writeAt - at > length / 2) { // a new loop begins
                if (!hold->getIndex() || !filled[size_t(1 - recording)]) {
                    if (filled[size_t(recording)] >= length - 64)
                        recording = 1 - recording;
                }
                filled[size_t(recording)] = 0;
            }
            writeAt = at;
            auto& side = records[size_t(recording)];
            side.setSample(0, at, left[frame]);
            side.setSample(1, at, right[frame]);
            ++filled[size_t(recording)];
            if (filled[size_t(1 - recording)] < length - 64)
                continue; // nothing recorded yet: the track goes through
            const double place = now / stepBeats;
            const auto step = int64_t(std::floor(place));
            if (step != current.step || !current.valid)
                next(step, stepBeats, inLoop);
            const double inside = now - current.start;
            float l = 0.f, r = 0.f;
            read(current, inside, spq, length, l, r);
            if (fade < FadeFrames) {
                float oldL = 0.f, oldR = 0.f;
                read(previous, now - previous.start, spq, length, oldL, oldR);
                const float in = float(fade++) / FadeFrames;
                l = l * in + oldL * (1.f - in);
                r = r * in + oldR * (1.f - in);
            }
            left[frame] += (l - left[frame]) * wet;
            right[frame] += (r - right[frame]) * wet;
        }
        lastBeat = beat + frames / spq;
    }
    void getStateInformation(juce::MemoryBlock& data) override {
        juce::ValueTree tree("PLATINES");
        for (auto* parameter : getParameters())
            tree.setProperty(static_cast<juce::RangedAudioParameter*>(parameter)->paramID, parameter->getValue(), nullptr);
        juce::MemoryOutputStream stream(data, false);
        tree.writeToStream(stream);
    }
    void setStateInformation(const void* data, int size) override {
        const auto tree = juce::ValueTree::readFromData(data, size_t(size));
        if (!tree.hasType("PLATINES"))
            return;
        for (auto* parameter : getParameters())
            if (const auto id = static_cast<juce::RangedAudioParameter*>(parameter)->paramID; tree.hasProperty(id))
                parameter->setValue(juce::jlimit(0.f, 1.f, float(tree[id])));
    }

private:
    struct Run {
        bool valid = false;
        int64_t step = 0;
        int action = Left, number = 0;
        double start = 0., length = 1., base = 0.; // quarters
        float amount = .4f;
    };
    void next(int64_t step, double stepBeats, double inLoop) {
        const int number = int(((step % Steps) + Steps) % Steps);
        int action = steps[size_t(number)]->getIndex();
        if (action != Left && random.nextFloat() * 100.f > chance->get())
            action = Left;
        const double start = double(step) * stepBeats;
        const bool move = action >= Scratch && action <= Roll;
        if (current.valid && action == current.action && step == current.step + 1 && action != Back &&
            (!move || number)) { // the same gesture goes on
            current.step = step;
            return;
        }
        Run run;
        run.valid = true;
        run.step = step;
        run.action = action;
        run.start = start;
        run.amount = force[size_t(number)]->get() * .01f;
        int count = 1;
        while (number + count < Steps && steps[size_t(number + count)]->getIndex() == action)
            ++count;
        run.length = count * stepBeats;
        // Where the needle is on the record, in quarters.
        const double straight = inLoop;
        switch (action) {
        case Left: run.base = straight; break;
        case Right: run.base = straight - shift->get() * .25; break;
        case Back: run.base = 0.; break;
        case Reverse: run.base = straight; break;
        case Mute: break;
        default: run.base = current.valid ? needle(current, start - current.start) : straight; break;
        }
        previous = current.valid ? current : run;
        fade = current.valid ? 0 : FadeFrames;
        current = run;
    }
    double needle(const Run& run, double inside) const {
        if (run.action == Reverse)
            return run.base - inside;
        if (run.action >= Scratch && run.action <= Roll)
            return run.base + bj::evalMove(moveOf(run.action), run.amount, run.length, inside, .02).u;
        return run.base + inside;
    }
    static bj::Move moveOf(int action) {
        static const bj::Move moves[] = {bj::Move::scratch, bj::Move::backspin, bj::Move::stop, bj::Move::wind, bj::Move::roll};
        return moves[size_t(action - Scratch)];
    }
    void read(const Run& run, double inside, double spq, int length, float& l, float& r) const {
        if (run.action == Mute)
            return;
        double gain = 1.;
        double place = needle(run, inside);
        if (run.action >= Scratch && run.action <= Roll)
            gain = bj::evalMove(moveOf(run.action), run.amount, run.length, inside, .02).gain;
        if (run.action == Right)
            gain *= level->get();
        double position = std::fmod(place * spq, double(length));
        if (position < 0.)
            position += length;
        const int first = std::min(int(position), length - 1), second = first + 1 < length ? first + 1 : 0;
        const float part = float(position - first);
        const auto& record = records[size_t(1 - recording)];
        const auto *a = record.getReadPointer(0), *b = record.getReadPointer(1);
        l = float(gain) * (a[first] + (a[second] - a[first]) * part);
        r = float(gain) * (b[first] + (b[second] - b[first]) * part);
    }
    static constexpr int FadeFrames = 144;
    std::array<juce::AudioBuffer<float>, 2> records;
    std::array<int, 2> filled{};
    int recording = 0, writeAt = 0, loopLength = 0, fade = FadeFrames;
    double lastBeat = -1.;
    Run current, previous;
    juce::Random random{1977};
    juce::AudioParameterChoice *bars, *division, *hold;
    juce::AudioParameterInt* shift;
    juce::AudioParameterFloat *level, *chance, *mix;
    std::array<juce::AudioParameterChoice*, Steps> steps;
    std::array<juce::AudioParameterFloat*, Steps> force;
};

struct Decks : Owned<Turntables> {
    int sounds() override { return int(std::size(routines)); }
    Sound sound(int index) override { return {fr(routines[index].name), "ROUTINES"}; }
    void load(int index) override { real.load(index); }
    void write(Book& book) override {
        book.section("PLATINES");
        book.page("PLATINES", LABS_PICTURE_DELAY,
                  {"bars|BOUCLE", "division|PAS", "shift|DÉCALAGE B", "right|NIVEAU B", "chance|CHANCE", "hold|TENIR",
                   "mix|MÉLANGE"});
        juce::StringArray moves, amounts;
        for (int i = 1; i <= Steps; ++i) {
            moves.add("s" + juce::String(i) + "|PAS " + juce::String(i));
            amounts.add("f" + juce::String(i) + "|FORCE " + juce::String(i));
        }
        book.pages("GESTES", LABS_PICTURE_DELAY, moves);
        book.pages("FORCE DES GESTES", LABS_PICTURE_DELAY, amounts);
        book.rest();
    }
};
} // namespace
std::unique_ptr<Machine> makeMachine(int) {
    return std::make_unique<Decks>();
}
} // namespace cart
