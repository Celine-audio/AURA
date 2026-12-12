<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/icons/logo.svg">
    <img alt="Céline" src="docs/readme/logo-light.svg" width="200">
  </picture>
  <br><br>
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/icons/aura.svg">
    <img alt="AURA" src="docs/readme/aura-light.svg" width="300">
  </picture>
</p>

<p align="center">
  <b>Spectrum-matching equaliser.</b><br>
  Learn a current signal and a reference, and shape one into the other, live or as an impulse response.
</p>

<p align="center">
  <a href="https://github.com/Celine-audio/AURA/releases/latest"><img alt="Latest release" src="https://img.shields.io/github/v/release/Celine-audio/AURA?color=7647c0&label=release"></a>
  <img alt="VST3, AU, CLAP, LV2" src="https://img.shields.io/badge/VST3%20·%20AU%20·%20CLAP%20·%20LV2-37364a">
  <img alt="macOS, Windows, Linux" src="https://img.shields.io/badge/macOS%20·%20Windows%20·%20Linux-37364a">
  <a href="COPYING"><img alt="AGPLv3" src="https://img.shields.io/badge/licence-AGPLv3-37364a"></a>
</p>

<p align="center">
  <a href="https://github.com/Celine-audio/AURA/releases/latest"><b>Download</b></a> ·
  <a href="https://celine-audio.github.io/CelineWebsite/">Website</a>
</p>

<p align="center">
  <img alt="AURA's editor on the EQ Curve tab: the current spectrum in teal, the reference spectrum in red, the derived correction curve in purple, the three stage chevrons underneath (Current, Reference, EQ Curve), and Phase, Amount, Smoothing, L/R Link and Running controls along the bottom." src="docs/screenshots/interface.png" width="900">
</p>

## How it works

<table>
  <tr>
    <td align="center" width="33%">
      <img src="docs/readme/learn.svg" width="40" alt=""><br>
      <b>1 · Learn</b><br>
      <sub>Capture the average spectrum of your track or load an audio file.</sub>
    </td>
    <td align="center" width="33%">
      <img src="docs/readme/reference.svg" width="40" alt=""><br>
      <b>2 · Reference</b><br>
      <sub>Learn a target or a reference file.</sub>
    </td>
    <td align="center" width="33%">
      <img src="docs/readme/match.svg" width="40" alt=""><br>
      <b>3 · Match</b><br>
      <sub>Derive the correction curve and apply it live.</sub>
    </td>
  </tr>
</table>

## Features

<table>
  <tr><td width="48" align="center"><img src="docs/readme/phase.svg" width="24" height="24" alt=""></td><td><b>Linear or minimum phase</b></td><td>Linear phase preserves phase alignment at the cost of latency and pre-ringing, minimum phase runs at zero latency.</td></tr>
  <tr><td width="48" align="center"><img src="docs/readme/band.svg" width="24" height="24" alt=""></td><td><b>Focused band</b></td><td>Drag the <b>Low</b> and <b>High</b> handles directly on the graph (20 Hz to 20 kHz) to confine the match within a band.</td></tr>
  <tr><td width="48" align="center"><img src="docs/readme/running.svg" width="24" height="24" alt=""></td><td><b>Running window</b></td><td>Listen only to the last 1 to 30 seconds and keep the correction updating continuously as audio plays.</td></tr>
  <tr><td width="48" align="center"><img src="docs/readme/link.svg" width="24" height="24" alt=""></td><td><b>Amount, smoothing &amp; L/R link</b></td><td>Scale the match, smooth and blend stereo curves.</td></tr>
  <tr><td width="48" align="center"><img src="docs/readme/preview.svg" width="24" height="24" alt=""></td><td><b>Live preview</b></td><td>Preview the correction curve before applying it.</td></tr>
  <tr><td width="48" align="center"><img src="docs/readme/export.svg" width="24" height="24" alt=""></td><td><b>Export IR</b></td><td>Render the active correction as a mono or stereo 32-bit WAV impulse response (linear or minimum phase) for any convolution loader.</td></tr>
</table>

## Controls

| Control | Does |
|---|---|
| **Phase** | Choose **Minimum** (zero latency) or **Linear** (phase-accurate) |
| **Amount** | Scale or invert the correction, −100 % to +100 % |
| **Smoothing** | Fractional-octave averaging window across the curve |
| **L/R Link** | 100 % applies one averaged curve to both channels, 0 % corrects left and right independently |
| **Running** | Roll each take over the last 1 to 30 s and update the match automatically |
| **Low** / **High** | Drag the vertical handles on the graph to limit the correction band |
| **Output** | Post-EQ trim (−24 dB to +24 dB) |

Double-click any parameter box to reset it, or right-click to type an exact value.

## Install

| | Formats |
|---|---|
| **macOS** 11+ | VST3 · AU · CLAP · LV2 |
| **Windows** | VST3 · CLAP · LV2 |
| **Linux** | VST3 · CLAP · LV2 |

On macOS, open the `.dmg` and drag each format onto the corresponding folder. On Windows, run the
`-Setup.exe` installer. The `.zip` files contain the individual files for installing by hand.

> [!NOTE]
> The builds are not code-signed, so Gatekeeper and SmartScreen will warn on first run.
> On macOS, clear each file you install with:
> ```bash
> xattr -d com.apple.quarantine <file_path>
> ```

<p>
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/logos/VST.png">
    <img alt="VST Compatible. VST is a registered trademark of Steinberg Media Technologies GmbH" src="docs/logos/VST_2.png" height="78">
  </picture>
  &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/logos/AU-onwhite.svg">
    <img alt="Audio Units" src="docs/logos/AU.svg" height="78">
  </picture>
  &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/logos/CLAP-white.png">
    <img alt="CLAP" src="docs/logos/CLAP.svg" height="70">
  </picture>
  &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/logos/lv2_white.svg">
    <img alt="LV2" src="docs/logos/lv2_black.svg" height="52">
  </picture>
</p>

## Build

Needs **CMake 3.25+** and a **C++23** compiler. The submodules are required (JUCE, the
shared interface, the shared CMake modules and the CLAP wrapper):

```bash
git clone --recursive https://github.com/Celine-audio/AURA.git
cmake -B Builds -DCMAKE_BUILD_TYPE=Release
cmake --build Builds
ctest --test-dir Builds --output-on-failure
```

If you cloned without `--recursive`, run `git submodule update --init --recursive`.
Add `-G Ninja` if available. On macOS, `-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"` builds a
universal binary.

Built on [JUCE](https://juce.com) 9, with the build system derived from
[Pamplejuce](https://github.com/sudara/pamplejuce) and CLAP from
[clap-juce-extensions](https://github.com/free-audio/clap-juce-extensions).

## Licence

<img alt="Licensed under the GNU AGPL v3" src="docs/logos/AGPLv3.svg" height="48" align="right">

AURA is free software under the [GNU AGPL v3](COPYING), inherited from JUCE's free licence.
The full notices are in [`LICENSE`](LICENSE) and [`THIRD-PARTY-NOTICES`](THIRD-PARTY-NOTICES),
and in the plugin under **Settings → About**.

Using it costs nothing and obliges nothing. The audio you process and the impulse responses
you export are yours. You may fork and modify it, provided you do so under the AGPLv3.

Provided as-is, without warranty of any kind. AURA aims to perform spectral matching accurately
but makes no guarantee about the musicality or suitability of the curves it derives.

**AI disclosure.** AURA contains no AI. AI assistants were used alongside the authors
during development. AURA remains the authors' work.

<details>
<summary><b>Credits</b></summary>

- Build system derived from [Pamplejuce](https://github.com/sudara/pamplejuce), © 2022 Sudara Williams, MIT
- Icons from [Font Awesome Free](https://fontawesome.com), © Fonticons, Inc., under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)
- Typeface [Inter](https://github.com/rsms/inter), © 2016 The Inter Project Authors, under the SIL OFL 1.1
- Typefaces [Jura](https://github.com/ossobuffo/jura),
  [JetBrains Mono](https://github.com/JetBrains/JetBrainsMono) and
  [Nico Moji](https://fonts.google.com/specimen/Nico+Moji), under the SIL OFL 1.1
- VST® is a registered trademark of Steinberg Media Technologies GmbH

</details>
