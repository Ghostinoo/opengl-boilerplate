# Contributing

Thanks for taking a look at the project. This is a small, evolving boilerplate
and helper library for drawing automation and robotics simulations with
OpenGL, and it is still pre-1.0: there is plenty of room to improve the code,
docs and examples.

Contributions of all sizes are welcome — bug reports, documentation fixes,
examples, small focused improvements and well-scoped features. The project is
maintained on a best-effort basis; clear, focused pull requests are the easiest
to review and merge.

## Ways to help

- **Report a bug.** Open an issue with your OS, GPU/driver, OpenGL/GLFW
  versions, what you ran, what you expected and what happened instead. If the
  problem happens during rendering, a screenshot or the output of a debug build
  (`make debug`, which enables the GL debug callback) is very helpful.
- **Improve docs or examples.** Fix outdated or unclear explanations, add a
  missing error case, or make an example easier to follow. These changes are
  especially useful while the API is still moving.
- **Fix or improve the library.** Small bug fixes, build hygiene, validation,
  documentation in headers and code quality improvements are good candidates.
- **Propose a feature.** For large changes, public API additions or breaking
  cleanups, open an issue to discuss the use case and shape first. This avoids
  spending time on a design that does not fit the project's direction. Since
  the project is pre-1.0, breaking changes are possible, but they should be
  deliberate and announced.

If you are not sure where to start, open an issue and ask.

## Getting set up

Read the [Requirements](README.md#requirements) section first. In short you
need a C++20 compiler (g++ by default), GNU Make, GLFW 3 development files and
an OpenGL 4.6 capable GPU/driver. GLAD is vendored in `extlib/`.

```bash
git clone https://github.com/Ghostinoo/opengl-boilerplate.git
cd opengl-boilerplate

make                  # builds bin/app
make examples         # builds bin/examples/simple and bin/examples/advanced
./bin/examples/simple
./bin/examples/advanced
```

Run binaries from the repository root: shaders and example assets are loaded
by relative path. `make debug` builds with a debug GL context and GL debug
output; `make release` builds with `-DNDEBUG` and no debug output. Run
`make clean` between configuration changes.

Some environments (for example headless sandboxes or CI containers) cannot
create an OpenGL 4.6 context. Building and CPU-side checks still work there;
say clearly in your pull request what you could and could not run.

Optional: `glslangValidator` (from the GLSL reference compiler) validates
shaders without a GPU. `make flags` generates `compile_flags.txt` for clangd.

## Workflow

1. **Fork and branch.** Fork the repository (or, if you have write access, use
   a short-lived branch), then create a branch from `main`:
   `feat/<topic>`, `fix/<topic>` or `chore/<topic>` in lowercase kebab-case
   (for example `fix/vao-move`, `docs/contributing`, `feat/textured-plane`).
   Do not work directly on `main`.
2. **Keep the change focused.** One logical change per pull request is easiest
   to review. Separate refactoring/formatting from behaviour changes unless
   the change *is* the refactor. Do not reformat unrelated code.
3. **Follow the conventions.** Read
   [docs/conventions.md](docs/conventions.md); the important rules are
   summarized [below](#conventions-at-a-glance).
4. **Verify.** Build cleanly and run the checks relevant to your change; see
   [Verification](#verification). Update documentation and examples in the
   same change as the API or behaviour they describe.
5. **Commit and open a pull request.** Keep commits small and buildable. Rebase
   onto current `main` if it has moved; avoid merge commits. In the pull
   request description, explain the problem and the approach, list what you
   verified, and mention anything you could not test. Screenshots or short
   clips are welcome for rendering changes.
   GitHub Actions runs the CPU checks (clean build, examples, `make test`,
   shader validation and repository checks) on pushes and pull requests;
   rendering still needs local GPU verification.
6. **Review.** Maintainers may ask for changes or suggest a different
   approach. Once accepted, the branch is merged into `main` (fast-forward /
   linear history) and deleted.

For maintainers: `main` is the only long-lived branch. Merge accepted changes
fast-forward, keep linear history, do not force-push `main`, and never rewrite
already-pushed history. Pushing a `vMAJOR.MINOR.PATCH` tag starts the release
workflow, which re-runs the clean build/tests/checks and publishes a GitHub
Release with a source archive and SHA-256 checksum (`.github/workflows/release.yml`);
only tag a commit whose CI run is green.

## Commits

- Subject line: imperative mood, lowercase, no trailing period, at most 60
  characters, no `feat:`/`fix:`/`chore:` prefix. Examples:
  `fix vao move semantics`, `add scene rigid nodes`,
  `document window callbacks`.
- Body: optional and only when the reason is not obvious. Explain *why* rather
  than *what*, wrapped at 72 columns, a few short lines at most.
- One logical change per commit; the tree should build warning-free at every
  commit. Documentation and example updates belong with the API change they
  describe.
- Do not add AI/assistant attribution, `Co-Authored-By` trailers, model names
  or emojis. Commit as yourself; history should read like ordinary project
  work.
- Do not commit generated or local-only files: `build/`, `bin/`,
  `compile_flags.txt`, `.agent/`, editor state or caches. Stage explicit paths
  and review `git status` before committing.

## Verification

CPU-only tests live under `tests/` and run with `make test` (no GL context
required). GitHub Actions runs those tests plus a clean build, examples,
shader validation and `scripts/check_repo.py` on pushes and pull requests.
Rendering and shader behaviour are verified manually; there is no formatter
configuration yet. Manual verification is expected and should be stated in the
pull request. Useful checks:

```bash
make clean && make          # must succeed with no warnings
make examples               # if you touched library code or examples
make test                   # CPU tests: math, geometry, loaders, scene, errors
make -B                     # optional forced rebuild
git diff --check            # whitespace errors
python3 scripts/check_repo.py   # links, line endings, whitespace, line length

# Shader changes: validate both stages of every shader pair
for f in shaders/*.vert; do glslangValidator -S vert "$f"; done
for f in shaders/*.frag; do glslangValidator -S frag "$f"; done
```

- Run the demo and/or examples when your change affects runtime behaviour and
  you have an OpenGL 4.6 environment. For docs-only changes, checking links and
  building are usually enough.
- Add or update CPU tests in `tests/` when you change pure logic (math,
  loaders, geometry/factories, scene transforms, error handling); see
  [tests/README.md](tests/README.md). Rendering needs a GL 4.6 context and is
  checked manually.
- Verify relative links in Markdown files resolve.
- Keep the line endings intact: `lib/gh/**` is CRLF, everything else is LF.
- When a change affects an error path, consider exercising it and make sure
  the exception message names the offending file/value.
- If your change adds a public symbol, update the matching page under `docs/`,
  the index in `docs/README.md` if you added a page, and the README status or
  limitations when a capability is user-visible.

A pull request is in good shape when:

- [ ] `make clean && make` is warning-free, and `make examples` succeeds when
      relevant;
- [ ] `make test` passes, with new/updated checks for pure-logic changes;
- [ ] `python3 scripts/check_repo.py` passes;
- [ ] shaders pass `glslangValidator` when touched;
- [ ] the demo/examples still build and, where possible, run;
- [ ] docs and examples reflect API/behaviour changes;
- [ ] new files follow the directory's formatting and line endings;
- [ ] the change is focused, with no unrelated reformatting;
- [ ] the pull request says what was verified and what was not.

## Common contribution recipes

- **Documentation or example improvements.** Edit the relevant page in `docs/`
  or `examples/README.md`; keep code snippets real (complete programs or
  clearly labelled fragments). Update `docs/README.md` when adding/removing a
  page, and link new pages from the README where useful.
- **A new example.** Add `examples/<name>.cpp`; the Makefile discovers it
  automatically and builds `bin/examples/<name>`. Run it from the repository
  root, document its purpose and controls in `examples/README.md`, and keep the
  existing `simple`/`advanced` pair focused on their roles. Examples are
  demonstrations, not tests.
- **A bug fix or small improvement.** Add or adjust validation where the
  failure is detected, update docs if behaviour changes, and describe how you
  reproduced and verified the fix. Add a CPU test under `tests/` when the
  behaviour is testable without a GL context. New failures should use the
  existing `exc::base::AppError` hierarchy in the correct domain range (see
  [docs/exceptions.md](docs/exceptions.md)).
- **A scene feature or primitive.** Follow the patterns in
  `lib/gh/scene.hpp` and `lib/gh/scene/primitives.cpp`; update
  `docs/scene.md`, the error table if you add validation, and an example if it
  helps show the feature. Public API changes to the scene layer deserve an
  issue first.
- **Shader changes.** Use `#version 460 core`, explicit `layout(location = N)`
  attribute locations and the naming rules in
  [docs/conventions.md](docs/conventions.md). Keep paired `.vert`/`.frag`
  files; update `docs/scene.md`/`docs/shaders.md` when the interface changes.

## Conventions at a glance

The full reference is [docs/conventions.md](docs/conventions.md). The rules
most likely to trip up a first contribution:

- **Formatting:** 2 spaces, no tabs, code lines at most 100 columns, braces on
  their own line for namespace/class/struct/enum/function definitions and on
  the same line for control flow, braces mandatory for `if`/`for`/`while`.
- **Line endings:** `lib/gh/**` uses CRLF; `src/`, `examples/`, `tests/`,
  `shaders/`, `docs/`, `scripts/`, `.github/`, `Makefile`, `README.md`,
  `CONTRIBUTING.md` and `docs/conventions.md` use LF. Configure your editor per
  path and do not normalize unrelated files.
- **Naming:** PascalCase types, lowerCamelCase functions and variables,
  PascalCase `enum class` values, UPPER_SNAKE_CASE constants and error codes,
  `aName`/`uName`/`vName` in GLSL. `GLuint` for GL names, `GLint` for locations.
- **C++ style:** `const` on the left, `nullptr`, no C-style casts, no
  `using namespace` anywhere, `#pragma once`, self-contained headers, include
  order (matching header → standard → third-party with GLAD before GLFW →
  `<gh/...>` project headers).
- **Design:** RAII for resources; explicit ownership (`std::unique_ptr`,
  `std::vector`, or `std::shared_ptr` only where sharing is inherent);
  resource owners are non-copyable and movable (`noexcept`); validate in
  constructors/API boundaries; no singletons or new mutable globals; no new
  third-party dependencies (and do not edit `extlib/`) without prior
  discussion.
- **Errors:** throw subclasses of `exc::base::AppError` with a defaulted
  `std::source_location`; add the code in `base.hpp` and the class in the
  domain's `exceptions/<domain>.hpp`; messages name the offending
  value/path/attribute. Never throw from destructors or moves.
- **Comments and docs:** comments explain intent/why, not narration; no
  commented-out code, banners, Doxygen walls or emojis. API details live in
  `docs/`, updated in the same change. Docs use plain factual English and
  `cpp`/`glsl`/`bash` fences.
- **GL/GLSL:** OpenGL 4.6 core, GLSL `#version 460 core`, DSA setup, RAII
  wrappers, explicit shader attribute locations, Z-up right-handed world,
  radians and seconds. Do not rely on undocumented leftover GL state.

If something in the conventions or docs contradicts the code, treat it as a
documentation bug worth reporting or fixing — and mention it in your pull
request rather than silently choosing one style.

## Reporting and communication

- For bugs, include enough environment and reproduction detail for someone
  else to reproduce it; note the exact command that failed and the full error
  message (including `AppError::fullInfo()` output when available).
- Keep discussions constructive and focused on the code and use case. The
  project is a personal boilerplate shared publicly; maintainers may decline
  changes that do not fit its scope or that add maintenance burden.
- Security issues or anything sensitive: please report them privately to the
  repository owner rather than in a public issue.

## License

The project is licensed under the GNU General Public License v3.0 (see
[LICENSE](LICENSE)). By submitting a contribution you agree that it is provided
under the same license. Vendored third-party code in `extlib/` keeps its own
license; do not copy code you cannot license compatibly.
