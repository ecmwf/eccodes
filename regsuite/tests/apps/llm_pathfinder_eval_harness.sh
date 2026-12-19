#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# DESCRIPTION: Usage of ecCodes by https://github.com/ecmwf/llm-pathfinder-eval-harness
# REQUIRES: network flock
# The usage is replicated in apps/llm_pathfinder_eval_harness.cc (C API).

. ./include
. ./apps/apps.inc

apps_run_cc llm_pathfinder_eval_harness
