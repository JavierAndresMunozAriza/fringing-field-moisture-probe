#!/usr/bin/env bash
# PreToolUse hook (Bash): block `git commit` calls that would skip the gga pre-commit hook.
set -u

input=$(cat)
cmd=$(printf '%s' "$input" | python3 -I -c 'import json,sys; print(json.load(sys.stdin).get("tool_input",{}).get("command",""))' 2>/dev/null) || cmd="$input"

# Inspect only each `git ... commit ...` segment, up to the next ; & | separator.
segments=$(printf '%s' "$cmd" | grep -oE 'git[^;&|]*[[:space:]]commit([[:space:]][^;&|]*)?')
[ -z "$segments" ] && exit 0

if printf '%s\n' "$segments" | grep -Eq -- '--no-verify|core\.hooksPath|(^|[[:space:]])-[a-zA-Z]*n[a-zA-Z]*([[:space:]]|$)'; then
  echo "Blocked: this git commit would skip the gga pre-commit hook (--no-verify, -n, or core.hooksPath). Remove it and let gga review the staged code." >&2
  exit 2
fi
exit 0
