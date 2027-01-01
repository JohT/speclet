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

TEST_CASE("Plugin instances run side by side", "[instances]") {
    auto gui = juce::ScopedJuceInitialiser_GUI{};
    constexpr int blockSize = 512;
    juce::AudioBuffer<float> buffer(2, blockSize);
    buffer.clear();
    juce::MidiBuffer midiMessages;

    SpecletAudioProcessor keptPlugin;
    keptPlugin.prepareToPlay(44100.0, blockSize);

    // Every round creates and destroys another instance while the first one keeps calculating.
    for (int round = 0; round < 10; ++round) {
        SpecletAudioProcessor otherPlugin;
        otherPlugin.prepareToPlay(44100.0, blockSize);
        for (int block = 0; block < 32; ++block) {
            keptPlugin.processBlock(buffer, midiMessages);
            otherPlugin.processBlock(buffer, midiMessages);
            juce::Thread::sleep(1); // let both DSP threads calculate
        }
        CHECK(&keptPlugin.getTransformationFactory() != &otherPlugin.getTransformationFactory());
    }
}
