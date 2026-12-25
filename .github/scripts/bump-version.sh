#!/usr/bin/env bash
# Raises the version in the VERSION file and prints the new one. Usage: bump-version.sh patch|minor|major
set -euo pipefail
current=$(tr -d '[:space:]' < VERSION)
[[ $current =~ ^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)$ ]] || { echo "VERSION is not X.Y.Z: $current" >&2; exit 1; }
major=${BASH_REMATCH[1]} minor=${BASH_REMATCH[2]} patch=${BASH_REMATCH[3]}
case "${1:-}" in
  major) next=$((major + 1)).0.0 ;;
  minor) next=$major.$((minor + 1)).0 ;;
  patch) next=$major.$minor.$((patch + 1)) ;;
  *) echo "usage: $0 patch|minor|major" >&2; exit 1 ;;
esac
echo "$next" > VERSION
echo "$next"
