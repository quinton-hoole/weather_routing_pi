# End-to-end routing tests

`weather_routing_e2e` computes a routing scenario headless, using the plugin's
own routing code (built into the `weather_routing_headless` library with a
mock OpenCPN plugin API). It reports, as JSON:

- **outcome**: whether the destination was reached, and the same *State* text
  the plugin shows (e.g. why no route was found);
- **route** quality: passage time, distance sailed, great-circle distance,
  average speed and wind, tacks, jibes, upwind percentage, comfort;
- **cost**: propagation steps, isochrones, routes, positions (deterministic
  work counters), plus wall-clock time and peak memory.

## Building and running

```sh
cmake -S . -B build -DOCPN_BUILD_TEST=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target weather_routing_e2e
build/test/weather_routing_e2e test/e2e/scenarios/synthetic-reach
```

Options: `--out result.json` (default: stdout), `--max-steps N`,
`--max-seconds S` (stop early; reported as `"limit_hit": true`), `--verbose`
(show the routing code's debug log).

`ctest` runs the runner on the synthetic scenarios as smoke tests.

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

- `SyntheticWind="<direction deg> <speed kn>"`: constant wind everywhere,
  supplied as climatology (use `UseGrib="0" ClimatologyType="5"`, i.e.
  AVERAGE).

GRIB files and climatology data will follow.

The `Boat=` file and the polar `FileName=`s it names are resolved relative to
the scenario directory; shared polars live in `polars/`. The runner works on a
temporary copy of the boat file (the plugin rewrites it when it generates
polar cross-over contours), so scenario files are never modified.

All times are UTC, whatever the machine's time zone.
