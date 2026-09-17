#!/usr/bin/env python3
"""Read-only Conversation ESAA topics snapshot for the eclock widget."""

from __future__ import annotations

import json
import os
import sys
from collections import Counter
from pathlib import Path
from typing import Any


ACTIVE_STATUSES = frozenset({"active", "open", "in_progress", "running"})
COMPLETED_STATUSES = frozenset({"completed", "done", "closed"})


def resolve_conversation_dir(arg: str | None = None) -> Path | None:
    """Locate a `.conversation-esaa` directory.

    Accepts:
    - path to `.conversation-esaa`
    - workspace root that contains `.conversation-esaa`
    - env `ECLOCK_CONVERSATION_ROOT` (same rules)
    - `$HOME/.conversation-esaa` as last resort
    """
    candidates: list[Path] = []
    if arg:
        candidates.append(Path(arg).expanduser())
    env = os.environ.get("ECLOCK_CONVERSATION_ROOT", "").strip()
    if env:
        candidates.append(Path(env).expanduser())
    home = Path.home() / ".conversation-esaa"
    candidates.append(home)

    for raw in candidates:
        if not raw:
            continue
        if raw.is_dir() and raw.name == ".conversation-esaa":
            return raw.resolve()
        nested = raw / ".conversation-esaa"
        if nested.is_dir():
            return nested.resolve()
    return None


def load_topics(conversation_dir: Path) -> tuple[list[dict[str, Any]], dict[str, Any]]:
    path = conversation_dir / "topics.json"
    if not path.is_file():
        return [], {"error": f"topics.json ausente em {conversation_dir}"}
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        return [], {"error": f"falha ao ler topics.json: {exc}"}
    topics = data.get("topics") if isinstance(data, dict) else None
    if not isinstance(topics, list):
        return [], {"error": "topics.json sem lista 'topics'"}
    meta = {
        "workspace_root": data.get("workspace_root") or str(conversation_dir.parent),
        "updated": data.get("updated") or "",
        "schema_version": data.get("schema_version") or "",
    }
    return [t for t in topics if isinstance(t, dict)], meta


def status_bucket(status: str | None) -> str:
    s = (status or "").strip().lower()
    if s in ACTIVE_STATUSES:
        return "active"
    if s in COMPLETED_STATUSES:
        return "done"
    if not s:
        return "unknown"
    return s


def sort_topics(topics: list[dict[str, Any]]) -> list[dict[str, Any]]:
    def key(item: dict[str, Any]) -> tuple:
        bucket = status_bucket(item.get("status"))
        # active first, then unknown, then done
        rank = 0 if bucket == "active" else 1 if bucket != "done" else 2
        last = str(item.get("last_ts") or item.get("created_ts") or "")
        return (rank, last)

    # reverse chronological within rank: use negative by sorting reverse on last
    ordered = sorted(topics, key=key)
    # Within same rank, prefer newest last_ts — re-sort stable groups
    active = [t for t in ordered if status_bucket(t.get("status")) == "active"]
    other = [
        t
        for t in ordered
        if status_bucket(t.get("status")) not in ("active", "done")
    ]
    done = [t for t in ordered if status_bucket(t.get("status")) == "done"]
    active.sort(key=lambda t: str(t.get("last_ts") or ""), reverse=True)
    other.sort(key=lambda t: str(t.get("last_ts") or ""), reverse=True)
    done.sort(key=lambda t: str(t.get("last_ts") or ""), reverse=True)
    return active + other + done


def truncate(text: str, width: int) -> str:
    text = " ".join((text or "").split())
    if width <= 0 or len(text) <= width:
        return text
    if width <= 1:
        return text[:width]
    return text[: width - 1] + "…"


def short_status(status: str | None) -> str:
    bucket = status_bucket(status)
    if bucket == "active":
        return "act"
    if bucket == "done":
        return "done"
    raw = (status or "?").strip()
    return raw[:6] if raw else "?"


def render_topics(
    topics: list[dict[str, Any]],
    meta: dict[str, Any],
    *,
    max_items: int = 12,
    title_width: int = 42,
) -> str:
    if meta.get("error"):
        return str(meta["error"]) + "\n"

    counts = Counter(status_bucket(t.get("status")) for t in topics)
    workspace = meta.get("workspace_root") or "?"
    # Prefer compact home display
    home = str(Path.home())
    if workspace.startswith(home):
        workspace_disp = "~" + workspace[len(home) :]
    else:
        workspace_disp = workspace

    lines = [
        f"via: {workspace_disp}",
        f"n:{len(topics)} · act:{counts.get('active', 0)} · done:{counts.get('done', 0)}",
    ]
    updated = meta.get("updated") or ""
    if updated:
        # keep date/time short if ISO-like
        lines.append(f"upd: {updated[:19]}")

    if not topics:
        lines.append("(sem tópicos)")
        return "\n".join(lines) + "\n"

    lines.append("")
    for item in sort_topics(topics)[:max_items]:
        tid = str(item.get("id") or "?")
        st = short_status(item.get("status"))
        title = truncate(str(item.get("title") or "(sem título)"), title_width)
        lines.append(f"{tid} · {st}")
        lines.append(f"  {title}")

    remaining = len(topics) - max_items
    if remaining > 0:
        lines.append(f"… +{remaining} tópicos")

    return "\n".join(lines) + "\n"


def main(argv: list[str] | None = None) -> int:
    args = list(sys.argv[1:] if argv is None else argv)
    path_arg = args[0] if args else None
    conv = resolve_conversation_dir(path_arg)
    if conv is None:
        print("Nenhum .conversation-esaa encontrado.")
        print("Dicas:")
        print("  eclock-topics /caminho/do/workspace")
        print("  eclock-topics /caminho/.conversation-esaa")
        print("  export ECLOCK_CONVERSATION_ROOT=~")
        return 0
    topics, meta = load_topics(conv)
    if "error" in meta and not topics:
        print(meta["error"])
        return 0
    # Ensure workspace in meta when loaded
    if not meta.get("workspace_root"):
        meta["workspace_root"] = str(conv.parent)
    sys.stdout.write(render_topics(topics, meta))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
