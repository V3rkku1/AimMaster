#!/bin/sh
# Bends a made-up character into the game's skeleton, then imports a map, a sound and a mesh out of CUE4Parse's own packaged Unreal 5.8 project. $1: where to clone it to
set -e
cd "$(dirname "$0")"
dotnet run -- --selftest
git init -q "$1" && git -C "$1" fetch -q --depth 1 https://github.com/FabianFG/CUE4Parse ac8482f23c91523823581990b7c150f9830c8301 && git -C "$1" checkout -q FETCH_HEAD
# version, key, then: another shot sound, rifle, a skin on it, one that is none, pistol, knife, reload sound, player, map
got=$(printf '%b\n' 5.8 0x435545345061727365466978747572654145534b657930313233343536373839 'list\t0\tSW_Inline' 'take\t0\t0' 'list\t4\tSM_Nanite' 'take\t4\t0' 'skins\t4\tT_BGRA8' 'skin\t4\t0' 'skins\t4\tMPC_' 'pic\t4\t0' 'skin\t4\t0' 'list\t6\tSM_Nanite' 'take\t6\t0' 'list\t7\tSM_Nanite' 'take\t7\t0' 'list\t2\tSW_Inline' 'take\t2\t0' 'list\t8\tSK_Fixture' 'take\t8\t0' 'list\t9\tInstancing' 'take\t9\t0' | dotnet run -- "$1/CUE4Parse.Tests/Fixtures/UE5_8/IoStore/Tagged" 2>&1) || true
for want in "Reading Streaming_Sublevel" "SW_Inline" "gun.glb: 2042 triangles" "SM_Nanite in T_BGRA8" "items" "pic.0.-1" "MPC_Fixture has no color" "pistol.glb: 2042" "knife.glb: 2042" "2.SW_Inline" "SK_Fixture is no player" "map.glb: 42 triangles, 1 materials, 21 meshes"; do
  echo "$got" | grep -q "$want" || { echo "wanted '$want', got: $got"; exit 1; }
done
echo "UnrealImport: ok"
