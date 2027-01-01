# Changelog

All notable changes to Speclet are documented in this file.
The downloads of each version are on the [Releases page](https://github.com/JohT/speclet/releases).

## [v1.1.1] - 2027-01-01

Fixes for the Linux downloads and the macOS Standalone app.

### Fixed

- The Standalone app on macOS can ask for access to the microphone, which it needs for its audio input.
- The Linux downloads run again on systems with glibc 2.39 or newer, such as Ubuntu 24.04. v1.1.0 needs glibc 2.43.

### Changed

- Clearer [installation instructions](./USERGUIDE.md#installation), including which file to download and how to allow Speclet to run on macOS and Windows.

**Full Changelog**: [v1.1.0...v1.1.1](https://github.com/JohT/speclet/compare/v1.1.0...v1.1.1)

## [v1.1.0] - 2027-01-01

LV2 support and a fix for crashes with multiple plug-in instances.

### Added

- LV2 plug-in for Linux, macOS and Windows, with the URI `https://github.com/JohT/speclet/plugins/Speclet` ([#149](https://github.com/JohT/speclet/pull/149), closes [#18](https://github.com/JohT/speclet/issues/18)). Thanks to [pollenkun](https://github.com/pollenkun) 😊
- Installation instructions in the [User Guide](./USERGUIDE.md#installation), including the LV2 folders.

### Fixed

- Crash when more than one instance of the plug-in is loaded ([#150](https://github.com/JohT/speclet/pull/150)).
- Use-after-free when the editor is closed while a result is being drawn ([#150](https://github.com/JohT/speclet/pull/150)).
- JUCE assertion when the processor is created, visible in debug builds ([#150](https://github.com/JohT/speclet/pull/150)).
- macOS downloads are now signed ad hoc, so macOS no longer reports them as "damaged". They are still not notarized, see [Downloads on macOS](./USERGUIDE.md#downloads-on-macos) ([#150](https://github.com/JohT/speclet/pull/150)).

### Changed

- Updated [JUCE](https://github.com/juce-framework/JUCE) from 8.0.12 to 9.0.7.
- The only program of the plug-in is now named "Default".

### Development

- ThreadSanitizer is now optional in debug builds (`SPECLET_THREAD_SANITIZER`). A `tsan` CMake preset and a CI job run the unit tests with it.
- CI validates the LV2 bundle, including a [pluginval](https://github.com/Tracktion/pluginval) run.
- CI runs for pull requests, and for pushes to `main` and tags only.
- Updated Catch2 to 3.16.1, CPM.cmake to 0.43.2 and several GitHub Actions.
- Updated the architecture diagram and documentation.

### Contributors

- [pollenkun](https://github.com/pollenkun), the very first external contributor to Speclet, with the LV2 support in [#149](https://github.com/JohT/speclet/pull/149). 🎉

**Full Changelog**: [v1.0.2...v1.1.0](https://github.com/JohT/speclet/compare/v1.0.2...v1.1.0)

## [v1.0.2] - 2026-05-20

Relieve the audio thread.

### Changed

- The spectral analysis runs on a background thread instead of the audio thread ([#120](https://github.com/JohT/speclet/pull/120)).
- Added thread synchronization for UI updates of the spectrum.
- Added version hints to all parameters for Audio Units.
- Added a plug-in icon and a bundle ID.
- Updated JUCE from 6.1.6 to 8.0.12.

### Removed

- macOS downloads for Intel processors. The macOS download is built for Apple Silicon (arm64) only.

### Development

- Documented the architecture ([#121](https://github.com/JohT/speclet/pull/121)).
- Support CMake 4 ([#82](https://github.com/JohT/speclet/pull/82)).
- Manage dependencies with CPM.cmake package lock and keep them up to date with [Renovate](https://github.com/renovatebot/renovate).
- Improved the build and release pipeline, including clang-tidy and plug-in validation on all platforms ([#111](https://github.com/JohT/speclet/pull/111), [#122](https://github.com/JohT/speclet/pull/122)).
- Updated Catch2 to 3.15.0.

**Full Changelog**: [v1.0.1...v1.0.2](https://github.com/JohT/speclet/compare/v1.0.1...v1.0.2)

## [v1.0.1] - 2022-05-18

Linux support, continuous integration and modularized compile options.

### Added

- Linux support ([#11](https://github.com/JohT/speclet/pull/11)).

### Development

- Continuous integration with GitHub Actions ([#11](https://github.com/JohT/speclet/pull/11)).
- Modularized the CMake compiler options and environment ([#11](https://github.com/JohT/speclet/pull/11)).
- Compile everything with position-independent code (`-fPIC`) to fix a linking error ([#11](https://github.com/JohT/speclet/pull/11)).
- Removed the unused, deprecated Visual Leak Detector (VLD) ([#12](https://github.com/JohT/speclet/pull/12)).
- Removed the memory sanitizer, which only works with Clang on Linux ([#12](https://github.com/JohT/speclet/pull/12)).
- Optimized the creation of the ZIP archives ([#13](https://github.com/JohT/speclet/pull/13)).

**Full Changelog**: [v1.0.0...v1.0.1](https://github.com/JohT/speclet/compare/v1.0.0...v1.0.1)

## [v1.0.0] - 2022-05-08

Apple M1, VST3 and AU support ([#1](https://github.com/JohT/speclet/pull/1)).

### Added

- Support for Windows and macOS, including Apple™ M1.
- VST3 and Audio Unit (AU) plug-ins.
- Tooltips.

### Changed

- Controls that don't apply to the selected transformation are hidden.

### Removed

- VST2 support, since VST2 has been [discontinued by Steinberg™](https://forums.steinberg.net/t/can-i-create-vst-2-support-for-host-application-vst-3-license/202012/4) (breaking change).

### Development

- [JUCE 6.1.6](https://github.com/juce-framework/JUCE/releases/tag/6.1.6).
- [CMake](https://cmake.org) as build system.
- [Ninja](https://ninja-build.org) and [Clang](https://clang.llvm.org) to build for macOS, [Visual Studio Build Tools](https://visualstudio.microsoft.com/de/downloads/?q=build+tools) for Windows.
- [Catch2](https://github.com/catchorg/Catch2) for unit tests and [benchmarks](https://github.com/catchorg/Catch2/blob/devel/docs/benchmarks.md).
- New performance log compatible with [Google Chrome tracing](https://www.chromium.org/developers/how-tos/trace-event-profiling-tool).
- [AudioProcessorValueTreeState](https://docs.juce.com/master/classAudioProcessorValueTreeState.html) for parameter management.

## [v0.9.1] - 2022-04-09

Not working yet.

### Changed

- Added a notice to the README that this initial version with the source code from 2011 doesn't work yet.

## [v0.9.0] - 2022-03-31

Initial version with the source code from 2011.

[v1.1.1]: https://github.com/JohT/speclet/releases/tag/v1.1.1
[v1.1.0]: https://github.com/JohT/speclet/releases/tag/v1.1.0
[v1.0.2]: https://github.com/JohT/speclet/releases/tag/v1.0.2
[v1.0.1]: https://github.com/JohT/speclet/releases/tag/v1.0.1
[v1.0.0]: https://github.com/JohT/speclet/releases/tag/v1.0.0
[v0.9.1]: https://github.com/JohT/speclet/releases/tag/v0.9.1
[v0.9.0]: https://github.com/JohT/speclet/releases/tag/v0.9.0
