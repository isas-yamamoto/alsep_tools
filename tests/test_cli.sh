#!/bin/sh
# Smoke test: every tool must fail cleanly (no crash) on malformed input.
set -u

top_builddir=${top_builddir:-..}
tmpdir=$(mktemp -d)
trap 'rm -rf "$tmpdir"' EXIT

: > "$tmpdir/empty"
printf '0123456789abcdefghij' > "$tmpdir/short"
mkdir "$tmpdir/dir"

# Exit statuses 129-192 mean the process was killed by a signal
# (SIGSEGV, SIGABRT, ...). Tools that "return -1" exit with 255, which is
# a normal error exit.
is_crash() {
  [ "$1" -gt 128 ] && [ "$1" -le 192 ]
}

fail=0
for tool in csv/pse2csv csv/wth2csv csv/wtn2csv \
            info/pseinfo info/wthinfo info/wtninfo; do
  for input in empty short dir nonexistent; do
    "$top_builddir/$tool" "$tmpdir/$input" >/dev/null 2>&1
    rc=$?
    if is_crash "$rc"; then
      echo "FAIL: $tool $input (exit $rc)"
      fail=1
    fi
  done
done

for tool in pgcopy/pse2pgcopy pgcopy/wth2pgcopy pgcopy/wtn2pgcopy \
            pgcopy/wtn2pgcopy_lsg; do
  for input in empty short dir nonexistent; do
    "$top_builddir/$tool" 1 "$tmpdir/$input" >/dev/null 2>&1
    rc=$?
    if is_crash "$rc"; then
      echo "FAIL: $tool $input (exit $rc)"
      fail=1
    fi
  done
done

exit $fail
