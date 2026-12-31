#!/bin/sh
# Imports a map and a mesh out of CUE4Parse's own packaged Unreal 5.8 project. $1: where to clone it to (its licence files are used by the release)
set -e
cd "$(dirname "$0")"
git init -q "$1" && git -C "$1" fetch -q --depth 1 https://github.com/FabianFG/CUE4Parse ac8482f23c91523823581990b7c150f9830c8301 && git -C "$1" checkout -q FETCH_HEAD
T=$1/CUE4Parse.Tests/Fixtures/UE5_8/IoStore/Tagged
try() { got=$(dotnet run -- "$T" UE5_8 "$1" --key 0x435545345061727365466978747572654145534b657930313233343536373839 2>&1) || true; echo "$got" | grep -q "$2" || { echo "$1: wanted '$2', got: $got"; exit 1; }; }
try Maps/Instancing "42 triangles, 1 materials, 21 meshes"
try Maps/Streaming "Reading Streaming_Sublevel"
try SM_Nanite "gun.glb: 2042 triangles"
try T_BC1 "not a map, a mesh or a blueprint"
echo "UnrealImport: ok"
