"""Check the reported firmware image and its memory figures in a local build."""
import hashlib
from pathlib import Path
import subprocess
import sys
import xml.etree.ElementTree as ET

root = Path(sys.argv[1] if len(sys.argv) > 1 else ".").resolve()
out = root / "SpaceDuel24.X/dist/default/production"
base = "628f40f00091fe785bdd2112bb4a6081c1af400f"
expected = "e6a108f12b6842438516be70297297cb2f2ca03c3f5f9e7af690b3832d9718db"
subprocess.run(["git", "diff", "--exit-code", "--quiet", base, "--", "code"], cwd=root, check=True)
image = (out / "SpaceDuel24.X.production.hex").read_bytes()
digest = hashlib.sha256(image).hexdigest()
print("SHA-256", digest)
if digest != expected:
    sys.exit("Different image. Review source and build settings before using this record.")
lines = image.splitlines()
for n, line in enumerate(lines, 1):
    record = bytes.fromhex(line[1:].decode("ascii"))
    if line[:1] != b":" or len(record) != record[0] + 5 or sum(record) % 256:
        sys.exit(f"Invalid Intel HEX record {n}")
if lines[-1].upper() != b":00000001FF":
    sys.exit("Missing end-of-file record")
print(len(lines), "valid Intel HEX records")
for memory in ET.parse(out / "memoryfile.xml").iter("memory"):
    used = int(memory.findtext("used"))
    size = int(memory.findtext("length"))
    if used + int(memory.findtext("free")) != size:
        sys.exit("Bad memory totals")
    print(memory.get("name"), used, "/", size, f"{used / size:.2%}")
