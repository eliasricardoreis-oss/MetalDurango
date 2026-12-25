#!/usr/bin/env bash
set -u
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
OUT="$ROOT/diagnostics"
mkdir -p "$OUT"
REPORT="$OUT/relatorio.txt"
: > "$REPORT"
exec > >(tee -a "$REPORT") 2>&1

echo "MetalDurango - diagnostico automatizado"
echo "Data UTC: $(date -u '+%Y-%m-%dT%H:%M:%SZ')"
echo "Commit: $(git rev-parse --short HEAD 2>/dev/null || echo 'sem git')"
echo
echo '== Ambiente =='
uname -a
gcc --version | head -1 || true

echo
echo '== Compilando teste D3D =='
if gcc -O2 -w testes/d3d_host.c -lm -o "$OUT/d3d_host"; then
  if "$OUT/d3d_host" > "$OUT/d3d_host.log" 2>&1; then
    echo 'D3D_HOST: PASS'
    cat "$OUT/d3d_host.log"
  else
    rc=$?; echo "D3D_HOST: FAIL (exit $rc)"; cat "$OUT/d3d_host.log"
    exit 1
  fi
else
  echo 'D3D_HOST: COMPILATION FAILED'
  exit 1
fi

echo
echo '== Compilando teste Xbox host =='
if gcc -O2 -w testes/xbox_host.c -lm -o "$OUT/xbox_host"; then
  echo 'XBOX_HOST: compilacao PASS'
  echo 'XBOX_HOST: runtime depende de um executavel guest valido; nao executado automaticamente.'
else
  echo 'XBOX_HOST: compilacao FAIL'
  exit 1
fi

echo
echo '== Checagens estaticas =='
for f in app.m d3d.h pe.h win_winrt.c; do
  test -s "$f" || { echo "Arquivo ausente/vazio: $f"; exit 1; }
  echo "OK: $f"
done

echo
echo 'RESULTADO: diagnosticos host concluidos. Isso nao certifica boot completo do Roblox nem build IPA.'
