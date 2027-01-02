#!/usr/bin/env python3
"""Make a small GRIB file for an e2e scenario from a full forecast file.

Crops every message to a lat/lon box, keeps only the fields weather routing
uses (including CAPE, for the Max CAPE constraint), keeps only forecast times
in a window, and repacks the data with simple packing, so the file is small
enough to commit and can be read by the e2e runner's grib_pi reader without
JPEG2000 or CCSDS decoders.

  make_scenario_grib.py IN.grb2 OUT.grb2 --lat S N --lon W E
                        [--from 'YYYY-MM-DD HH:MM'] [--hours H]
                        [--fields 10u,10v,...] [--thin N] [--every-hours H]

--thin N keeps every Nth grid point in each direction, and --every-hours H
only forecast times at multiples of H hours UTC, for long passages whose full
forecast would be too big to commit.

Longitudes may be given as -180..180 or 0..360. Needs eccodes
(e.g. `pip install eccodes`, which bundles the library).
"""

import argparse
import datetime
import sys

import eccodes
import numpy as np

DEFAULT_FIELDS = "10u,10v,10fg,i10fg,swh,mwd,mwp,msl,cape"


def field_name(h):
    """The message's shortName, or "cape" for CAPE (GRIB2 0/7/6), which some
    eccodes versions call "unknown" in ECMWF open data files."""
    name = eccodes.codes_get(h, "shortName")
    if (name == "unknown" and eccodes.codes_get(h, "editionNumber") == 2
            and (eccodes.codes_get(h, "discipline"),
                 eccodes.codes_get(h, "parameterCategory"),
                 eccodes.codes_get(h, "parameterNumber")) == (0, 7, 6)):
        return "cape"
    return name


def valid_time(h):
    date = eccodes.codes_get(h, "validityDate")
    time = eccodes.codes_get(h, "validityTime")
    return datetime.datetime.strptime(f"{date}{time:04d}", "%Y%m%d%H%M")


def main():
    p = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    p.add_argument("infile")
    p.add_argument("outfile")
    p.add_argument("--lat", nargs=2, type=float, required=True,
                   metavar=("SOUTH", "NORTH"))
    p.add_argument("--lon", nargs=2, type=float, required=True,
                   metavar=("WEST", "EAST"))
    p.add_argument("--from", dest="start",
                   help="first valid time kept, UTC 'YYYY-MM-DD HH:MM' "
                        "(default: all)")
    p.add_argument("--hours", type=float,
                   help="keep valid times up to this many hours after --from")
    p.add_argument("--fields", default=DEFAULT_FIELDS,
                   help=f"shortNames to keep (default {DEFAULT_FIELDS})")
    p.add_argument("--thin", type=int, default=1,
                   help="keep every Nth grid point (default 1: all)")
    p.add_argument("--every-hours", type=int,
                   help="keep only valid times at multiples of H hours UTC")
    args = p.parse_args()

    south, north = sorted(args.lat)
    west, east = (x % 360 for x in args.lon)
    fields = set(args.fields.split(","))
    start = (datetime.datetime.strptime(args.start, "%Y-%m-%d %H:%M")
             if args.start else None)
    end = (start + datetime.timedelta(hours=args.hours)
           if start and args.hours is not None else None)

    kept = 0
    with open(args.infile, "rb") as fin, open(args.outfile, "wb") as fout:
        while True:
            h = eccodes.codes_grib_new_from_file(fin)
            if h is None:
                break
            try:
                if field_name(h) not in fields:
                    continue
                if eccodes.codes_get(h, "gridType") != "regular_ll":
                    sys.exit("only regular lat/lon grids are supported")
                t = valid_time(h)
                if (start and t < start) or (end and t > end):
                    continue
                if args.every_hours and (t.minute or
                                         t.hour % args.every_hours):
                    continue

                ni = eccodes.codes_get(h, "Ni")
                nj = eccodes.codes_get(h, "Nj")
                lat1 = eccodes.codes_get(h, "latitudeOfFirstGridPointInDegrees")
                lon1 = eccodes.codes_get(h, "longitudeOfFirstGridPointInDegrees")
                di = eccodes.codes_get(h, "iDirectionIncrementInDegrees")
                dj = eccodes.codes_get(h, "jDirectionIncrementInDegrees")
                dlat = dj if eccodes.codes_get(h, "jScansPositively") else -dj
                lats = lat1 + dlat * np.arange(nj)
                lons = (lon1 + di * np.arange(ni)) % 360
                jj = np.where((lats >= south - 1e-6) & (lats <= north + 1e-6))[0]
                if west <= east:
                    ii = np.where((lons >= west) & (lons <= east))[0]
                else:  # box crosses 0/360
                    ii = np.where((lons >= west) | (lons <= east))[0]
                if len(ii) < 2 or len(jj) < 2:
                    sys.exit("the box does not overlap the grid")
                if np.any(np.diff(ii) != 1):
                    sys.exit("box crosses the grid's longitude seam; "
                             "not supported")

                values = eccodes.codes_get_values(h).reshape(nj, ni)
                n = args.thin
                jj, ii = jj[::n], ii[::n]
                sub = values[jj[0]:jj[-1] + 1:n, ii[0]:ii[-1] + 1:n]

                out = eccodes.codes_clone(h)
                eccodes.codes_set(out, "packingType", "grid_simple")
                eccodes.codes_set(out, "Ni", sub.shape[1])
                eccodes.codes_set(out, "Nj", sub.shape[0])
                eccodes.codes_set(out, "latitudeOfFirstGridPointInDegrees",
                                  float(lats[jj[0]]))
                eccodes.codes_set(out, "latitudeOfLastGridPointInDegrees",
                                  float(lats[jj[-1]]))
                eccodes.codes_set(out, "longitudeOfFirstGridPointInDegrees",
                                  float(lons[ii[0]]))
                eccodes.codes_set(out, "longitudeOfLastGridPointInDegrees",
                                  float(lons[ii[-1]]))
                if n > 1:
                    eccodes.codes_set(out, "iDirectionIncrementInDegrees",
                                      di * n)
                    eccodes.codes_set(out, "jDirectionIncrementInDegrees",
                                      dj * n)
                eccodes.codes_set_values(out, sub.flatten())
                eccodes.codes_write(out, fout)
                eccodes.codes_release(out)
                kept += 1
            finally:
                eccodes.codes_release(h)
    print(f"{args.outfile}: {kept} messages")
    if kept == 0:
        sys.exit(1)


if __name__ == "__main__":
    main()
