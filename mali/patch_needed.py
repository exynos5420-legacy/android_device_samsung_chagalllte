#!/usr/bin/env python
# Copy an ELF, renaming one DT_NEEDED string in place (same length).
# usage: patch_needed.py <in> <out> <old> <new>
import sys
src, dst, old, new = sys.argv[1:5]
if len(old) != len(new):
    sys.exit("names must have the same length")
data = open(src, "rb").read()
key = b"\0" + old.encode() + b"\0"
if data.count(key) != 1:
    sys.exit("%s: %r found %d times" % (src, old, data.count(key)))
data = data.replace(key, b"\0" + new.encode() + b"\0")
open(dst, "wb").write(data)
