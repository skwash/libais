# AGENTS.md

Guidance for AI agents and new contributors working on libais, a decoder for
maritime AIS (Automatic Identification System) messages. It has a C++ core, a
CPython extension (`_ais`) and a pure Python package (`ais`) for NMEA handling.

These conventions are mostly inferred from the code and history. Known
inconsistencies and open decisions are in [TODOS.md](TODOS.md).

## Layout

| Path | Contents |
| --- | --- |
| `src/libais/` | C++ library. `ais.h` declares the message classes; one `.cpp` per message type or DAC group. |
| `src/libais/ais_py.cpp` | CPython binding: converts decoded classes to dicts. |
| `src/libais/decode_body.{h,cpp}` | C++ dispatcher: armored payload to `AisMsg`. |
| `src/libais/vdm.{h,cpp}` | C++ NMEA VDM sentence parsing and multi-sentence reassembly. |
| `src/test/` | C++ tests (GoogleTest and GoogleMock). |
| `ais/` | Python package: NMEA, TAG block and USCG metadata parsing, queues, lookup tables. |
| `ais/stream/` | Deprecated. Do not add features. |
| `test/` | Python tests; fixtures and sample data in `test/data/`. |
| `bin/`, `utils/` | Command line tools and developer scripts. |
| `docs/` | AIS reference notes, including `msg_creation_guide.org`. |
| `third_party/` | Vendored gtest and gmock. Do not edit for style. |

There are two independent decode dispatchers: `decode()` in `ais_py.cpp` (used
by Python) and `CreateAisMsg()` in `decode_body.cpp` (used by C++). A change to
message coverage usually needs both.

## Toolchain

- A C++20 compiler (GCC or Clang). CI uses GCC on Ubuntu; Apple Clang also works.
- CMake 3.25 or newer. Ninja is optional and used by CI.
- Python 3.13 or 3.14, with development headers. These are what CI and
  `setup.py` classifiers list.
- Python packages: `setuptools`, `pytest`, `pytest-cov`.
- GoogleTest and GoogleMock are vendored; nothing to install.

Only POSIX platforms are supported.

## Build and test

Run these from the repository root. This is what CI runs
(`.github/workflows/ci.yml`), and a change should pass all of it.

```sh
python3 -m venv venv && . venv/bin/activate
pip install --upgrade setuptools pytest
pip install '.[tests]'

cmake -G Ninja -B build -S . -DENABLE_ASAN=ON
ninja -C build
ctest --test-dir build --output-on-failure

pytest ais test --cov=ais --cov-report term-missing
```

Notes:

- Always pass `ais test` to pytest. A bare `pytest` also collects
  `third_party/` and `utils/` and fails.
- Python tests import the installed `_ais` extension. After changing C++,
  reinstall (`pip install .`) before running them.
- For Python-only iteration, `pip install -e '.[tests]'` avoids reinstalling
  after each edit to `ais/`.
- CMake builds the C++ library and tests only, not the Python extension.
- CMake 4 prints deprecation warnings from the vendored gtest/gmock. These are
  expected.

An older Makefile build also works, is not run in CI, and compiles the library
with `-Wall -Wextra -Werror`:

```sh
make -f Makefile-custom test     # C++ only, despite the help text
make -f Makefile-custom python   # python3 setup.py build
make -f Makefile-custom clean
```

`python setup.py test`, shown in the README, no longer works.

## Coding standards

No formatter or linter config is checked in and CI enforces neither. Match the
surrounding code, and keep reformatting out of functional changes.

### C++

- [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html),
  2-space indent, about 80 columns. History shows ongoing clang-tidy cleanup.
- Everything lives in `namespace libais`.
- Qualify standard names (`std::string`); no `using namespace` in headers.
- Include what you use (`misc-include-cleaner`). Include guards are
  `LIBAIS_<FILE>_H_`.
- Files are `ais<msg>[_<dac>[_<fi>]].cpp`; classes are `Ais<msg>_<dac>_<fi>`,
  for example `Ais8_200_10`.
- Public data members are `snake_case`; private members end in `_`; functions
  and types are `CapWords`; constants are `kName`. Enum values are
  `AIS_UPPER_CASE`.
- Decoders do not throw. They report failure through `status`.

Decoder pattern (see `ais27.cpp`):

1. Initialize every member, in the initializer list or with a default member
   initializer.
2. `if (!CheckStatus()) return;`
3. Check `num_bits` before reading. On mismatch set
   `status = AIS_ERR_BAD_BIT_COUNT` and return.
4. `bits.SeekTo(...)`, then read fields in wire order with `bits.ToUnsignedInt`,
   `ToInt`, `ToString`, `ToAisPoint` or `bits[i]`, using explicit offsets.
5. `assert(bits.GetRemaining() == 0); status = AIS_OK;`

Input is untrusted radio data. Use `assert` only for programming errors: never
for a condition that a payload, pad value or NMEA line can trigger. Bounds-check
counts and indexes taken from input.

In `ais_py.cpp`, follow the existing `ais<...>_to_pydict` /
`..._append_pydict` functions, use the `DictSafeSetItem` helpers, and watch
reference counts.

### Python

- 2-space indent in most files (older Google Python style). Keep the style of
  the file you are editing.
- Function names are mostly `CapWords` (`DecodeLine`, `Parse`); modules and
  variables are `snake_case`.
- Log through `logging.getLogger('libais')`; do not add `print` calls to
  library code.
- The `ais` package has no runtime dependencies. Keep it that way.

### Licensing

The project is Apache 2.0. Files contributed by Google (`vdm.*`,
`decode_body.*` and their tests) carry a license header; most others do not.
Keep existing headers.

## Adding or changing a message type

1. Declare the class in `src/libais/ais.h`.
2. Implement it in the matching `src/libais/ais*.cpp`.
3. Add it to `decode_body.cpp` and `ais_py.cpp`.
4. For a new `.cpp` file, update all three source lists: `setup.py`,
   `src/libais/CMakeLists.txt` and `src/libais/Makefile-custom`.
5. Add C++ and Python tests. For a new C++ test file, also add it to
   `TESTS` and add a link rule in `src/test/Makefile-custom`. CMake picks up
   `*_test.cpp` automatically (re-run `cmake` after adding one).

## Testing conventions

Bug fixes and new decoders come with tests that use a real or realistic NMEA
sentence.

### C++ (`src/test/`)

- One `<source>_test.cpp` per source file, in `namespace libais` with an
  anonymous namespace inside.
- Per-message tests typically define `Init(nmea_string)` (using `GetBody` and
  `GetPad`, returning `nullptr` on error) and `Validate(...)` (checking every
  field).
- Put the source sentence in the test. Use `EXPECT_DOUBLE_EQ` or
  `EXPECT_FLOAT_EQ` for floating point values.
- Cover error paths, such as wrong bit counts and malformed input, not only
  successful decodes.

### Python (`test/`)

- Files are `<module>_test.py` (`test_decode.py` is the exception). Most use
  `unittest.TestCase`; a few use pytest functions with fixtures from
  `conftest.py`. pytest runs both.
- Expected decodes for top level messages are in `test/test_data.py`.
- Some tests open `test/data/...` by relative path, so run from the root.

## Commits and pull requests

- Branch from `main`; CI runs on pull requests to `main`.
- Most commit subjects are `<file or area>: <Summary>`, for example
  `ais17.cpp: Add the name of the IALA document`. Some recent ones use
  `ci:`, `docs:` or `fix(vdm):`.
- Keep each change focused.

## Release process

There is no documented or automated release process. The steps below are
reconstructed from the repository and PyPI history. **Only release when the
maintainer asks.**

1. Set the version in all three places: `ais/__init__.py` (`__version__`, which
   `setup.py` reads), `CMakeLists.txt` (`VERSION`) and `src/libais/ais.h`
   (`LIBAIS_VERSION_MAJOR` / `MINOR`).
2. Add a dated entry to `Changelog.md`.
3. Run the full build and test sequence above.
4. Tag the release `v<version>`.
5. Build a source distribution (`python -m build --sdist`, which needs the
   `build` package), check its contents, and upload it to
   [PyPI](https://pypi.org/project/libais/). PyPI releases so far are
   source-only.
6. Create the GitHub release.

The sdist is currently incomplete and `make -f Makefile-custom tar` should not
be used for releases; see TODOS.md.
