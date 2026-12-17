# Karate Champ Native

Build Karate Champ for x86-64 Linux from your arcade set. Dual Z80 translation, two-stick input and an extended mat.

**In progress** · Linux x86-64 · ROG Ally / Bazzite

## Getting started

Use your own game files. Keep originals outside this checkout and use a private directory for the build. Start in a Linux terminal.

~~~sh
git clone https://github.com/Cyberbonzo/karate-champ-native.git
cd karate-champ-native
~~~

## Build and play

Install Python 3.10+, GCC with C++20 support, Bash, pkg-config and SDL3 development files. Use the US arcade set `kchamp.zip`. The 30 expected chip names and SHA-1 digests are in [chips.json](chips.json). The versus edition has a different layout.

~~~sh
bash build.sh /path/to/kchamp.zip
bash play.sh --verify
bash play.sh
~~~

The generator checks the chips, builds the instruction tables and assembles the private data. Keep the executable and assets together under `build/`. Set `SDL3_HEADERS` to the directory containing `SDL3/SDL.h` if you have separate headers and the shared library installed.

| Action | Controller | Keyboard |
| --- | --- | --- |
| Left lever | Left stick or D-pad | WASD |
| Right lever | Right stick or A/B/X/RB for down/right/left/up | Arrow keys |
| Start | Menu | Enter |
| Pause | Y or View | P |

Combine levers to perform moves. Normal difficulty and free play are enabled. The 1920 × 1080 presentation extends the mat around the playfield and preserves character proportions. Game logic runs near 59.19 Hz.

## Verification and credits

The 5,000-frame test exercised training, combat and audio on the Ally with zero fallbacks in those frames. Fallback paths remain available. The complete game still needs coverage.

The Z80 decoder and runtime come from [CPS2Recomp](https://github.com/tmcleroy/cps2recomp) by Tommy McLeroy. See the file headers and [GPL-3.0-only](LICENSE). The sound chip implementation is [emu2149](https://github.com/digital-sound-antiques/emu2149) by Mitsutaka Okazaki, with its [MIT notice](sound/emu2149-LICENSE). The [MAME driver](https://github.com/mamedev/mame/blob/master/src/mame/dataeast/kchamp.cpp) by Ernesto Corvi served as a hardware and chip reference.

## Publishing and support

Keep generated programs, extracted assets, saves, logs and images on your machine. Report the revision, build step, controller model and a short description of the problem. Remove personal paths from error messages.

The public tree is restricted by `publish-manifest.json`. Run `python3 audit.py` in a Git checkout to check the staged files and reachable history. A source change requires review and an updated SHA-256 digest in that manifest. Use UTF-8 and LF. The audit runs without game data.

This is an independent project. Game names identify compatible releases. Upstream software and user-supplied data retain their respective terms.
