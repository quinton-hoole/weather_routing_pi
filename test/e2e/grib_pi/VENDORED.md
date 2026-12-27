# grib_pi GRIB reader (vendored)

These files are copied from OpenCPN's GRIB plugin,
`plugins/grib_pi/src/` in https://github.com/OpenCPN/OpenCPN at commit
0d3e5d905 (OpenCPN 5.15.0 development, December 2026), so the e2e runner
reads GRIB files exactly as grib_pi does. GPL v3 or later, like the plugin;
original copyright notices are kept in each file.

    grib_reader.{h,cpp}  grib_record.{h,cpp}  grib_record_set.h
    grib_v1_record.{h,cpp}  grib_v2_record.{h,cpp}

Local changes, each marked `e2e`:

- Everything is wrapped in `namespace gribpi`, and grib_record.h's include
  guard is renamed, because the plugin has its own `GribRecord`,
  `GribRecordSet` and `Idx_*` with the same names.
- `zu_file.h` is replaced by the plugin's identical `zuFile.h`.
- CCSDS (libaec) decoding in grib_v2_record.cpp is compiled only with
  `GRIBPI_HAVE_AEC`. JPEG2000 decoding was already optional upstream
  (`JASPER`). Neither is enabled, so the runner needs no extra libraries:
  scenario GRIB files are repacked with simple packing by
  `../tools/make_scenario_grib.py`.

The grib_pi logic that turns these records into the per-time record sets it
sends the plugin (GRIBFile and GetTimeLineRecordSet in grib_ui_dlg.cpp) is
ported in `../grib_timeline.cpp`.

To update: copy the files again, reapply the changes above, and check that
the plugin's GribRecord/GribRecordSet still have the same layout (the runner
checks their sizes at startup).
