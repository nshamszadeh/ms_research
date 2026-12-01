#!/usr/bin/env python3
"""Claude Code hook: record AI use in the thesis repositories.

Registered in ~/.claude/settings.json for SessionStart, UserPromptSubmit,
PostToolUse (Edit|Write|NotebookEdit|MultiEdit|Bash) and SessionEnd. Each
event appends one JSON line to

    ms_research/ai_usage_logs/raw/<local date>.jsonl

Only sessions whose working directory is under RESEARCH_ROOT are logged.
Model and Claude Code version are read from the session transcript, which
records them on every entry. The hook never blocks Claude Code: any error is
swallowed and it always exits 0.
"""
import datetime
import fcntl
import json
import os
import sys

RESEARCH_ROOT = "/home/spacebar/school/psu/research"
LOG_DIR = os.environ.get("AI_USAGE_LOG_DIR") or os.path.join(
    RESEARCH_ROOT, "ms_research", "ai_usage_logs", "raw")  # env var: tests only
FILE_TOOLS = ("Edit", "Write", "NotebookEdit", "MultiEdit")
MAX_TEXT = 20000      # cap on a logged prompt
MAX_COMMAND = 4000    # cap on a logged shell command
TAIL_BYTES = 512 * 1024


def model_and_version(transcript_path):
    """Latest model and Claude Code version recorded in the transcript."""
    model = version = None
    try:
        with open(transcript_path, "rb") as f:
            f.seek(0, os.SEEK_END)
            f.seek(max(0, f.tell() - TAIL_BYTES))
            lines = f.read().decode("utf-8", "replace").splitlines()
    except (OSError, TypeError):
        return None, None
    for line in reversed(lines):
        try:
            e = json.loads(line)
        except ValueError:
            continue
        if version is None and e.get("version"):
            version = e["version"]
        m = e.get("message")
        if model is None and isinstance(m, dict) and m.get("model"):
            model = m["model"]
        if model and version:
            break
    return model, version


def build_record(data):
    now = datetime.datetime.now().astimezone()
    event = data.get("hook_event_name")
    rec = {
        "time": now.isoformat(timespec="seconds"),
        "event": event,
        "session": data.get("session_id"),
        "cwd": data.get("cwd"),
    }
    if data.get("agent_id"):
        rec["subagent"] = data.get("agent_type") or data.get("agent_id")
    rec["model"], rec["claude_code_version"] = model_and_version(data.get("transcript_path"))

    if event == "UserPromptSubmit":
        prompt = data.get("prompt") or ""
        rec["prompt"] = prompt[:MAX_TEXT]
        if len(prompt) > MAX_TEXT:
            rec["prompt_truncated_from"] = len(prompt)
    elif event == "PostToolUse":
        tool = data.get("tool_name")
        ti = data.get("tool_input") or {}
        rec["tool"] = tool
        if tool in FILE_TOOLS:
            rec["file"] = ti.get("file_path") or ti.get("notebook_path")
            if tool == "Edit":
                rec["old_chars"] = len(ti.get("old_string") or "")
                rec["new_chars"] = len(ti.get("new_string") or "")
                if ti.get("replace_all"):
                    rec["replace_all"] = True
            elif tool == "Write":
                rec["chars"] = len(ti.get("content") or "")
        elif tool == "Bash":
            cmd = ti.get("command") or ""
            rec["command"] = cmd[:MAX_COMMAND]
            if ti.get("description"):
                rec["description"] = ti["description"]
    elif event == "SessionStart":
        rec["source"] = data.get("source")
        if data.get("model"):
            rec["model_at_start"] = data.get("model")
    elif event == "SessionEnd":
        rec["reason"] = data.get("reason")
    return now, rec


def main():
    data = json.load(sys.stdin)
    cwd = data.get("cwd") or os.getcwd()
    if not (cwd == RESEARCH_ROOT or cwd.startswith(RESEARCH_ROOT + "/")):
        return
    now, rec = build_record(data)
    os.makedirs(LOG_DIR, exist_ok=True)
    path = os.path.join(LOG_DIR, now.strftime("%Y-%m-%d") + ".jsonl")
    with open(path, "a", encoding="utf-8") as f:
        fcntl.flock(f, fcntl.LOCK_EX)
        f.write(json.dumps(rec, ensure_ascii=False) + "\n")
        fcntl.flock(f, fcntl.LOCK_UN)


if __name__ == "__main__":
    try:
        main()
    except Exception:  # logging must never interrupt the session
        pass
    sys.exit(0)
