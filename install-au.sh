#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
exec bash libs/PluginKit/scripts/install-au.sh "build/DistInterleave_artefacts/Release/AU/DistInterleave.component" "$@"
