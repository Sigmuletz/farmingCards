# Farming Cards

A card battler with a farming theme and growing crops. It is written in C with
[raylib](https://www.raylib.com/) 6.0 and runs in a web page.

The project is at the starter stage: it shows one sample card that lifts when
you point at it. The card and crop rules are not designed yet.

## Play from Windows with WSL

Inside WSL, install the tools listed under "Build for the web", with the
Emscripten SDK in `~/emsdk`. Then run this once in the repository:

```
./play.sh --shortcut
```

It puts `Farming Cards.bat` on your Windows desktop. Double-click it to build
the latest code and open the game in your browser. Close its window to stop.
If you move the repository, run the command again.

On Linux, or in a WSL terminal, `./play.sh` does the same without the shortcut.

## Build for the web

You need Git, [CMake](https://cmake.org/) 3.25 or newer,
[Ninja](https://ninja-build.org/), Python 3 and the
[Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html).
The build was tested with Emscripten 7.0.5.

1. Activate Emscripten in your terminal, from the `emsdk` folder:
   - Windows Command Prompt: `emsdk_env.bat`
   - Linux or macOS: `source ./emsdk_env.sh`
2. In this repository, build the game. The first build also downloads raylib.

   ```
   cmake --preset web
   cmake --build --preset web
   ```

3. Start a local web server, then open <http://localhost:8000>. Opening
   `index.html` directly from disk does not work.

   ```
   python -m http.server 8000 -d build/web
   ```

To put the game online, upload `index.html`, `index.js` and `index.wasm` from
`build/web` to any static web host.

## Build for desktop

This is handy for debugging. It needs a C compiler instead of Emscripten.

```
cmake --preset desktop
cmake --build --preset desktop
```

## Layout

- `src/main.c`: the game
- `web/shell.html`: the web page around the game
- `play.sh`, `tools/serve.py`: build, serve and open the game
- `CMakeLists.txt`, `CMakePresets.json`: the build setup

raylib function reference: [cheatsheet](https://www.raylib.com/cheatsheet/cheatsheet.html)
