#include "../src/utilities/PerformanceLogger.h"

#include <catch2/catch_test_macros.hpp>
#include <juce_core/juce_core.h>

SCENARIO("Performance log sessions of several plug-in instances overlap") {
    GIVEN("a session that a first instance has begun") {
        const juce::TemporaryFile firstFile(".json");
        const juce::TemporaryFile secondFile(".json");
        auto &logger = PerformanceLogger::getInstance();
        logger.beginSession("first", firstFile.getFile().getFullPathName().toStdString());
        logger.writeProfile({"beforeSecond", 0, 1, 1});

        WHEN("a second instance begins and ends its session in between") {
            logger.beginSession("second", secondFile.getFile().getFullPathName().toStdString());
            logger.writeProfile({"whileBoth", 1, 2, 2});
            logger.endSession();
            logger.writeProfile({"afterSecond", 2, 3, 1});
            logger.endSession();

            THEN("all profiles are in one complete file") {
                const auto log = firstFile.getFile().loadFileAsString();
                CHECK(log.contains("beforeSecond"));
                CHECK(log.contains("whileBoth"));
                CHECK(log.contains("afterSecond"));
                CHECK(log.endsWith("]}"));
                CHECK_FALSE(secondFile.getFile().exists());
            }
        }
    }
}
