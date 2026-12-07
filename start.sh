#!/usr/bin/env bash
# ─────────────────────────────────────────────────────────────
# Library Management System — Quick Start Script
# Usage: bash start.sh
# ─────────────────────────────────────────────────────────────
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

# ── Credentials (edit these or export them before running) ──
: "${LIBRARY_DB_USER:?Please export LIBRARY_DB_USER before running start.sh}"
: "${LIBRARY_DB_PASSWORD:?Please export LIBRARY_DB_PASSWORD before running start.sh}"

# ── Kill any old Flask instance on port 5000 ────────────────
if lsof -ti:5000 >/dev/null 2>&1; then
  echo "Stopping existing process on port 5000..."
  kill "$(lsof -ti:5000)" 2>/dev/null || true
  sleep 1
fi

# ── Start Flask ──────────────────────────────────────────────
echo "Starting Library Management System..."
echo "  DB User    : $LIBRARY_DB_USER"
echo "  DB Name    : library_db"
echo "  Dashboard  : http://127.0.0.1:5000"
echo ""

.venv/bin/flask --app api run --host=127.0.0.1 --port=5000
