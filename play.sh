#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/build"
exec ./KarateChamp "$@"
