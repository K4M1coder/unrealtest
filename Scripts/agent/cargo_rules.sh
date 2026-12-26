#!/bin/sh
# Cargo by KitBash comes compiled, without the rule files the build asks for ("Could not find definition for module 'KitBash3dUsdTools'").
# Puts them beside it, marked as already compiled; does nothing when they are there or when Cargo is not. An update of Cargo may take
# them away: build.sh calls this first (T283).
plugin="${CARGO_PLUGIN:-/c/Program Files/Epic Games/UE_5.9/Engine/Plugins/Marketplace/Cargo}"
[ -f "$plugin/Cargo.uplugin" ] || exit 0
for module in KitBash3dUsdTools KitBash3dUsdImporter; do
  rules="$plugin/Source/$module/$module.Build.cs"
  [ -f "$rules" ] && continue
  mkdir -p "$plugin/Source/$module" || exit 1
  cat > "$rules" <<EOF || exit 1
// Added by UnrealMCPTest (Scripts/agent/cargo_rules.sh): the module comes compiled, its sources are not given.
using UnrealBuildTool;

public class $module : ModuleRules
{
	public $module(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.NoPCHs;
		bUsePrecompiled = true;
	}
}
EOF
  echo "cargo: rules of $module added"
done
