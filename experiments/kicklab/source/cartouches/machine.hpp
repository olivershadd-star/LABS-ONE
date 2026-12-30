// SPDX-License-Identifier: AGPL-3.0-or-later
// What each machine of ANKS Labs tells LABS ONE besides its JUCE processor: its
// sounds, and the order of its pages. The processor itself is used as it is.
#pragma once

#include "cartridge_abi.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>
#include <unordered_map>
#include <vector>

namespace cart {

// The source files are UTF-8; juce::String would read plain literals as ASCII.
inline juce::String fr(const char* text) {
    return juce::String::fromUTF8(text);
}
// Capitals that keep their accents, whatever the language of the system.
inline juce::String capitals(const juce::String& text) {
    static const juce::String small = fr("éèêëàâäîïôöùûüç"), large = fr("ÉÈÊËÀÂÄÎÏÔÖÙÛÜÇ");
    juce::String result;
    for (auto at = text.getCharPointer(); !at.isEmpty(); ++at) {
        const auto letter = *at;
        const int index = small.indexOfChar(letter);
        result += index >= 0 ? large[index] : juce::CharacterFunctions::toUpperCase(letter);
    }
    return result;
}
inline juce::StringArray list(std::initializer_list<const char*> items) {
    juce::StringArray result;
    for (const char* item : items)
        result.add(fr(item));
    return result;
}

struct Sound {
    juce::String name, family;
};

// Builds the pages of eight knobs.
class Book {
public:
    explicit Book(juce::AudioProcessor& processor);
    void section(const char* name) { section(fr(name)); }
    void section(const juce::String& name);
    bool page(const char* name, int picture, std::initializer_list<const char*> items) {
        return page(fr(name), picture, list(items));
    }
    void pages(const char* name, int picture, std::initializer_list<const char*> items) {
        pages(fr(name), picture, list(items));
    }
    // Identifiers of the parameters, "" for an empty place. A label after '|'
    // replaces the name of the parameter. Returns false when none exists.
    bool page(const juce::String& name, int picture, const juce::StringArray& identifiers);
    // More than eight identifiers make several pages.
    void pages(const juce::String& name, int picture, const juce::StringArray& identifiers);
    // Marks a parameter as known without showing it.
    void hide(const juce::String& identifier);
    void hideStarting(const juce::String& prefix);
    bool has(const juce::String& identifier) const { return byId.count(identifier) > 0; }
    // Every parameter that no page shows, so that nothing of a machine is lost.
    void rest(const char* name = "Autres");
    const std::vector<LabsPage>& result() const { return all; }
    const juce::StringArray& identifiers() const { return ids; }
    int find(const juce::String& identifier) const;
    static juce::String shorten(const juce::String& name);

private:
    juce::AudioProcessor& processor;
    juce::StringArray ids, names;
    std::unordered_map<juce::String, int> byId;
    std::vector<bool> shown;
    std::vector<LabsPage> all;
    juce::String sectionName;
    int sectionIndex = -1;
};

class Machine {
public:
    virtual ~Machine() = default;
    virtual juce::AudioProcessor& processor() = 0;
    // All of these run on the message thread of the cartridge.
    virtual void started() {}
    virtual int sounds() { return 0; }
    virtual Sound sound(int) { return {}; }
    virtual void load(int) {}
    virtual void write(Book& book) { book.rest(); }
    // A number that changes when `write` would give other pages.
    virtual int layout() { return 0; }
    virtual int bricks() { return 0; }
    virtual Sound brick(int) { return {}; }
    virtual bool place(int /*section*/, int /*brick*/) { return false; }
    virtual bool move(int /*section*/, int /*way*/) { return false; }
    // Better words than those of the parameter, or nothing. Any thread.
    virtual juce::String words(const juce::String& /*identifier*/, float /*value*/) { return {}; }
    // The transport seen by the machine. Some of them start their own sequencer
    // when the host plays.
    virtual bool followsTransport() const { return true; }
    virtual void save(juce::MemoryBlock& data) { processor().getStateInformation(data); }
    virtual void restore(const void* data, int size) { processor().setStateInformation(data, size); }
};

// Given by the file of each machine.
extern const std::vector<LabsProduct> products;
std::unique_ptr<Machine> makeMachine(int product);

template <class Processor> class Owned : public Machine {
public:
    juce::AudioProcessor& processor() override { return real; }

protected:
    Processor real;
};

} // namespace cart
