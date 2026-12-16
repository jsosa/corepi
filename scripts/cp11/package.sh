#!/usr/bin/env bash
export LEGACY_CP11=1
exec bash "$(dirname "$0")/../../build/package.sh" "$@"
