#!/bin/bash
# Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
# with the additional terms under its section 7 that NOTICE.md sets out.

# Every bundle the build made passes macOS's strict check of its signature, every architecture
# of it: as it lies in the build folder, and as a copy taken out of a tar file, the way CI keeps
# the bundles (.github/workflows/build.yml) and scripts/install-local.sh copies them. Only the
# VST3 used to: the Audio Unit, the CLAP and the standalone app carried the linker's signature
# alone, and failed with "code has no resources but signature indicates they must be present".
#
#   Tests/signature-test.sh <scratch folder> <bundle>...
#
# A bundle named that was not built is said and skipped; at least one must be there. The tar file
# and its copy go in a folder of their own inside the scratch folder, and that is all it deletes.
set -uo pipefail
GIVEN="$1"; shift
mkdir -p "$GIVEN" && GIVEN="$(cd "$GIVEN" && pwd)" || { echo "FAIL  the scratch folder could not be made"; exit 1; }
WORK="$GIVEN/cnoidal-signature-test"
rm -rf "$WORK"; mkdir -p "$WORK/copy"
FAILURES=0; CHECKED=0

verify() {      # <bundle> <what it is>
    local out
    if out="$(codesign --verify --strict --all-architectures --verbose=2 "$1" 2>&1)"; then
        echo "ok    $2"
    else
        echo "FAIL  $2: $(printf '%s' "$out" | tr '\n' ' ')"
        FAILURES=$((FAILURES + 1))
    fi
}

BUILT=()
for bundle in "$@"; do
    if [ ! -e "$bundle" ]; then
        echo "skip  $(basename "$bundle") (not built)"
        continue
    fi
    CHECKED=$((CHECKED + 1))
    verify "$bundle" "$(basename "$bundle"), as built"
    BUILT+=("$bundle")
done
[ "$CHECKED" -gt 0 ] || { echo "FAIL  none of the bundles named was built"; exit 1; }

# the same bundles, packed and unpacked as CI packs them (a tar file keeps what a zip would lose)
i=0
for bundle in "${BUILT[@]}"; do
    i=$((i + 1))
    tar -C "$(dirname "$bundle")" -czf "$WORK/$i.tar.gz" "$(basename "$bundle")" \
        && mkdir -p "$WORK/copy/$i" && tar -C "$WORK/copy/$i" -xzf "$WORK/$i.tar.gz" \
        || { echo "FAIL  $(basename "$bundle") could not be packed and unpacked"; FAILURES=$((FAILURES + 1)); continue; }
    verify "$WORK/copy/$i/$(basename "$bundle")" "$(basename "$bundle"), out of a tar file"
done

rm -rf "$WORK"
echo "$CHECKED bundle(s) checked, $FAILURES failure(s)"
[ "$FAILURES" = 0 ]
