#!/bin/sh
# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0
#
# The compiler $ECPACK_TEST_CXX with the messages of icc: it only warns about an option it does not support
# (-fecpack-no-such-option), and here on every call about another one
echo "icpc: command line warning #10148: option '-fecpack-flag-probes-test' not supported" >&2
for arg; do
    shift
    if [ "$arg" = -fecpack-no-such-option ]; then
        echo "icpc: command line warning #10148: option '$arg' not supported" >&2
    else
        set -- "$@" "$arg"
    fi
done
exec "$ECPACK_TEST_CXX" "$@"
