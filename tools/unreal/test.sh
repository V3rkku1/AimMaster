#!/bin/sh
# Bends a made-up character into the game's skeleton, then imports a map, a sound and a mesh out of CUE4Parse's own packaged Unreal 5.8 project. $1: where to clone it to
set -e
cd "$(dirname "$0")"
dotnet run -- --selftest
git init -q "$1" && git -C "$1" fetch -q --depth 1 https://github.com/FabianFG/CUE4Parse ac8482f23c91523823581990b7c150f9830c8301 && git -C "$1" checkout -q FETCH_HEAD
# version, key, then: another shot sound, rifle, player
got=$(printf '%s\n' 5.8 0x435545345061727365466978747572654145534b657930313233343536373839 1 SW_Inline 1 3 SM_Nanite 1 5 SK_Fixture 1 6 Instancing 1 '' | dotnet run -- "$1/CUE4Parse.Tests/Fixtures/UE5_8/IoStore/Tagged" 2>&1) || true
for want in "Reading Streaming_Sublevel" "Shot sound: SW_Inline" "gun.glb: 2042 triangles" "SK_Fixture is no player" "map.glb: 42 triangles, 1 materials, 21 meshes"; do
  echo "$got" | grep -q "$want" || { echo "wanted '$want', got: $got"; exit 1; }
done
echo "UnrealImport: ok"
