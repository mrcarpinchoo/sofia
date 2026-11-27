#!/usr/bin/env bash
# Regenerates every result and figure used in Section IV (see README.md).
set -e
cd "$(dirname "$0")/.."
python3 scripts/kinematics_matlab_port.py > /dev/null
node scripts/html_module_tests.js > /dev/null
bash scripts/firmware_host_test/build_and_run.sh
python3 scripts/audit_html_storage.py > /dev/null
python3 scripts/kicad_analysis.py > /dev/null
python3 scripts/make_plots.py
echo "done"
