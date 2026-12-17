#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT INT TERM
"${CC:-cc}" -std=gnu11 -Wall -Werror -DBCM4360_EMU -I. -Iopen/include \
	tests/rx-batch.c open/core/frames.c open/core/rx.c -o "$tmp/test"
"$tmp/test"
