# Builds the release zip from the current mod and world: bash build.sh <version>
set -e; cd "$(dirname "$0")"; V=${1:-test}; rm -f pack/dinput8.dll; mkdir -p pack
cp ../prototype/out/dinput8.dll install.ps1 install.bat uninstall.bat pack/; cp ../LICENSE pack/LICENSE.txt; cp ../INSTALL.md pack/README.txt
(cd ../apworld && python build.py ../release/pack)
python - "$V" <<'P'
import sys, zipfile, os
z = zipfile.ZipFile(f"QuantumConundrum-Archipelago-{sys.argv[1]}.zip", "w", zipfile.ZIP_DEFLATED)
for n in sorted(os.listdir("pack")): z.write("pack/" + n, n)
z.close(); print(z.filename, sorted(os.listdir("pack")))
P
