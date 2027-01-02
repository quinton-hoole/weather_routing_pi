# End-to-end routing tests

`weather_routing_e2e` computes a routing scenario headless, using the plugin's
own routing code (built into the `weather_routing_headless` library with a
mock OpenCPN plugin API). It reports, as JSON:

- **outcome**: whether the destination was reached, and the same *State* text
  the plugin shows (e.g. why no route was found);
- **route** quality: passage time, distance sailed, great-circle distance,
  average speed and wind, tacks, jibes, upwind percentage, comfort, and (with
  land detection) the number of route legs that cross land, which should be
  0;
- **cost**: propagation steps, isochrones, routes, positions (deterministic
  work counters), plus wall-clock time and peak memory.

## Building and running

```sh
cmake -S . -B build -DOCPN_BUILD_TEST=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target weather_routing_e2e
build/test/weather_routing_e2e test/e2e/scenarios/synthetic-reach
```

Options: `--out result.json` (default: stdout), `--max-steps N`,
`--max-seconds S` (stop early; reported as `"limit_hit": true`),
`--climatology DIR` (climatology data, see below), `--gshhs FILE` (coastline
data, see below), `--verbose` (show the routing code's debug log).

`ctest` runs the runner on every scenario as smoke tests.

## Scenarios

Each directory under `scenarios/` holds a `scenario.xml`: a
WeatherRoutingConfiguration file in the plugin's own format, with the
`<Position>`s it uses, exactly one `<Configuration>`, and a `<Scenario>`
element naming the weather source:

```xml
<Scenario Name="synthetic-reach"
          Description="What this scenario checks."
          SyntheticWind="90 15" />
```

- `Grib="forecast.grb2[;more.grb2]"`: GRIB files, read with grib_pi's own
  reader (vendored in `grib_pi/`, see `grib_pi/VENDORED.md`) and served the
  way grib_pi serves them to the plugin: a record set interpolated to each
  time the route needs, and nothing outside the files' time range, so a
  route then falls back to climatology if its configuration allows.
- `SyntheticWind="<direction deg> <speed kn>"`: constant wind everywhere,
  supplied as climatology (use `UseGrib="0" ClimatologyType="5"`, i.e.
  AVERAGE).
- `Climatology="1"`: climatology_pi's monthly wind atlas and surface current
  data, used where there is no GRIB data (e.g. beyond the end of a forecast)
  if the configuration's `ClimatologyType` allows it.
- `Land="gshhs"`: detect land (for configurations with `DetectLand="1"`) with
  an OpenCPN GSHHG coastline file. Without it the whole world is sea.

### Climatology data

`climatology.cpp` reads climatology_pi's data files (`windMM`,
`wind-extrasMM`, `currentMM`, gzipped or not) and answers the plugin's
climatology queries with climatology_pi's own interpolation, ported from its
source. Cyclone tracks are not read yet.

The data (about 8 MB) is not in this repository. The `e2e.fetch-climatology`
ctest test downloads it on first use into `build/e2e-climatology`, pinned to
one climatology_pi commit and checked by SHA-256 (see
`fetch_climatology.cmake`), so results don't change when climatology_pi
updates its data. CMake options: `WR_E2E_CLIMATOLOGY_DIR` (where the data
is) and `WR_E2E_FETCH_DATA` (`OFF`: don't download this or the coastline
data). To run the runner by hand:

```sh
cmake -DDEST=build/e2e-climatology -P test/e2e/fetch_climatology.cmake
build/test/weather_routing_e2e --climatology build/e2e-climatology \
    test/e2e/scenarios/santa-cruz-kaneohe-2026-09-23
```

Without data, scenarios that need it are skipped (exit status 77; ctest
reports them as skipped). Using a different copy of the data, e.g. the one
installed with OpenCPN, works but may give different routes.

### Land

`gshhs.cpp` answers the plugin's land-crossing queries
(`PlugIn_GSHHS_CrossesLand`) from an OpenCPN GSHHG coastline file
(`poly-<c|l|i|h|f>-1.dat`), with OpenCPN's own crossing test, ported from its
`gshhs.cpp`. OpenCPN uses the best resolution installed; the runner uses the
file it is given, and reports it as `"land"` in the result.

The `e2e.fetch-gshhs` ctest test downloads GSHHG v2.3.7 (the version
OpenCPN's chart downloader offers, checked by SHA-256) into
`build/e2e-gshhs`. `WR_E2E_GSHHS_QUALITY` chooses the resolution: `h` (high,
9 MB download) by default; `f` (full, 40 MB) is the best OpenCPN can use, and
what OpenCPN uses where it is installed. Different resolutions can give different routes
near land. Without the file, scenarios with `Land="gshhs"` are skipped.

```sh
cmake -DDEST=build/e2e-gshhs -DQUALITY=h -P test/e2e/fetch_gshhs.cmake
build/test/weather_routing_e2e --gshhs build/e2e-gshhs/poly-h-1.dat \
    test/e2e/scenarios/synthetic-around-oahu
```

### Making scenario GRIB files

Full forecast files are too large to commit. `tools/make_scenario_grib.py`
crops one to the route's area and time window, keeps only the fields routing
uses (wind, gusts, waves, pressure, CAPE) and repacks it with simple packing,
which the runner can read without JPEG2000/CCSDS decoders:

```sh
python3 -m venv /tmp/gribenv && /tmp/gribenv/bin/pip install eccodes numpy
/tmp/gribenv/bin/python test/e2e/tools/make_scenario_grib.py \
    full-forecast.grb2 test/e2e/scenarios/NAME/forecast.grb2 \
    --lat -21.5 -16.5 --lon -176.5 -167.0 [--from '2026-09-14 00:00' --hours 72]
```

For long passages, `--fields 10u,10v`, `--thin 2` (every other grid point)
and `--every-hours 6` keep the file small; `santa-cruz-kaneohe-2026-09-23`
uses all three.

The scenario GRIB files are cropped from ECMWF open data forecasts
(Copyright ECMWF, CC BY 4.0, https://www.ecmwf.int/en/forecasts/datasets/open-data).

The `Boat=` file and the polar `FileName=`s it names are resolved relative to
the scenario directory; shared polars live in `polars/`. The runner works on a
temporary copy of the boat file (the plugin rewrites it when it generates
polar cross-over contours), so scenario files are never modified.

All times are UTC, whatever the machine's time zone.
