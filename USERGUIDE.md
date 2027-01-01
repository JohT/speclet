# Speclet User Guide

**Speclet** is an Audio Spectrum Analyzer Plugin (VST3, AU, LV2 and Standalone) using Fourier- and Wavelet-Transformation. It was written in 2011 for graduation at [Hochschule Mittweida - University of Applied Science](https://www.hs-mittweida.de/en) in Germany.

**Speclet** shows the difference between FFT and Wavelet spectral transformation, their variations and parameters. It might not keep up with other analyzers currently available regarding features, but might help to get an overview of the fourier- and wavelet-transform and how to implement an analyzer with it.

> **Speclet** is for the curious folks getting familiar with spectrum transformation and audio plugin development.

## Installation

### Download

Download the ZIP archive for your system from the **[latest release](https://github.com/JohT/speclet/releases/latest)** (listed under "Assets"), then unzip it.

| System  | File                            | Requirements                                            |
|---------|---------------------------------|---------------------------------------------------------|
| Windows | `Speclet-<version>-Windows.zip` | 64-bit Intel or AMD processor                           |
| macOS   | `Speclet-<version>-MacOS.zip`   | Apple Silicon (M1 or newer), macOS 11 or newer          |
| Linux   | `Speclet-<version>-Linux.zip`   | 64-bit Intel or AMD, glibc 2.39 or newer (Ubuntu 24.04) |

Linux desktop systems usually include the libraries Speclet needs. On a minimal system, install ALSA, FreeType, Fontconfig and X11, for example on Ubuntu:

```shell
sudo apt install libasound2t64 libfreetype6 libfontconfig1 libx11-6
```

### Copy the files

The unzipped folder contains one subfolder per format. You only need the formats you want to use. Copy the whole `.vst3`, `.component` or `.lv2` folder (macOS shows some of them as a single file).

| Format     | Copy                     | Windows                              | macOS                                   | Linux    |
|------------|--------------------------|--------------------------------------|-----------------------------------------|----------|
| VST3       | `VST3/Speclet.vst3`      | `C:\Program Files\Common Files\VST3` | `~/Library/Audio/Plug-Ins/VST3`         | `~/.vst3` |
| Audio Unit | `AU/Speclet.component`   | –                                    | `~/Library/Audio/Plug-Ins/Components`   | –        |
| LV2        | `LV2/Speclet.lv2`        | `%APPDATA%\LV2`                      | `~/Library/Audio/Plug-Ins/LV2`          | `~/.lv2` |
| Standalone | content of `Standalone/` | any folder                           | any folder, e.g. `Applications`         | any folder |

- On macOS, `~/Library` is hidden. In Finder, press `⇧⌘G` and enter the path. To install for all users, use `/Library` instead of `~/Library`.
- Restart your audio host (DAW) afterwards and let it rescan the plug-ins if Speclet doesn't show up.
- More about the folders: [VST3 on Windows](https://helpcenter.steinberg.de/hc/en-us/articles/115000177084-VST-plug-in-locations-on-Windows), [VST3 on macOS](https://helpcenter.steinberg.de/hc/en-us/articles/115000171310-VST-plug-in-locations-on-Mac-OS-X-and-macOS), [Audio Units on macOS](https://support.apple.com/en-al/HT201532).

### Downloads on macOS

Speclet isn't notarized by Apple, so macOS blocks it after you downloaded it with a browser. Allow it only if you downloaded it from the [releases page](https://github.com/JohT/speclet/releases).

#### Standalone app

1. Open `Speclet.app`. macOS reports that it can't verify the app. Close the message and don't move the app to the Trash.
2. Open **System Settings → Privacy & Security** and scroll down to **Security**.
3. Click **Open Anyway** next to the message about Speclet and enter your password. The button is only available for about an hour after step 1.
4. Confirm that you want to open the app, if macOS asks again.

#### Plug-ins

The most reliable way is to remove the quarantine flag in the Terminal after copying. Run the lines for the formats you copied:

```shell
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Speclet.vst3
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/Speclet.component
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/LV2/Speclet.lv2
```

For plug-ins installed in `/Library`, put `sudo` in front. Then restart your audio host.

Without the Terminal: start your audio host so that it tries to load Speclet, click **Open Anyway** in **System Settings → Privacy & Security** as described above, and restart the host.

### Downloads on Windows

Speclet isn't signed, so Windows may show "Windows protected your PC" when you start the Standalone app `Speclet.exe`. Click **More info**, then **Run anyway**.

### First start of the Standalone app

On macOS, allow the access to the microphone if you are asked for it.

The audio input is muted at first to avoid a feedback loop. Click **Settings...** next to the message at the top, select your input device and untick **Mute audio input**. Use headphones, since the input is also played back.

On Linux, start the app in a terminal with `./Speclet` from its folder.

## Transformation Methods

All transformation methods are implemented so that the audio samples are processed in blocks. The block size is a power of two (e.g. 2<sup>12</sup>=4096) for efficient calculation.

The selected window function "rounds the edges" at the beginning and end of each audio block to avoid hard cuts (rectangular window) that would affect the displayed spectrum ("smearing").

### Fast Fourier Transform (FFT)
The (Short-Time) Fast Fourier Transform (FFT) is probably the most used, widely known and  most efficient implemented transform. 

A higher block size leads to a better frequency resolution at the cost of a lower time resolution, since it is not possible to tell where the frequency occurred within the block of samples. It is not possible to use a higher frequency resolution for low frequencies and a higher time resolution for high frequencies. The frequency lines are spread evenly/linear (every x Hz) across the spectrum.

<img src="./doc/image/Speclet-FastFourierTransform-Windowing.png" width="400"><br>

### Fast Wavelet Transform (FWT)
The (dyadic) Fast Wavelet Transform (FWT) uses filters to split the audio spectrum in two halves. Every half is then down-sampled ("fully decimated") by removing ever second sample. The process is repeated for the lower half. 

This leads to a higher frequency resolution for low frequencies (multiple filtered) and a higher time resolution for high frequencies. The logarithmic approach better suit the way audio is perceived. For example is the difference between a 100Hz and a 200Hz tone more apparent than the same difference 10kHz higher between 10100Hz and 10200Hz. The opposite (frequency wise) applies to time resolution. A higher time resolution at higher frequencies is especially advantageous for percussive signals that start with a short high frequency part ("transient") that highly affect how they are perceived.

The wavelet functions are implemented as high pass FIR filters that extract the "detail" of the signal. The scaling function is derived from the wavelet function and is implemented as the matching low pass FIR filter that extract the "scale" of the signal. Higher order filters with more coefficients lead to a higher latency and need more processing power. However, they reduce aliasing effects and lead to "sharper" results. 

The fully decimated, down-sampled wavelet transform makes calculation more efficient.
The drawback is that this leads to aliasing that effects the displayed spectrum. Additionally, the lack of translation-invariance that comes with the fully decimated wavelet transform leads to a deviation in the spectrum for time shifts. An offset of a couple of samples at the input varies the spectrum even when the signal content is the same.

<img src="./doc/image/Speclet-FastWaveletTransform.png" width="400">

### Fast Wavelet Packet Transform (WPT)
The Fast Wavelet Packet Transform does - in comparison to the [FWT](#Fast-Wavelet-Transform-FWT) - also splits up the result of the high pass filter.
This leads to a higher frequency resolution and lower time resolution very similar to the [FFT](#Fast-Fourier-Transform-FFT). The additional filters raise calculation demands and latency. 

#### About swapped frequency bands
When the output of a high pass filter is decimated (taking every second sample to divide the sampling rate) and then further split into two frequency band, the resulting bands need to be swapped. 

Since the spectrum is folded at the Nyquist frequency, a down sampled signal, that mostly contains frequencies above the nyquist frequency (half the sampling rate) will be "folded back" so that the low frequencies appear on the higher half of the frequency band and vice versa. This is why the results of the Fast Wavelet Packet Transform need to be sorted/swapped before they can be displayed.

<img src="./doc/image/Speclet-WaveletPacketTransform.png" width="400">

### Fast Wavelet Packet Best-Basis Transform
Fast Wavelet Packet Best-Basis Transform is a special form of the [WPT](#Fast-Wavelet-Packet-Transform-WPT) that fully utilizes the possible to decide which frequency band should be split further (more frequency details) or not (more time details). The filters are structured in a binary tree shape. Every "leaf" can be divided further on demand. The dyadic [FWT](#Fast-Wavelet-Transform-FWT) is special case of that. 

A cost function is used to decide for each band, if it is worth "the cost" to get further divided. When the spectrum doesn't change much over time, the band will be most likely divided further to get a higher frequency resolution. When the spectral content varies significantly over a short period of time, the band will most likely not be divided to preserve the higher time resolution.

This transformation is able to adapt its frequency- and time resolution dynamically and optimized for the processed signal and shows the capabilities and flexibility of the wavelet transform. This can be best seen at discontinuities of the input signal.

<img src="./doc/image/Speclet-WaveletPacketBestBasisTransform.png" width="400">

## Frequency- and Time-Resolution
The following figure shows how the frequency- and time-resolution looks like for different transformations:
<img src="./doc/image/WaveletResolutionPlane-www.jneurosci.org-content-jneuro-36-12-3399.jpg" width="600"><br>
Reference: 
[Comparison of Matching Pursuit Algorithm with Other Signal Processing Techniques for Computation of the Time-Frequency Power Spectrum of Brain Signals](https://www.jneurosci.org/content/36/12/3399)

A higher frequency resolution will lead to a lower possible time resolution and vice versa.
For more details look for the "Fourier uncertainty principle", e.g. [this article by John D. Cook](https://www.johndcook.com/blog/2021/03/17/fourier-uncertainty-principle).