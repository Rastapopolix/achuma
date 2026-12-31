<img src="docs/img/logo.svg" width="96" height="96" alt="">

# Achuma

Phrases you grow, for the M-VAVE FM-1. Cross two cacti, hear their seedlings, keep the ones you like.

Part of **[the Tessera family](https://rastapopolix.github.io/)**, free instruments for the M-VAVE FM-1. Not sure which one? [Pick by what you want to do](https://rastapopolix.github.io/#pick).

**State: a first test build.** [Install it](https://rastapopolix.github.io/achuma/install/) on an FM-1 from Chrome or Edge, or play it in the browser. A tap of SAVE
keeps your garden. It follows a MIDI clock (USB or TRS), and each player can play the FM-1, a MIDI channel over
USB, or a monome crow's outputs, Just Friends or W/ (`src/crow.c`; USB HOST in the settings).

- A plant is a phrase. Each rib is a beat, played from the rim in, and each areole on it is a sixteenth.
- A seedling takes whole ribs from its parents, so you can hear both of them in it. Their sounds blend.
- Every plant carries genes you can't hear. They can come back in a later generation.
- It starts from four species: pachanoi, scopulicola, bridgesii and peruvianus. Their tunes are new at every power-on.
- A phrase of your own can be a parent: play it on the keys, stopped or in time, and it grows into a plant.
- Three engines: FM, a flute and a plucked string. A seedling takes one whole from a parent.
- Each player can rest for up to 8 beats each time its phrase ends.
- Eight scenes, who plays what and how, brought in on the bar.

## Play it

[rastapopolix.github.io/achuma](https://rastapopolix.github.io/achuma/), or run `make` and open `web/try.html` in a browser. How it works: the [manual](https://rastapopolix.github.io/achuma/manual/). Everything you see on its screen and hear is `src/achuma.c`
running in the page.

## Build it

```
make        # src/achuma.c to web/try.html and the site in docs/ (clang with wasm-ld, python3; what it makes is not in the repo)
make manual # the manual's screens (docs/img/m-*.png), after a change to the screen (python3 with Pillow)
make test   # the engine: inheritance, levels, no bad numbers (node)
./build.sh  # the FM-1 package (JieLi's toolchain and SDK: see Tessera's BUILDING.md), as GitHub builds it
python3 tests/app_host.py tests/app_test.c build/app_test && build/app_test     # the whole firmware, booted and played on a PC (needs tessera/, which build.sh fetches)
```

`app/app.c` is the FM-1's side: `src/achuma.c` in one unit with Tessera's platform. After adding a function or a variable to `src/`, run `tools/names.py`.

`src/` is portable C11 with no libm, malloc, `double` or 64-bit division, so that the same code can run on the FM-1.

## Credits

By Theo Dainis (Rastapopolix), made with Claude. The firmware stands on [Tessera](https://github.com/Rastapopolix/tessera)'s FM-1 platform, which comes
from Melodee (keremimo) and Felucca (Leo Kuroshita, Hügelton Instruments). No connection with M-VAVE.

GPL-3.0-only: see `LICENSE`.
