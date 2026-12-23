# TODOs: inconsistencies and open decisions

Found while writing AGENTS.md, against `main` at `a04a8c6` (checked
2026-12-23 on macOS arm64). Items marked **(run)** were reproduced; the rest
come from reading the code and history.

## Broken today

- [ ] `bin/aisdecode` is installed by `setup.py` but fails on import:
      `ais.compatibility` was removed. `utils/collecttypes.py` and a README
      example use it too. Delete or port them. **(run)**
- [ ] README `python setup.py test` fails with `invalid command 'test'`.
      `test_suite`, `tests_require` and `pytest-runner` in `setup.py` are
      leftovers. **(run)**
- [ ] The `ais/io.py` module doctest fails (`'dict' object is not an
      iterator`), and no configured test run includes it. **(run)**
- [ ] Bare `pytest` fails during collection in `third_party/` and `utils/`.
      Add `testpaths` in a pytest config. **(run)**
- [ ] `src/test/Makefile-custom`: `ais22_test` links `ais23_test.o`, so the
      msg 22 tests never run; `ais8_test.cpp` is not in `TESTS`. The Makefile
      runs 29 binaries, CMake 30. **(run)**
- [ ] `ais_py.cpp` sets `AIS_FI_8_200_55_RIS_PERSONS_ON_BOARD = 50`, so Python
      routes FI 50 to the FI 55 decoder (which asserts `fi == 55`) and does not
      decode FI 55. Open PR schwehr/libais#276 changes it to 55.

## Packaging and release

- [ ] The sdist omits `test/data/`, `third_party/`, `src/CMakeLists.txt`,
      `src/libais/CMakeLists.txt` and `src/test/CMakeLists.txt`, so it cannot
      run the tests or the CMake build. Fix `MANIFEST.in`, which also lists a
      removed `Makefile.am`. **(run)**
- [ ] `make -f Makefile-custom tar` omits the `ais/` package and picks up
      `build/`. Remove the target or fix it. **(run)**
- [ ] Version is `0.17`, released 2018-01-17, although `main` has changed a lot
      since (including a CVE fix). Decide the next version and backfill
      `Changelog.md`.
- [ ] Git tags and GitHub releases stop at `v0.15`; PyPI has 0.16 and 0.17.
- [ ] The version is hand-edited in three files. Choose one source of truth.
- [ ] Write down and ideally automate the release process. The one in
      AGENTS.md is reconstructed and needs maintainer confirmation.

## Build system

- [ ] Three build systems keep separate source lists, already diverged:
      `setup.py` lacks `ais8_366_22.cpp`, which CMake and the Makefile build.
      Decide whether to retire `Makefile-custom`.
- [ ] `-Werror` applies only to the Makefile build, which CI does not run.
      Decide whether CMake and CI should enforce it.
- [ ] `setup.py` sets `-std=c++20` only on macOS and Linux. `CMakeLists.txt`
      falls back to C++17 or C++14, and comments in `decode_body.cpp`,
      `vdm.cpp` and tests still wait for C++14 `make_unique`. State C++20 as
      the minimum and clean up.
- [ ] No `python_requires`, so installation is allowed on untested Pythons.
      Tests also pass on 3.15.3, with a `codecs.open` deprecation warning from
      `ais/io.py`. Decide whether to add 3.15 to CI.
- [ ] CI uses `actions/checkout@v2` and `actions/setup-python@v2`, both old.
- [ ] Vendored gtest/gmock date from 2015 and need
      `CMAKE_POLICY_VERSION_MINIMUM` under CMake 4. Upgrade or use
      `FetchContent`.

## Code consistency

- [ ] No `.clang-format`, `.clang-tidy` or Python formatter/linter config,
      despite the Changelog saying clang-format is used. Add configs and
      decide whether CI enforces them.
- [ ] Python indentation is mostly 2 spaces, but 4 in some files (for example
      `test/conftest.py`, `test/io_test.py`, `ais/stream/checksum.py`,
      `bin/aisdecode`). Decide between Google 2-space and PEP 8.
- [ ] Python naming is mostly `CapWords` functions. Decide whether new code
      follows that or PEP 8.
- [ ] License headers appear only on the Google-contributed files. Decide on a
      policy (for example SPDX lines).
- [ ] C++ decoders disagree on member initialization (long initializer lists
      versus default member initializers). Pick default member initializers
      for new code, or not.
- [ ] `Ais8_200_21` and `Ais8_200_22` have `TODO : add missing fields`.
- [ ] `ais_decode_normed.cpp` is marked deprecated and only the Makefile can
      build it. Remove it.
- [ ] `ais/stream` and `bin/aisdecode` say they will be removed in 1.0. Decide
      when.

## Test coverage

- [ ] No test references `Ais8_1_26`, and there is no dedicated test file for
      `ais8_366_22.cpp` or `ais_bitset.cpp`.
- [ ] Python does not decode 8:366:22 (TODO in `ais_py.cpp`), and
      `CreateAisMsg` does not dispatch it either. Decide whether to support or
      drop it.
- [ ] Decide on one Python test style (`unittest` or pytest) and rename
      `test/test_decode.py` to match `*_test.py`, or the reverse.

## Docs and conventions

- [ ] README still shows Travis CI, Coverity and Code Climate badges; CI is now
      GitHub Actions. Its usage example is Python 2 (`print msg`) and uses the
      deprecated `ais.stream`.
- [ ] README build steps (`python setup.py build/install`, `cmake . && make`)
      differ from what CI does.
- [ ] The Google style guide link in the README points to the retired
      googlecode.com site.
- [ ] Pick a commit message format: `file: Summary` (most common) or
      Conventional Commits (`fix(vdm):`).
