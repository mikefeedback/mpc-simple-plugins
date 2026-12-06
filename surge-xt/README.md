# Surge XT for MPC Simple

[Surge XT](https://surge-synthesizer.github.io) by the Surge Synth Team, built as a CLAP instrument for the Akai MPC Sample (64-bit ARM Linux) from the unmodified source of release 1.3.4.

**Download:** [surge-xt-1.3.4-2-mpc-simple.zip](https://github.com/mikefeedback/mpc-simple-plugins/releases/tag/surge-xt-1.3.4-2) (build 2: Formula Modulator and wavetable-script patches work). The first build: [surge-xt-1.3.4](https://github.com/mikefeedback/mpc-simple-plugins/releases/tag/surge-xt-1.3.4).

## On the card

```
MPC-Simple/Plugins/
    Surge XT.clap        the instrument (stripped)
    SurgeXTData/         Surge's data: patches, wavetables, tunings (no skins), LICENSE-GPL3.txt
```

MPC Simple lists it under Synthesizer in the instrument browser. Surge's own user files go to `MPC-Simple/Home/Documents/Surge XT` on the card.

## Source

- Surge XT: https://github.com/surge-synthesizer/surge, tag `release_xt_1.3.4`, unmodified.
- Build settings: below. The only files of ours in the build are [`glibc_compat.c`](glibc_compat.c) and the toolchain file [`aarch64-mpc.cmake`](aarch64-mpc.cmake), both in this folder, plus one line added to Surge's LuaJIT build file (below).

## Build

On Ubuntu (WSL works), with the aarch64 cross compiler and the arm64 dev packages for X11, freetype and fontconfig (JUCE's GUI code is linked but never opened on the MPC Sample):

```sh
git clone --branch release_xt_1.3.4 --depth 1 --recurse-submodules --shallow-submodules \
    https://github.com/surge-synthesizer/surge.git
cd surge
# Surge's LuaJIT build file never tells DynASM the byte order (LuaJIT's own Makefile does):
# without -D ENDIAN_LE its 64-bit ARM VM reads every Lua value wrong (build 2 fix).
sed -i 's|^  SET(DASM_FLAGS)$|  SET(DASM_FLAGS)
  LJ_TEST_ARCH_VALUE(LJ_LE 1)
  IF(LJ_LE_1)
    SET(DASM_FLAGS ${DASM_FLAGS} -D ENDIAN_LE)
  ELSE()
    SET(DASM_FLAGS ${DASM_FLAGS} -D ENDIAN_BE)
  ENDIF()|' \n    libs/LuaJitLib/CMakeLists.txt
aarch64-linux-gnu-gcc -O2 -fPIC -c <this folder>/glibc_compat.c -o glibc_compat.o
cmake -B build-arm64 -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE=<this folder>/aarch64-mpc.cmake \
    -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DMINILUA_USE_LIBM=1 \
    -DSURGE_SKIP_STANDALONE=ON -DSURGE_SKIP_VST3=ON -DSURGE_BUILD_FX=OFF \
    -DSURGE_BUILD_TESTRUNNER=OFF -DSURGE_SKIP_WERROR=ON \
    "-DCMAKE_MODULE_LINKER_FLAGS=-static-libstdc++ -static-libgcc $PWD/glibc_compat.o"
ninja -j 8 -C build-arm64 surge-xt_CLAP          # more jobs can run out of memory
aarch64-linux-gnu-strip -o "Surge XT.clap" "build-arm64/src/surge-xt/surge-xt_artefacts/Release/CLAP/Surge XT.clap"
```

- The MPC Sample's system libraries are older than a current build machine's, so the C++ runtime is linked in, and `glibc_compat.o` pins three math functions (`log10f`, `atan2f`, `sqrtf`) to versions the unit has. The result needs only libc, libm and libfreetype, glibc 2.38 or older.
- `SurgeXTData` is Surge's `resources/data` folder without `skins`, plus `LICENSE-GPL3.txt`.
- Build 2's `Surge XT.clap` has MD5 `6d05a3fa8cbfadb4ca12c2cb5bd8383f` (build 1: `0547b812cfdd8fe5d7f845ebd1b44360`).

## License

Surge XT is licensed under the GNU General Public License version 3: [LICENSE](LICENSE).
