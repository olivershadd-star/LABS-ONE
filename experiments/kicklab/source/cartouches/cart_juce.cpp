// SPDX-License-Identifier: AGPL-3.0-or-later
// Puts a JUCE processor behind the C interface of the cartridges. There is no
// window: the library has its own message thread, without any display.
#include "machine.hpp"
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cstring>
#include <functional>
#include <mutex>
#include <thread>

#if JUCE_WINDOWS
#define LABS_EXPORT extern "C" __declspec(dllexport)
#else
#define LABS_EXPORT extern "C" __attribute__((visibility("default")))
#endif

namespace cart {
namespace {
void copy(char* out, int capacity, const juce::String& text) {
    if (capacity > 0)
        text.copyToUTF8(out, size_t(capacity));
}

juce::String identifier(juce::AudioProcessorParameter* parameter) {
    if (auto* known = dynamic_cast<juce::HostedAudioProcessorParameter*>(parameter))
        return known->getParameterID();
    return "p" + juce::String(parameter->getParameterIndex());
}

// JUCE wants one thread for its timers and its state. It lives as long as the library is used.
class MessageLoop {
public:
    static MessageLoop& get() {
        static MessageLoop* loop = new MessageLoop;
        return *loop;
    }
    void call(const std::function<void()>& job) {
        start();
        if (std::this_thread::get_id() == thread.get_id()) {
            job();
            return;
        }
        struct Order {
            const std::function<void()>& job;
        } order{job};
        juce::MessageManager::getInstance()->callFunctionOnMessageThread(
            [](void* data) -> void* {
                static_cast<Order*>(data)->job();
                return nullptr;
            },
            &order);
    }
    void finish() {
        std::lock_guard<std::mutex> lock(mutex);
        if (!thread.joinable())
            return;
        juce::MessageManager::getInstance()->stopDispatchLoop();
        thread.join();
        ready = false;
    }

private:
    void start() {
        std::unique_lock<std::mutex> lock(mutex);
        if (thread.joinable())
            return;
        thread = std::thread([this] {
            juce::initialiseJuce_GUI();
            juce::MessageManager::getInstance()->setCurrentThreadAsMessageThread();
            {
                std::lock_guard<std::mutex> inner(readyMutex);
                ready = true;
            }
            started.notify_all();
            juce::MessageManager::getInstance()->runDispatchLoop();
            juce::shutdownJuce_GUI();
        });
        std::unique_lock<std::mutex> inner(readyMutex);
        started.wait(inner, [this] { return ready; });
    }
    std::mutex mutex, readyMutex;
    std::condition_variable started;
    bool ready = false;
    std::thread thread;
};
} // namespace

Book::Book(juce::AudioProcessor& owner) : processor(owner) {
    for (auto* parameter : processor.getParameters()) {
        const auto id = identifier(parameter);
        byId.emplace(id, ids.size());
        ids.add(id);
        names.add(parameter->getName(60));
    }
    shown.resize(size_t(ids.size()));
}
int Book::find(const juce::String& id) const {
    const auto found = byId.find(id);
    return found == byId.end() ? -1 : found->second;
}
void Book::section(const juce::String& name) {
    sectionName = name;
    ++sectionIndex;
}
juce::String Book::shorten(const juce::String& name) {
    auto text = name.trim();
    if (const int colon = text.lastIndexOf(" : "); colon > 0)
        text = text.substring(colon + 3);
    return capitals(text).substring(0, 24);
}
bool Book::page(const juce::String& name, int picture, const juce::StringArray& list) {
    LabsPage page{};
    copy(page.section, sizeof page.section, sectionName);
    copy(page.name, sizeof page.name, name);
    page.sectionIndex = std::max(0, sectionIndex);
    page.picture = picture;
    bool any = false;
    for (int knob = 0; knob < LABS_PAGE_KNOBS; ++knob) {
        page.parameters[knob] = -1;
        if (knob >= list.size() || list[knob].isEmpty())
            continue;
        const auto id = list[knob].upToFirstOccurrenceOf("|", false, false);
        const auto label = list[knob].fromFirstOccurrenceOf("|", false, false);
        const int index = find(id);
        if (index < 0)
            continue;
        any = true;
        shown[size_t(index)] = true;
        page.parameters[knob] = index;
        copy(page.labels[knob], sizeof page.labels[knob], label.isNotEmpty() ? label : shorten(names[index]));
    }
    if (any)
        all.push_back(page);
    return any;
}
void Book::pages(const juce::String& name, int picture, const juce::StringArray& list) {
    juce::StringArray real;
    for (const auto& entry : list)
        if (find(entry.upToFirstOccurrenceOf("|", false, false)) >= 0)
            real.add(entry);
    const int count = (real.size() + LABS_PAGE_KNOBS - 1) / LABS_PAGE_KNOBS;
    for (int index = 0; index < count; ++index) {
        juce::StringArray part;
        for (int knob = 0; knob < LABS_PAGE_KNOBS && index * LABS_PAGE_KNOBS + knob < real.size(); ++knob)
            part.add(real[index * LABS_PAGE_KNOBS + knob]);
        page(count > 1 ? name + " " + juce::String(index + 1) : name, picture, part);
    }
}
void Book::hide(const juce::String& id) {
    if (const int index = find(id); index >= 0)
        shown[size_t(index)] = true;
}
void Book::hideStarting(const juce::String& prefix) {
    for (int index = 0; index < ids.size(); ++index)
        if (ids[index].startsWith(prefix))
            shown[size_t(index)] = true;
}
void Book::rest(const char* name) {
    juce::StringArray left;
    for (int index = 0; index < ids.size(); ++index)
        if (!shown[size_t(index)])
            left.add(ids[index]);
    if (sectionIndex < 0)
        section(name);
    pages(fr(name), LABS_PICTURE_WAVE, left);
}

namespace {
struct Instance : juce::AudioPlayHead {
    std::unique_ptr<Machine> machine;
    juce::AudioProcessor* processor = nullptr;
    juce::OwnedArray<juce::AudioProcessorParameter> none;
    juce::Array<juce::AudioProcessorParameter*> parameters;
    juce::AudioBuffer<float> buffer;
    juce::MidiBuffer midi;
    std::vector<LabsPage> pages;
    int layout = 0, version = 1, block = 256;
    LabsClock clock{120., 0., 0};
    double rate = 48000.;
    int64_t samples = 0;

    juce::Optional<PositionInfo> getPosition() const override {
        PositionInfo info;
        info.setBpm(clock.tempo);
        info.setTimeSignature(TimeSignature{4, 4});
        info.setPpqPosition(clock.quarters);
        info.setPpqPositionOfLastBarStart(std::floor(clock.quarters / 4.) * 4.);
        info.setTimeInSamples(samples);
        info.setTimeInSeconds(double(samples) / rate);
        info.setIsPlaying(clock.playing && machine->followsTransport());
        info.setIsRecording(false);
        info.setIsLooping(false);
        return info;
    }
    void readPages() {
        Book book(*processor);
        machine->write(book);
        pages = book.result();
        layout = machine->layout();
        ++version;
    }
    void refresh() { // on the message thread
        if (machine->layout() != layout)
            readPages();
    }
};
Instance& of(void* self) {
    return *static_cast<Instance*>(self);
}
template <class Result, class Job> Result ask(Result failure, Job job) {
    Result result = failure;
    MessageLoop::get().call([&] {
        try {
            result = job();
        } catch (const std::exception&) {
            result = failure;
        }
    });
    return result;
}

// "15.0000000" is too long for a knob: three figures are enough.
juce::String tidy(juce::String text) {
    const auto number = text.trim();
    if (!number.containsOnly("-+0123456789.") || !number.containsChar('.'))
        return text;
    const double value = number.getDoubleValue(), size = std::abs(value);
    return juce::String(value, size >= 100. ? 0 : size >= 10. ? 1 : 2);
}
int stepsOf(juce::AudioProcessorParameter* parameter) {
    if (parameter->isBoolean())
        return 2;
    if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(parameter)) {
        const auto& range = ranged->getNormalisableRange();
        if (dynamic_cast<juce::AudioParameterChoice*>(ranged) || dynamic_cast<juce::AudioParameterInt*>(ranged) ||
            (range.interval >= 1.f && range.end - range.start <= 256.f && range.skew == 1.f))
            return std::max(2, int(std::lround((range.end - range.start) / std::max(1.f, range.interval))) + 1);
    }
    if (parameter->isDiscrete() && parameter->getNumSteps() <= 512)
        return std::max(2, parameter->getNumSteps());
    return 0;
}

const LabsCartridge table = {
    LABS_CARTRIDGE_ABI,
    [] { return int(products.size()); },
    [](int index) { return index >= 0 && index < int(products.size()) ? &products[size_t(index)] : nullptr; },
    [](int product, double rate, int block) -> void* {
        return ask<void*>(nullptr, [&]() -> void* {
            auto made = std::make_unique<Instance>();
            made->machine = makeMachine(product);
            if (!made->machine)
                return nullptr;
            made->processor = &made->machine->processor();
            auto& processor = *made->processor;
            made->rate = rate;
            made->block = block;
            processor.setPlayHead(made.get());
            processor.enableAllBuses();
            auto layout = processor.getBusesLayout();
            for (auto* buses : {&layout.inputBuses, &layout.outputBuses})
                for (int bus = 0; bus < buses->size(); ++bus)
                    buses->getReference(bus) =
                        bus ? juce::AudioChannelSet::disabled() : juce::AudioChannelSet::stereo();
            processor.setBusesLayout(layout);
            processor.setRateAndBufferSizeDetails(rate, block);
            processor.prepareToPlay(rate, block);
            made->machine->started();
            made->buffer.setSize(std::max({2, processor.getTotalNumInputChannels(),
                                           processor.getTotalNumOutputChannels()}),
                                 block);
            made->midi.ensureSize(8192);
            made->parameters = processor.getParameters();
            made->readPages();
            return made.release();
        });
    },
    [](void* self) {
        MessageLoop::get().call([&] {
            std::unique_ptr<Instance> gone(static_cast<Instance*>(self));
            gone->processor->releaseResources();
            gone->processor->setPlayHead(nullptr);
        });
    },
    [](void* self) { return of(self).parameters.size(); },
    [](void* self, int index, LabsParameter* out) {
        auto& all = of(self).parameters;
        if (index < 0 || index >= all.size())
            return 0;
        auto* parameter = all[index];
        *out = {};
        copy(out->id, sizeof out->id, identifier(parameter));
        copy(out->name, sizeof out->name, parameter->getName(60));
        out->steps = stepsOf(parameter);
        out->initial = parameter->getDefaultValue();
        return 1;
    },
    [](void* self, int index) {
        auto& all = of(self).parameters;
        return index >= 0 && index < all.size() ? all[index]->getValue() : 0.f;
    },
    [](void* self, int index, float value) {
        auto& all = of(self).parameters;
        if (index >= 0 && index < all.size() && std::isfinite(value))
            all[index]->setValueNotifyingHost(juce::jlimit(0.f, 1.f, value));
    },
    [](void* self, int index, float value, char* out, int capacity) {
        auto& all = of(self).parameters;
        juce::String text;
        if (index >= 0 && index < all.size()) {
            text = of(self).machine->words(identifier(all[index]), value);
            if (text.isEmpty()) {
                text = tidy(all[index]->getText(value, 24));
                if (text.equalsIgnoreCase("on"))
                    text = "Oui";
                else if (text.equalsIgnoreCase("off") || text.equalsIgnoreCase("none") || text == "---")
                    text = "Non";
            }
            const auto unit = all[index]->getLabel();
            if (unit.isNotEmpty() && !text.endsWithIgnoreCase(unit))
                text << " " << unit;
        }
        copy(out, capacity, text);
    },
    [](void* self) {
        return ask(0, [&] {
            of(self).refresh();
            return of(self).version;
        });
    },
    [](void* self) { return int(of(self).pages.size()); },
    [](void* self, int index, LabsPage* out) {
        auto& pages = of(self).pages;
        if (index < 0 || index >= int(pages.size()))
            return 0;
        *out = pages[size_t(index)];
        return 1;
    },
    [](void* self) { return ask(0, [&] { return of(self).machine->sounds(); }); },
    [](void* self, int index, LabsSound* out) {
        return ask(0, [&] {
            if (index < 0 || index >= of(self).machine->sounds())
                return 0;
            const auto sound = of(self).machine->sound(index);
            *out = {};
            copy(out->name, sizeof out->name, sound.name);
            copy(out->family, sizeof out->family, sound.family);
            return 1;
        });
    },
    [](void* self, int index) {
        return ask(0, [&] {
            if (index < 0 || index >= of(self).machine->sounds())
                return 0;
            of(self).machine->load(index);
            of(self).refresh();
            return 1;
        });
    },
    [](void* self) { return ask(0, [&] { return of(self).machine->bricks(); }); },
    [](void* self, int index, LabsSound* out) {
        return ask(0, [&] {
            if (index < 0 || index >= of(self).machine->bricks())
                return 0;
            const auto brick = of(self).machine->brick(index);
            *out = {};
            copy(out->name, sizeof out->name, brick.name);
            copy(out->family, sizeof out->family, brick.family);
            return 1;
        });
    },
    [](void* self, int section, int index) {
        return ask(0, [&] {
            const bool done = of(self).machine->place(section, index);
            of(self).refresh();
            return int(done);
        });
    },
    [](void* self, int section, int way) {
        return ask(0, [&] {
            const bool done = of(self).machine->move(section, way);
            of(self).refresh();
            return int(done);
        });
    },
    [](void* self, float* audio, int frames, const LabsNote* notes, int count, const LabsClock* clock) {
        juce::ScopedNoDenormals quick;
        auto& me = of(self);
        frames = std::min(frames, me.block);
        me.clock = *clock;
        me.midi.clear();
        for (int index = 0; index < count; ++index) {
            const auto& note = notes[index];
            const int at = juce::jlimit(0, frames - 1, note.frame);
            if (note.note == -2)
                me.midi.addEvent(juce::MidiMessage::pitchWheel(1, juce::jlimit(0, 16383, note.velocity)), at);
            else if (note.note == -3)
                me.midi.addEvent(juce::MidiMessage::controllerEvent(1, 1, juce::jlimit(0, 127, note.velocity)), at);
            else if (note.note < 0)
                me.midi.addEvent(juce::MidiMessage::allNotesOff(1), at);
            else if (note.velocity > 0)
                me.midi.addEvent(juce::MidiMessage::noteOn(1, std::min(note.note, 127),
                                                           juce::uint8(std::min(note.velocity, 127))),
                                 at);
            else
                me.midi.addEvent(juce::MidiMessage::noteOff(1, std::min(note.note, 127)), at);
        }
        const int channels = me.buffer.getNumChannels();
        juce::AudioBuffer<float> view(me.buffer.getArrayOfWritePointers(), channels, frames);
        for (int channel = 0; channel < channels; ++channel) {
            auto* samples = view.getWritePointer(channel);
            if (channel < 2)
                for (int frame = 0; frame < frames; ++frame)
                    samples[frame] = audio[frame * 2 + channel];
            else
                std::fill_n(samples, frames, 0.f);
        }
        {
            const juce::ScopedTryLock lock(me.processor->getCallbackLock());
            if (lock.isLocked() && !me.processor->isSuspended())
                me.processor->processBlock(view, me.midi);
            else
                view.clear();
        }
        const auto *left = view.getReadPointer(0), *right = view.getReadPointer(1);
        for (int frame = 0; frame < frames; ++frame) {
            audio[frame * 2] = std::isfinite(left[frame]) ? left[frame] : 0.f;
            audio[frame * 2 + 1] = std::isfinite(right[frame]) ? right[frame] : 0.f;
        }
        me.samples += frames;
    },
    [](void* self, char* out, int capacity) {
        return ask(0, [&] {
            juce::MemoryBlock data;
            of(self).machine->save(data);
            if (out && capacity >= int(data.getSize()))
                std::memcpy(out, data.getData(), data.getSize());
            return int(data.getSize());
        });
    },
    [](void* self, const char* data, int size) {
        return ask(0, [&] {
            of(self).machine->restore(data, size);
            of(self).refresh();
            return 1;
        });
    },
    [] { MessageLoop::get().finish(); },
};
} // namespace
} // namespace cart

LABS_EXPORT const LabsCartridge* labs_cartridge(void) {
    return &cart::table;
}
