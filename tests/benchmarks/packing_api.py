#!/usr/bin/env python3
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
"""An overview of the speed of CCSDS, simple and spectral complex packing through the ecCodes API.

Runs tests/benchmarks/packing_api (built in <build>/tests) with the implementations:

  CCSDS:          legacy (ECCODES_USE_ECPACK_CCSDS=0, libaec), new with ECCODES_ECPACK_CCSDS_SELECTOR=search
                  and with =estimate (ECCODES_USE_ECPACK_CCSDS=1)
  simple packing: legacy (ECCODES_USE_ECPACK_SIMPLE=0), new (ECCODES_USE_ECPACK_SIMPLE=1)
  spectral complex packing: legacy (ECCODES_USE_ECPACK_SPECTRAL_COMPLEX=0), new (ECCODES_USE_ECPACK_SPECTRAL_COMPLEX=1)

and prints the tables of the READMEs of packages/ecpack_ccsds, packages/ecpack_simple and
packages/ecpack_spectral_complex (MiB/s of the array passed to ecCodes, millions of values per second,
speed-up against legacy). It also checks that legacy and new write byte-identical messages (search
for CCSDS).

usage: packing_api.py --program <build>/tests/packing_api [--ccsds <file>] [--simple <file>]
                      [--spectral <file>] [--compiler NAME]

<file>: GRIB messages with CCSDS packing (grid_ccsds), simple packing (grid_simple) or spectral
complex packing (spectral_complex), e.g.
all messages of a forecast concatenated in one file. Set ECCODES_DEFINITION_PATH if ecCodes is not
installed. Exit status 1 if a check fails.
"""

import argparse
import filecmp
import os
import re
import subprocess
import sys
import tempfile

CALLS = [
    "codes_get_double_array",
    "codes_get_float_array",
    "codes_set_double_array",
    "codes_set_float_array",
]
LINE = re.compile(
    r"^(\w+) values=(\d+) seconds=([\d.]+) MiB/s=(\d+) Mvalues/s=(\d+)$", re.MULTILINE
)


def run(program, grib, out_prefix, env):
    """Runs the program with the environment; returns {call: (MiB/s, Mvalues/s)}"""
    result = subprocess.run(
        [program, grib, out_prefix],
        check=False,
        env=dict(os.environ, **env),
        capture_output=True,
        text=True,
    )
    if result.returncode != 0:
        sys.exit(f"packing_api failed ({env}): {result.stderr.strip()}")
    return {
        m.group(1): (float(m.group(4)), float(m.group(5)))
        for m in LINE.finditer(result.stdout)
    }


def cell(r):
    return f"{r[0]:,.0f} | {r[1]:,.0f}"


def main():
    parser = argparse.ArgumentParser(
        description="An overview of the speed of CCSDS, simple and spectral complex packing through the ecCodes API"
    )
    parser.add_argument("--program", required=True, help="the packing_api program")
    parser.add_argument("--ccsds", help="GRIB file with CCSDS packing")
    parser.add_argument("--simple", help="GRIB file with simple packing")
    parser.add_argument("--spectral", help="GRIB file with spectral complex packing")
    parser.add_argument(
        "--compiler", default="", help="a column with this name (e.g. GCC)"
    )
    args = parser.parse_args()
    compiler = f" {args.compiler} |" if args.compiler else ""
    compiler_header = (" Compiler |", "---|") if args.compiler else ("", "")

    failures = 0
    with tempfile.TemporaryDirectory() as tmp:

        def out(name):
            return os.path.join(tmp, name)

        cc = (
            {}
            if not args.ccsds
            else {
                "legacy": run(
                    args.program,
                    args.ccsds,
                    out("cc_legacy"),
                    {"ECCODES_USE_ECPACK_CCSDS": "0"},
                ),
                "search": run(
                    args.program,
                    args.ccsds,
                    out("cc_search"),
                    {"ECCODES_USE_ECPACK_CCSDS": "1", "ECCODES_ECPACK_CCSDS_SELECTOR": "search"},
                ),
                "estimate": run(
                    args.program,
                    args.ccsds,
                    out("cc_estimate"),
                    {"ECCODES_USE_ECPACK_CCSDS": "1", "ECCODES_ECPACK_CCSDS_SELECTOR": "estimate"},
                ),
            }
        )
        sp = (
            {}
            if not args.simple
            else {
                "legacy": run(
                    args.program, args.simple, out("sp_legacy"), {"ECCODES_USE_ECPACK_SIMPLE": "0"}
                ),
                "new": run(
                    args.program, args.simple, out("sp_new"), {"ECCODES_USE_ECPACK_SIMPLE": "1"}
                ),
            }
        )
        sc = (
            {}
            if not args.spectral
            else {
                "legacy": run(
                    args.program,
                    args.spectral,
                    out("sc_legacy"),
                    {"ECCODES_USE_ECPACK_SPECTRAL_COMPLEX": "0"},
                ),
                "new": run(
                    args.program, args.spectral, out("sc_new"), {"ECCODES_USE_ECPACK_SPECTRAL_COMPLEX": "1"}
                ),
            }
        )
        pairs = [
            (a, b)
            for a, b, used in (
                ("cc_legacy", "cc_search", cc),
                ("sp_legacy", "sp_new", sp),
                ("sc_legacy", "sc_new", sc),
            )
            if used
        ]
        for a, b in pairs:
            for kind in ("d", "f"):
                if not filecmp.cmp(
                    out(f"{a}.{kind}.grib"), out(f"{b}.{kind}.grib"), shallow=False
                ):
                    print(
                        f"FAIL: the messages of {a} and {b} differ (encoded from {'doubles' if kind == 'd' else 'floats'})",
                        file=sys.stderr,
                    )
                    failures += 1
        extra = (
            100.0
            * (
                os.path.getsize(out("cc_estimate.d.grib"))
                / os.path.getsize(out("cc_search.d.grib"))
                - 1.0
            )
            if cc
            else 0.0
        )

    if cc:
        print_ccsds(cc, extra, compiler, compiler_header)
    if sp:
        print_new("Simple packing (grid_simple)", sp, compiler, compiler_header)
    if sc:
        print_new(
            "Spectral complex packing (spectral_complex)", sc, compiler, compiler_header
        )
    if failures:
        sys.exit(1)


def print_ccsds(cc, extra, compiler, compiler_header):

    print("CCSDS (grid_ccsds)\n")
    print(
        f"| Call |{compiler_header[0]} Legacy MiB/s | Legacy Mvalues/s | Search MiB/s | Search Mvalues/s | Speed-up |"
        " Estimate MiB/s | Estimate Mvalues/s | Speed-up |"
    )
    print(f"|---|{compiler_header[1]}---|---|---|---|---|---|---|---|")
    for call in CALLS:
        legacy, search, estimate = (
            cc["legacy"][call],
            cc["search"][call],
            cc["estimate"][call],
        )
        est = (
            f"{cell(estimate)} | {estimate[0] / legacy[0]:.1f}×"
            if "set" in call
            else "— | — | —"
        )
        print(
            f"| `{call}` |{compiler} {cell(legacy)} | {cell(search)} | {search[0] / legacy[0]:.1f}× | {est} |"
        )
    print(f"\nEstimate writes {extra:+.3f} % bytes against Search.\n")


def print_new(title, results, compiler, compiler_header):
    print(f"{title}\n")
    print(
        f"| Call |{compiler_header[0]} Legacy MiB/s | Legacy Mvalues/s | New MiB/s | New Mvalues/s | Speed-up |"
    )
    print(f"|---|{compiler_header[1]}---|---|---|---|---|")
    for call in CALLS:
        legacy, new = results["legacy"][call], results["new"][call]
        print(
            f"| `{call}` |{compiler} {cell(legacy)} | {cell(new)} | {new[0] / legacy[0]:.1f}× |"
        )
    print()


if __name__ == "__main__":
    main()
