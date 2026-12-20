# ICT Asset Tracker

A small command-line tool written in C++17 for tracking IT equipment (desktops, projectors, switches and so on) in labs and lecture halls. It is modelled on the inventory work I did during my IT support attachment at KCA University, where assets were logged by serial number, tagged and tracked by location.

Data is stored in a plain CSV file, so it can be opened in Excel or any text editor.

## Features

- Register assets with a tag, serial number, type and location
- Rejects duplicate tags and duplicate serial numbers (O(1) serial lookup using `std::unordered_map`)
- Track lifecycle status: `in-use`, `in-store`, `under-repair`, `retired`
- Move assets between locations
- Case-insensitive search across tag, serial, type and location
- Summary report of totals by status
- Tolerant CSV loading: malformed rows are skipped and reported instead of crashing the program

## Build

Requires a C++17 compiler (g++ or clang++) and `make`.

```bash
make          # builds build/tracker
make test     # builds and runs the unit tests
make clean
```

## Usage

```bash
./build/tracker add KCA-0001 SN-A1 desktop "Lab 3"
./build/tracker add KCA-0002 SN-B2 projector "Hall A"
./build/tracker status KCA-0001 under-repair
./build/tracker move KCA-0002 "Hall B"
./build/tracker list
./build/tracker find hall
./build/tracker report
./build/tracker remove KCA-0002
```

Use `--db FILE` before the command to choose a different data file (default is `assets.csv` in the current folder):

```bash
./build/tracker --db lab_assets.csv list
```

Example output:

```
TAG         SERIAL          TYPE        LOCATION        STATUS
KCA-0001    SN-A1           desktop     Lab 3           under-repair
KCA-0002    SN-B2           projector   Hall A          in-store
```

Exit codes: `0` success, `1` operation failed (duplicate, not found, invalid value), `2` usage error.

## Project layout

```
include/asset.hpp       Asset struct and Status enum
include/registry.hpp    AssetRegistry class (storage, search, CSV load/save)
src/asset.cpp           Status <-> string conversion
src/registry.cpp        Registry implementation
src/main.cpp            Command-line interface
tests/test_registry.cpp Unit tests (no external framework)
Makefile
```

## Design notes

- `AssetRegistry` keeps assets in a `std::map` keyed by tag, so listings are always sorted, and a second `std::unordered_map` from serial to tag for fast duplicate checks.
- The registry returns a `Result` enum rather than throwing, and the CLI turns each result into a clear message and exit code.
- The CSV format is deliberately simple, so values may not contain commas or newlines. The registry rejects them when an asset is added.
- Data is only written back to disk after a command succeeds.

## Possible improvements

- Quoted CSV fields so commas are allowed in values
- Timestamps and a change history per asset
- CSV import and export for bulk loading from a spreadsheet
