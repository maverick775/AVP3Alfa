#!/usr/bin/env bash
# Clona la referencia de comportamiento (LTS) por SHA completo, en solo lectura,
# en reference/ (ignorado por git). Nunca hace push ni crea ramas en el LTS.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
# shellcheck disable=SC1091
source "$ROOT/docs/referencia/LTS_REF.env"
DEST="$ROOT/reference/avp-2sim"
if [ ! -d "$DEST/.git" ]; then
  git clone --filter=blob:none --no-checkout "$LTS_URL" "$DEST"
fi
git -C "$DEST" fetch --depth 1 origin "$LTS_SHA"
git -C "$DEST" -c advice.detachedHead=false checkout --detach "$LTS_SHA"
git -C "$DEST" remote set-url --push origin DISABLED
GL=$(git -C "$DEST" ls-tree HEAD src/lib/AVPxGPRS_SIM900 | awk '{print $3}')
echo "LTS en $LTS_SHA; gitlink AVPxGPRS_SIM900 = $GL (esperado $LTS_SUBMODULE_SHA)"
[ "$GL" = "$LTS_SUBMODULE_SHA" ] || { echo "Gitlink distinto del registrado"; exit 1; }
