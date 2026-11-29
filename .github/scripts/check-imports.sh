#!/usr/bin/env bash
# Fails unless the given executable imports only DLLs that ship with Windows: no Qt*.dll, no
# lib*.dll (libgcc, libstdc++, libwinpthread, ...) and nothing missing from the system directory.
# Run it in an MSYS2 shell, which provides objdump and cygpath.
# Usage: check-imports.sh <executable>
set -euo pipefail

exe=${1:?usage: check-imports.sh <executable>}
system_dir=$(cygpath -S)

mapfile -t dlls < <(objdump -p "$exe" | sed -n 's/^[[:space:]]*DLL Name:[[:space:]]*//p' | tr -d '\r')
if [[ ${#dlls[@]} -eq 0 ]]; then
    echo "No DLL imports found in $exe; is it a PE executable?"
    exit 1
fi

echo "DLLs imported by $exe:"
status=0
for dll in "${dlls[@]}"; do
    name=${dll,,}
    if [[ $name == qt* || $name == lib* ]]; then
        echo "  $dll    <-- Qt or MinGW runtime DLL"
        status=1
    elif [[ $name == api-ms-win-* || -f "$system_dir/$dll" ]]; then
        echo "  $dll"
    else
        echo "  $dll    <-- not in $system_dir"
        status=1
    fi
done

if [[ $status -ne 0 ]]; then
    echo "FAIL: $exe depends on DLLs that are not part of Windows."
else
    echo "OK: $exe imports only Windows system DLLs."
fi
exit $status
