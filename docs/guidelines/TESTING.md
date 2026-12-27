# Testing

What tests we write, how they run, and how test data is handled.

## Kinds of tests

- **Unit tests** (`test/*_tests.cpp`, GoogleTest): routing core classes,
  built against the `weather_routing_headless` library with a mocked
  OpenCPN plugin API (`test/mock_plugin_*`). Fast; run on every CI job.
- **End-to-end tests** (`test/e2e/`): `weather_routing_e2e` computes whole
  routing scenarios headless, with real GRIB files, climatology and
  coastlines, and reports outcome, route quality and cost as JSON. See
  `test/e2e/README.md`.
- **Manual tests** in OpenCPN for anything users see or that depends on
  OpenCPN itself (see [WORKFLOW.md](WORKFLOW.md)).

## Must

- **Every bug fix has a test that fails without the fix**; say so in the
  PR.
- **Every behaviour change updates or adds tests.**
- **Tests are deterministic**: no dependence on time zone, locale, current
  time, network (except declared, checksummed data downloads), or test
  order.
- **Tests don't modify the source tree**: write to temporary directories.
- **Test data has known provenance and a licence that allows
  redistribution**; record its source (e.g. ECMWF open data, CC BY 4.0) in
  the README next to it. Private data (the maintainer's own boat polars or
  routes) isn't committed without permission.
- **Large data isn't committed**: crop it (`make_scenario_grib.py`) or
  download it pinned and checksummed in a ctest fixture.

## End-to-end scenarios

- A scenario should represent a real use case (preferably a real
  configuration) or isolate one behaviour (synthetic wind, land, GRIB
  ending).
- Its description says what it checks; its ctest pass condition checks
  that (e.g. reached, and no land crossings).
- Route quality and computation cost are compared against baselines;
  changes beyond tolerance are explained in the PR as a regression or an
  improvement. Once baselines have been established, any regression in
  excess of 2% in terms of computation cost should be flagged as a probably
  meaningful regression. Any major regression in terms of route quality
  (for increase in example elapsed time, increase in total distance, or
  failure to reach equal distance from destination) of more than 2% should
  be flagged as a probably significant regression.  The 2% leeway is to
  cater for minor rounding errors, edge conditions etc. If this 2% leeway
  is to be overridden for a specific PR, that must be mentioned in the
  PR description.  For example, a bug fix which improves route quality
  at the expense of computation time should be flagged as such in the PR
  description.  Similarly for fixes to bugs responsible for incorrect/non-optimal routing at
  the expense of elapsed time or computation time. 
- Timing is compared locally (it is too noisy on CI); CI compares
  deterministic work counters (steps, positions).

## Prefer

- Testing behaviour through public interfaces over internals.
- One assertion idea per test, with a descriptive name
  (`FractionalValuesAreNotTruncatedOnWrite`).
- Small synthetic inputs in unit tests; real data in e2e tests.
