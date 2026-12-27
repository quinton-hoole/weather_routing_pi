# UI design

Conventions for the plugin's dialogs, chart overlay and messages. The goal:
the plugin looks and behaves like part of OpenCPN, and a sailor can use it
without reading the manual.

## Must

- **Lay dialogs out in wxFormBuilder** (`WeatherRouting.fbp`) with sizers;
  no fixed pixel positions or sizes. Dialogs must fit on small screens
  (1280×720, and Android/touch) and resize sensibly.
- **Every user-visible string is translatable** (`_("...")`).
- **Units are always shown** (kn, nm, °, h, m) and follow OpenCPN's unit
  settings where the plugin supports them.
- **Errors say what happened, why, and what to do**: "No route found:
  wind data ends at 2026-09-14 12:00. Load a longer GRIB file or allow
  climatology." Not "Error 3".
- **Long operations show progress and can be cancelled**; the UI never
  freezes.
- **Never lose user data**: confirm destructive actions (deleting
  configurations, overwriting files); save settings on change or on close.
- **Keyboard accessible**: tab order follows the layout; default and cancel
  buttons are set.

## Wording

- Sailing terms sailors use (tack, gybe, true wind, apparent wind, polar),
  consistent across dialogs. <!-- EDIT: "jibe" or "gybe"? The code uses
  "jibe". -->
- Sentence case for labels and buttons ("Compute route", not "Compute
  Route").
- Short labels; explanations go in tooltips.
- Dates and times: ISO-like and unambiguous (2026-09-14 12:00), with the
  time zone (UTC or local) stated.

## Prefer

- Sensible defaults so a first route works without changing settings.
- Grouping advanced settings away from the common ones.
- Showing *why* a route was rejected or slow (e.g. the rejection summary)
  over silent failure.
- Matching OpenCPN's colour schemes (day, dusk, night) in overlays.

## Changes to the UI

- PRs that change the UI include before/after screenshots and are tested
  manually in OpenCPN on at least one platform.

<!-- EDIT: colour, icon and layout preferences; platforms to check. -->
