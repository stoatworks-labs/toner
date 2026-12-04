# toner

A photocopier, and a copy of a copy of a copy, as an FFGL **effect** for
Resolume Arena/Avenue. C++/GLSL, CMake MODULE → universal `.bundle` (macOS) +
Windows `.dll`. MIT.

Read `AGENTS.md` before changing the model (`Model.h`, the shaders in
`Shaders.cpp`), the control laws, the defaults or the harness's tolerances.

## Commands (CMake)
- Configure: `cmake -B build -DCMAKE_BUILD_TYPE=Release`
- Fast dev build: add `-DCMAKE_OSX_ARCHITECTURES=arm64`
- Universal (what ships, and what `verify.sh` builds): `cmake -B build-universal -DCMAKE_BUILD_TYPE=Release`
- Build: `cmake --build build --parallel 4`
- Install into Arena: `cmake --install build` — **not run from a session**, it writes
  into `~/Documents/Resolume Arena/Extra Effects`
- Render a frame offline: `./build/totest --out /tmp/f.png --size 1920x1080`
- Set anything by name: `--set "Generations=5" --set "Solid Fill=0.3" --set "Paper=2"`
  (0..1 for sliders, the element index for options, the integer for Generations)
- List parameters, kinds, defaults and ranges: `./build/totest --list`
- The exact GLSL the plugin compiles: `./build/totest --dump-shaders DIR`
- Footage through the real shaders — **`--pipe`**, raw RGBA frames in, raw RGBA frames
  out, with `--size WxH`, `--fps N` (accepted for the fleet's contract; this plugin has
  no clock, so it changes nothing) and an optional `--script` of
  `frame Parameter Name value` cues, linearly interpolated between a name's cues and
  held before the first and after the last — an option index interpolated passes
  through the options between, so key a cut two cues a frame apart. A cue naming no
  parameter exits 2 before any frame; a partial frame at the end of stdin ends the
  stream with exit 0; a failed render or a closed stdout exits 1 (SIGPIPE is
  ignored so a closed stdout is a failed write, not a 141):
  `ffmpeg … -f rawvideo -pix_fmt rgba - | ./build/totest --pipe --size 1920x1080 [--script cues.txt] | ffmpeg …`

## Verify
- Everything: `tools/verify.sh` (fresh universal build + glslc + the 3 offline checks +
  the 8 rendered checks at 320x180 AND 1280x720 + the --pipe contract + the sweep + the
  bundle and oxbow + the Arena presets, ~5 min; ends "all checks passed")
- A ramp copied n times is the tone curve composed n times: `./build/totest --fixedpoint`
- A solid's field against the strip closed form; a 1-px line prints full: `./build/totest --fringe`
- The drum's repeats are one circumference apart: `./build/totest --drum`
- Density down a page follows the depletion-recovery closed form: `./build/totest --starvation`
- A line turns by the sum of the per-generation skews: `./build/totest --skew`
- Grey paper comes out white; a patch lands at T( patch / paper ): `./build/totest --ae`
- The checks can fail: `./build/totest --negative`; one perturbation verbosely:
  `./build/totest --fringe --perturb 1` (bits in `Model.h`)
- The host's GL state (rendered, v0.1.1): `./build/totest --glstate`: a dirty host
  (program, VAO, array buffer, read FBO, clear colour, pixel-store alignment, textures on
  units 0-3, unit 3 active, depth test on; in turn an additive blend, a scissor, both faces
  culled) through InitGL and two frames: every item handed back, the picture the clean
  host's float for float. 8 assertions
- The first constructor (no GL, v0.1.1): `./build/totest --construct`: under 1000 µs and
  no log folder, then the first line logged makes the folder after the build line, under a
  plain folder and a quoted one. It re-runs itself as a hidden `--construct-probe DIR` in a
  child process, so the timed constructor is the process's first (the first is the expensive
  one). 6 assertions
- No GL (what CI runs first): `./build/totest --offline` = `--laws --names`. `--construct`
  is kept out of it on purpose: its timing budget could flake on a shared CI runner;
  verify.sh runs it
- Every rendered check takes `--size WxH`; CI runs them at 320x180 with `--allow-no-gl`
- Shaders through glslc: `tools/check-shaders.sh build/totest`
- No dead controls: `python3 tools/sweep.py` (`--size WxH`, `--jobs N`)
- Render cost: `./build/totest --bench` (Generations 1, 5, 8 at 720p, 1080p, 4K;
  best of three; the GPU is shared, so run it twice)
- What a host sees: `~/Projects/resolume/oxbow/build/oxbow probe build-universal/Toner.bundle`
- The browser demo's shaders are the plugin's, character for character: `python3 demo/tools/check_shaders.py`
  (in verify.sh). The demo's CPU half (`demo/plugin.js`) is a hand port; only a reader checks it.
- Deploy the demo: `cf-run npx wrangler deploy` from the repo root (a push to main also deploys it);
  verify by content: `curl -s 'https://toner-demo.stoatworks-labs.com/?cb=1' | grep -o '<title>[^<]*'`
- The Arena presets are current: verify.sh's "Arena presets" step runs the kit's
  `arena_presets.py build . --check` (kit path overridable with `ARENA_PRESETS_KIT`;
  skipped loudly without the backend checkout)

## Arena presets
- SW Toner (`presets/arena/Video Effects/SW Toner/`) has six, all Arena-only (there is
  no Preset control): Zine, Hollow Solids, Toner Low, Photocopied Photo, Goldenrod Flyer,
  Clean Copy. Ledger `TO01` (`arena_presets_embed(toner_core … TO01)`).
- **`presets/arena.json` is hand-written.** Edit it, then
  `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`
  for `presets/arena/**.xml`, compiled in by `cmake/ArenaPresets.cmake`. Commit both:
  the build only embeds the XML. Choices (Paper) are by option NAME, looked up in
  `presets/arena-schema.json`.
- `keep`: Direction (framing, not a look), Mix, Opacity. The About block is never carried.
- `presets/arena-schema.json` is `arena_presets.py harvest <worktree>` against a
  running Arena; redo it when a control changes. `check` and `shots` need Arena
  restarted on the new build (it reads the preset folder once, at startup).
- `source/ArenaPresets.{h,cpp}` and `cmake/ArenaPresets.cmake` are vendored by the
  kit's `sync.sh`; edit the master. The constructor calls `installBundled`, which
  writes only inside Arena/Avenue, once per process, and never deletes: keep preset
  names stable once shipped.

## Notes
- **The shaders ARE the copier.** Each stage lives once, in GLSL (`Shaders.cpp`); the
  C++ converts sliders to uniforms (`Controls.cpp`), computes the coefficients in
  double (`Toner.cpp`) and runs the eleven passes per generation. The harness restates
  the model from `Model.h`'s description and holds the shaders to it.
- **Nothing carries across frames** and there is no clock (`SetTimeSupported(false)`):
  each generation's skew and the drum's defects are seeded by index. A frame is the
  same picture every time, so there is no resize check to run, and Resolume's repeat
  draws of one frame (preview, output, thumbnails) are byte-identical: no repeat guard.
- **`HostGLState` (`GLState.h`)** is the first object in InitGL and ProcessOpenGL: it
  saves the program, active unit, units 0 and 1, VAO, array buffer, draw and read FBOs,
  viewport, clear colour and blend/depth/cull/scissor, switches those four off for the
  passes, and puts it all back on every return. Every `ffglex::Scoped*` resets its
  binding to 0 rather than restoring it, and `PassBuffer::Clear` leaves the clear colour
  at transparent black. Declare it before any `Scoped*` so it has the last word.
- **Unit 0 is made active first.** `PassBuffer::Ensure`'s scoped texture binding acts
  on whatever unit the host left active (unit 3 in `--glstate`), so `HostGLState`
  selects unit 0 before anything binds; only units 0 and 1 are ever touched.
- **`diag::init` touches no disk.** The constructor still calls it, but it only turns
  logging on: the folder (mkdir(2) one level at a time, never a shell), the file and
  the build line wait for the first line logged, which is InitGL's. A constructor-timing
  check must run in a fresh process, because the first constructor is the expensive one.
- **Every read is `texelFetch` at integer coordinates.** The placement does its own
  bilinear from four fetches, so an identity placement (Zoom 0.5, Skew 0) passes the
  page through exactly — which is what lets the tone-curve checks see the curve alone.
- **The field's scale is half a pixel** (`kGapPx`, `kThicknessPx`) and the kernels are
  33 taps. At a pixel and a half the wide-area field decayed so slowly against the gain
  a 1-px line needs that nothing hollowed until the truncation radius. AGENTS.md.
- **Solid Fill against the window's top decides whether pure black survives** the copy
  loop: the interior of a wide solid develops at `Solid Fill x charge`, so below
  `hi` (0.375 at the default Contrast) every solid hollows into a rim over the
  generations, and above it pure black holds. The default 0.5 holds; 0.3 hollows.
- **Starvation becomes a cut through the loop.** One generation lays a gradient; the
  next generation's S-curve pushes the depleted grey to paper. The default Toner
  Supply (0.85) keeps a black page black; lower it and the page runs out part-way.
- **Positive Skew is anticlockwise as seen**; the inverse map in the place pass is the
  rotation by -theta over the zoom. Generation 1's seeded skew is tiny (-0.001 of the
  maximum), so a one-generation skew check proves nothing; the harness uses 2, 5, 8.
- **Screen Angle's two ends are the same lattice** (a square lattice has a quarter-turn
  symmetry), so the sweep compares 0 with 45 degrees rather than 0 with 180.
- **Parameter names must be unique and 16 characters or under** — hence `Bg
  Suppression` and `Circumference`.
- `SetParamInfo` clamps a STANDARD default into 0..1; `SetParamInfof` reads its default
  out of `params[]`, so fill `params[]` first. Options are mapped by index in
  `Controls.cpp` (an option's range reads back 0..1); Generations is a real
  `FF_TYPE_INTEGER` with `SetParamRange(1, 8)`.
- Override `SetTextParameter` to return FF_SUCCESS for the About block, or no host can
  instantiate the plugin at all.
- `toner_core` is an OBJECT library, not STATIC — the plugin registers itself from a
  file-scope constructor nothing references by name.
- `FFGLScopedFBOBinding.h` is not in the umbrella header; include `<ffglex/FFGLScopedFBOBinding.h>`.
- `FFGLShader::Set` has no array overload: the blur weights, the two kernels and the
  defect table go in with `glUniform1fv`/`glUniform1iv` under the pass's shader binding.
- macOS build must be universal. Verify with `lipo`, never the build log.
- FFGL id is `TO01`, display name `SW Toner`.
- Public at https://github.com/stoatworks-labs/toner, released v0.1.0 (2026-09-24);
  v0.1.1 next (the Arena presets, the quiet constructor, `HostGLState`).

## Not done yet
- **In Resolume on macOS, only driven through REST**: v0.1.1 loaded in Arena 7.29, all
  six presets listed and recalled exactly (`arena_presets.py check`) and drawn as stills
  (`shots`), never checked moving. Everything numeric is measured offline on macOS, plus
  an `oxbow` load. Footage seen only through `--pipe` (Resolume's demo clips, the project
  video), judged by eye.
- On Windows the v0.1.0 DLL ran in Arena 7.27.1 on win-lab (software rendering) through
  the fleet gate: 9/9, all 18 controls moving; the verdict is in AGENTS.md and the README.
  v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none.
- No OpenFX port, no Preset control (the six presets are Arena-only), no audio input.
- `StoatworksAbout.h` and `ATTRIBUTIONS.md` are GENERATED by the backend's sync scripts;
  do not hand-edit them. The user guide is `docs/USER-GUIDE.md`, rendered to the site and
  `docs/USER-GUIDE.pdf` by the website's `build_guides.py`.

## Diagnostics

`source/Diag.{h,cpp}` — log file only, no crash handler (this runs inside Resolume).
The folder and file appear with the first line logged (InitGL's, or inside Resolume the
preset installer's, which can come first), never at load. `logPath()` is empty until then.

    ~/Library/Logs/toner/toner.YYYY-MM-DD.log        (macOS)
    %LOCALAPPDATA%\toner\logs\toner.YYYY-MM-DD.log   (Windows)
