#include "../src/dsp/DspThread.h"
#include "../src/dsp/transformations/TransformationFactory.h"
#include "../src/dsp/transformations/TransformationParameters.h"
#include "../src/dsp/windowing/WindowParameters.h"

#include <catch2/catch_test_macros.hpp>

#include <atomic>
#include <cmath>
#include <memory>
#include <thread>
#include <vector>

// M_PI is not part of the C++ standard; use a local constant instead.
namespace {
constexpr double pi = 3.14159265358979323846;
} // namespace

static TransformationRebuildParams makeFftParams(double sampleRate = 44100.0,
                                                  Transformation::ResolutionType resolution = 1024) {
    TransformationRebuildParams params;
    params.transformationType = TransformationParameters::Type::FAST_FOURIER_TRANSFORM;
    params.sampleRate = sampleRate;
    params.resolution = resolution;
    params.windowFunction = WindowParameters::WindowFunction::BLACKMAN_HARRIS;
    return params;
}

SCENARIO("DspThread starts and stops cleanly") {
    GIVEN("a DspThread backed by an empty FIFO") {
        juce::AbstractFifo fifo(1024);
        std::vector<float> buffer(1024, 0.0f);
        TransformationFactory factory;
        DspThread dspThread(fifo, buffer, factory);

        WHEN("the thread is started and then stopped") {
            dspThread.startThread();
            juce::Thread::sleep(50); // wait for thread start
            dspThread.stopThread(3000);

            THEN("the thread is no longer running") {
                REQUIRE(!dspThread.isThreadRunning());
            }
        }
    }
}

SCENARIO("DspThread drains FIFO samples into transformation") {
    GIVEN("a DspThread with a 1024-sample FIFO and an FFT transformation") {
        const int fifoSize = 1024;
        juce::AbstractFifo fifo(fifoSize);
        std::vector<float> buffer(fifoSize, 0.0f);
        TransformationFactory factory;
        DspThread dspThread(fifo, buffer, factory);

        dspThread.requestTransformationRebuild(makeFftParams());
        dspThread.startThread();
        // Note: sleep-based synchronisation is an approximation and may be flaky on slow/busy CI machines.
        // TODO: replace with deterministic synchronisation once DspThread exposes a "transformation ready" signal.
        juce::Thread::sleep(100); // let the thread build the transformation

        WHEN("2048 sine samples are written into the FIFO") {
            const double omega = 2.0 * pi * 440.0 / 44100.0;
            for (int chunk = 0; chunk < 4; ++chunk) {
                int start1, size1, start2, size2;
                fifo.prepareToWrite(fifoSize / 4, start1, size1, start2, size2);
                for (int i = 0; i < size1; ++i) {
                    buffer[static_cast<std::size_t>(start1 + i)] = static_cast<float>(0.1 * std::sin(omega * (chunk * (fifoSize / 4) + i)));
                }
                for (int i = 0; i < size2; ++i) {
                    buffer[static_cast<std::size_t>(start2 + i)] = static_cast<float>(0.1 * std::sin(omega * (chunk * (fifoSize / 4) + size1 + i)));
                }
                fifo.finishedWrite(size1 + size2);
                dspThread.notifyNewData();
            }
            // Note: sleep-based; see TODO at GIVEN block above.
            juce::Thread::sleep(500); // let DSP thread process

            THEN("the FIFO is drained (empty)") {
                REQUIRE(fifo.getNumReady() == 0);
            }
        }

        dspThread.stopThread(3000);
    }
}

SCENARIO("DspThread handles a parameter change rebuild request") {
    GIVEN("a running DspThread") {
        juce::AbstractFifo fifo(1024);
        std::vector<float> buffer(1024, 0.0f);
        TransformationFactory factory;
        DspThread dspThread(fifo, buffer, factory);

        dspThread.requestTransformationRebuild(makeFftParams());
        dspThread.startThread();
        // Note: sleep-based; see TODO in the "DspThread drains FIFO" scenario.
        juce::Thread::sleep(100);

        WHEN("a new transformation type is requested") {
            TransformationRebuildParams newParams = makeFftParams();
            newParams.transformationType = TransformationParameters::Type::FAST_WAVELET_TRANSFORM;
            dspThread.requestTransformationRebuild(newParams);
            juce::Thread::sleep(200); // wait for rebuild

            THEN("the thread does not crash and is still running") {
                REQUIRE(dspThread.isThreadRunning());
            }
        }

        dspThread.stopThread(3000);
    }
}

SCENARIO("DspThread handles rapid parameter changes without crashing") {
    GIVEN("a running DspThread") {
        juce::AbstractFifo fifo(2048);
        std::vector<float> buffer(2048, 0.0f);
        TransformationFactory factory;
        DspThread dspThread(fifo, buffer, factory);

        dspThread.requestTransformationRebuild(makeFftParams());
        dspThread.startThread();
        // Note: sleep-based; see TODO in the "DspThread drains FIFO" scenario.
        juce::Thread::sleep(100);

        WHEN("many rebuild requests are fired in rapid succession") {
            for (int i = 0; i < 20; ++i) {
                auto params = makeFftParams();
                params.windowFunction = static_cast<WindowParameters::WindowFunction>((i % 7) + 1);
                dspThread.requestTransformationRebuild(params);
            }
            juce::Thread::sleep(500); // wait for all rebuilds to settle

            THEN("the thread is still running without crash") {
                REQUIRE(dspThread.isThreadRunning());
            }
        }

        dspThread.stopThread(3000);
    }
}

namespace {
// Stays inside the callback for a while, like a listener that is busy with the result.
struct SlowListener : public TransformationListener {
    juce::WaitableEvent entered;
    std::atomic<bool> finished{false};

    void onTransformationEvent(TransformationResult *result) override {
        juce::ignoreUnused(result);
        entered.signal();
        juce::Thread::sleep(200);
        finished = true;
    }
};
} // namespace

SCENARIO("Unregistering a transformation result listener waits for a running callback") {
    GIVEN("a DSP thread that is delivering results to a listener") {
        SlowListener listener;
        TransformationFactory factory;
        factory.registerForTransformationResults(&listener);
        const auto params = makeFftParams();
        auto *transformation = factory.createTransformation(params.transformationType, params.sampleRate, params.resolution);
        std::thread dspThread([&] {
            for (Transformation::ResolutionType i = 0; i < params.resolution; ++i) {
                transformation->setNextInputSample(0.1);
            }
        });
        const bool callbackEntered = listener.entered.wait(3000);

        WHEN("the listener is unregistered, like the editor does when it is closed") {
            factory.registerForTransformationResults(nullptr);
            const bool finishedOnReturn = listener.finished;
            dspThread.join();

            THEN("the callback has returned, so that the listener can be destroyed") {
                REQUIRE(callbackEntered);
                CHECK(finishedOnReturn);
            }
        }
    }
}

SCENARIO("Transformation factories don't share their transformation") {
    GIVEN("two factories, like two plug-in instances have") {
        TransformationFactory first;
        auto second = std::make_unique<TransformationFactory>();
        const auto params = makeFftParams();
        auto *firstTransformation = first.createTransformation(params.transformationType, params.sampleRate, params.resolution);

        WHEN("the second factory creates a transformation and is destroyed") {
            auto *secondTransformation = second->createTransformation(params.transformationType, params.sampleRate, params.resolution);
            REQUIRE(secondTransformation != firstTransformation);
            second.reset();

            THEN("the first transformation is still usable") {
                for (Transformation::ResolutionType i = 0; i < params.resolution; ++i) {
                    firstTransformation->setNextInputSample(0.1);
                }
                REQUIRE(firstTransformation->isOutputAvailable());
            }
        }
    }
}
