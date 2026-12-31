#include "../src/SpecletPluginProcessor.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

TEST_CASE("Plugin instance name", "[name]") {
    auto gui = juce::ScopedJuceInitialiser_GUI{};
    SpecletAudioProcessor testPlugin;
    CHECK_THAT(testPlugin.getName().toStdString(), Catch::Matchers::StartsWith("Speclet"));
}

TEST_CASE("Plugin processes a block before being prepared", "[processBlock]") {
    auto gui = juce::ScopedJuceInitialiser_GUI{};
    SpecletAudioProcessor testPlugin;
    juce::AudioBuffer<float> buffer(2, 512);
    buffer.clear();
    buffer.setSample(0, 0, 0.5F);
    juce::MidiBuffer midiMessages;

    testPlugin.processBlock(buffer, midiMessages);

    CHECK(buffer.getSample(0, 0) == 0.5F);
}
