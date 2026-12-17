#!/bin/sh
set -eu

cd "$(dirname "$0")/.."

if [ ! -f build/subsdk9 ]; then
    echo "build/subsdk9 is missing; run make first" >&2
    exit 1
fi

mod="Xbox A Jump Confirm"
rm -rf release
mkdir -p "release/$mod/exefs" "release/$mod/romfs"
cp build/subsdk9 "release/$mod/exefs/subsdk9"
cp romfs/xac.ini "release/$mod/romfs/xac.ini"
cp README.md "release/$mod/README.md"
cp README.en.md "release/$mod/README.en.md"
cp CHANGELOG.md "release/$mod/CHANGELOG.md"
cp LICENSE "release/$mod/LICENSE"
cp THIRD_PARTY_NOTICES.md "release/$mod/THIRD_PARTY_NOTICES.md"
cp VERIFICATION.md "release/$mod/VERIFICATION.md"
cp STEAMDECK_TESTING.md "release/$mod/STEAMDECK_TESTING.md"

python3 - "$mod" <<'PY'
import hashlib
import sys
import zipfile
from pathlib import Path

name = sys.argv[1]
root = Path('release')
archive_path = root / 'Xbox-A-Jump-Confirm.zip'
with zipfile.ZipFile(archive_path, 'w', zipfile.ZIP_DEFLATED) as archive:
    for path in sorted((root / name).rglob('*')):
        if path.is_file():
            archive.write(path, Path(name) / path.relative_to(root / name))
digest = hashlib.sha256(archive_path.read_bytes()).hexdigest()
(archive_path.parent / (archive_path.name + '.sha256')).write_text(f'{digest}  {archive_path.name}\n')
print(archive_path)
print(digest)
PY
