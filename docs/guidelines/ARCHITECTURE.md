# Architecture

How the plugin is organised, which way dependencies point, and where new
code goes.

## Module map

**Plugin shell** (talks to OpenCPN):
- `weather_routing_pi.cpp`: the OpenCPN plugin entry point: lifecycle,
  toolbar, messages (GRIB, climatology, ODraw), rendering callbacks.

**Routing core** (no UI; tested headless):
- `RouteMap`, `IsoRoute`, `Position`, `RoutePoint`: isochrone propagation
  and route reconstruction.
- `RouteMapConfiguration` (in `RouteMap.h`) and `ConfigurationXml`: route
  settings and their XML form.
- `Boat`, `Polar`, `SailboatTransform`: boat performance.
- `ConstraintChecker`: land, boundaries, wind/swell and course limits.
- `WeatherDataProvider`, `GribRecord`: wind, current and wave data at a
  point and time (GRIB, with climatology as fallback).
- `RouteSimplifier`, `PolygonRegion`, `georef`, `Utilities`, `SunCalculator`:
  geometry and helpers.

**Presentation** (wxWidgets):
- `WeatherRouting`: the main dialog; owns configurations and route maps,
  runs computations in worker threads.
- `RouteMapOverlay`: a `RouteMap` that can draw itself on the chart.
- Dialogs: `ConfigurationDialog`, `BoatDialog`, `SettingsDialog`,
  `PlotDialog`, `ReportDialog`, `StatisticsDialog`, … with their layouts
  generated into `WeatherRoutingUI.*` from `WeatherRouting.fbp`.

**External services**, reached only through hooks the plugin shell sets:
OpenCPN's plugin API, grib_pi (GRIB record sets), climatology_pi
(`RouteMap::Climatology*` function pointers), ODraw boundaries.

## Must

- **C++ Core Guidelines** take precedence over other recommendations with
  respect to coding style, code design, and architecture.
  This applies to both new code and refactored code. Whenever C++ Core
  Guidelines are not followed, full justification must be provided in both
  the PR description and brief inline code comments.  C++ Core Guidelines
  are available at https://github.com/isocpp/cppcoreguidelines .     
- **Dependencies point inwards**: presentation → routing core → helpers.
  The routing core must not include dialog headers or call UI code.
- **Routing logic stays testable without OpenCPN**: it compiles into the
  `weather_routing_headless` library used by the unit tests and the
  `weather_routing_e2e` runner, with a mocked plugin API. New core code
  must work there too.
- **OpenCPN, grib_pi and climatology_pi are reached only through the
  existing API boundary** (plugin API calls, messages, hook pointers), so
  they can be mocked.
- **Configuration file formats stay backward compatible**: new XML
  attributes have defaults; old files keep loading.
- **Thread safety**: route computations run off the UI thread. Shared data
  is locked; UI updates happen on the UI thread.

## Where new code goes

- New routing behaviour: in the core classes, with unit tests, then wired
  to the UI.
- New settings: a `RouteMapConfiguration` field with a default initialiser
  → `ConfigurationXml` read/write with the same default → dialog control →
  tests for the round trip.
- New dialog: lay it out in `WeatherRouting.fbp`, derive a class
  implementing its event handlers; keep logic out of the handlers.
- New external data source: behind an interface or hook that tests can
  replace.

## Prefer

- Moving logic out of dialogs into testable classes when touching them.
- Composition over inheritance; small interfaces.
- Pure functions for calculations.

<!-- EDIT: target architecture, planned refactors, things to avoid. -->
