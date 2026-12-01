# Pandora NubNub

Steer a two-headed creature with two thumbs: eat the yellow and green stuff, dodge the red and blue stuff.

**Play it in your browser: <https://sneyers.info/nubnub/>** (drag on the left and right half of the screen, or use
WASD and the arrow keys, or a gamepad).

Originally written in 2013 for the [OpenPandora](https://en.wikipedia.org/wiki/Pandora_(computer)), a Linux handheld,
and designed for its two analog "nubs".

More about the Pandora and these games: [Reopening Pandora’s box](https://sneyers.info/mock/en/pandora/), on my blog.

## What's in here

- [`original/`](original/): the original game as released for the Pandora (C++, SDL 1.2), with the code written by hand by me,
  Jon Sneyers, in 2013. Prebuilt ARM binaries from the original package are left out.
- [`web/`](web/): the web port, which runs the same game code in the browser via Emscripten (WebAssembly) and the
  SDL2 ports. The web port was made in 2026 with the help of [Claude](https://claude.ai), following my instructions on
  how to adapt the controls: each half of a touchscreen becomes a nub.

## Building the web version

Requires [Emscripten](https://emscripten.org/). Then:

```sh
web/build.sh
```

The result is in `web/out/`; serve that folder with any static web server.

## License

- Game code (original and web port): GNU General Public License, version 3 (see [LICENSE](LICENSE)).
- Music: by Jester of Sanity, composed in the early nineties on the Amiga; CC BY-NC-SA.
- Sound effects: public domain.
- The bundled SDL_gfx library has its own license (`web/SDL_gfx-LICENSE`), and the Liberation fonts in `web/fonts/`
  are under the SIL Open Font License (`web/fonts/LICENSE`).

Full credits are in [`original/README`](original/README) and in the game.
