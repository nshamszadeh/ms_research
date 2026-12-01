#!/usr/bin/env python3
"""Rebuild AI-usage records from Claude Code session transcripts.

Reads every transcript for sessions started under the research folder
(~/.claude/projects/-home-spacebar-school-psu-research*/*.jsonl) and writes,
for each local date that has activity,

    raw/<date>.transcript.jsonl   one record per prompt, file edit, shell
                                  command or subagent launch (same fields
                                  as the live hook's records, plus "source")

and, if it does not exist yet,

    <date>.md                     an automatically generated daily log

Existing <date>.md files are never overwritten, so hand-written summaries
are safe. raw/<date>.transcript.jsonl is regenerated on every run and is
deterministic. Claude Code deletes transcripts after cleanupPeriodDays
(30 by default), so run this before they expire.

Usage: python3 extract_transcripts.py [--projects-dir DIR] [--tz ZONE]
"""
import argparse
import collections
import datetime
import glob
import json
import os
from zoneinfo import ZoneInfo

HERE = os.path.dirname(os.path.abspath(__file__))
LOG_ROOT = os.path.dirname(HERE)
RAW_DIR = os.path.join(LOG_ROOT, "raw")
FILE_TOOLS = ("Edit", "Write", "NotebookEdit", "MultiEdit")
SKIP_PREFIXES = ("<command-", "<local-command", "<system-reminder>", "Caveat:")


def user_text(entry):
    """Text the person typed, or None for tool results and system entries."""
    if entry.get("type") != "user" or entry.get("isMeta"):
        return None
    m = entry.get("message")
    if not isinstance(m, dict) or m.get("role") != "user":
        return None
    c = m.get("content")
    if isinstance(c, str):
        text = c
    elif isinstance(c, list):
        if any(isinstance(p, dict) and p.get("type") == "tool_result" for p in c):
            return None
        text = "\n".join(p.get("text", "") for p in c
                         if isinstance(p, dict) and p.get("type") == "text")
    else:
        return None
    text = text.strip()
    if not text or text.startswith(SKIP_PREFIXES):
        return None
    return text


def records_from(path, tz):
    session = os.path.splitext(os.path.basename(path))[0]
    version = None
    model = None
    for line in open(path, encoding="utf-8", errors="replace"):
        try:
            e = json.loads(line)
        except ValueError:
            continue
        version = e.get("version") or version
        m = e.get("message")
        if isinstance(m, dict) and m.get("model"):
            model = m["model"]
        ts = e.get("timestamp")
        if not ts:
            continue
        t = datetime.datetime.fromisoformat(ts.replace("Z", "+00:00")).astimezone(tz)
        base = {"time": t.isoformat(timespec="seconds"), "session": session,
                "cwd": e.get("cwd"), "model": model,
                "claude_code_version": version, "source": "transcript"}
        if e.get("isSidechain"):
            base["subagent"] = True

        text = user_text(e)
        if text is not None:
            yield t, dict(base, event="UserPromptSubmit", prompt=text)
            continue
        if e.get("type") != "assistant" or not isinstance(m, dict):
            continue
        for part in m.get("content") or []:
            if not isinstance(part, dict) or part.get("type") != "tool_use":
                continue
            tool, ti = part.get("name"), part.get("input") or {}
            rec = dict(base, event="PostToolUse", tool=tool)
            if tool in FILE_TOOLS:
                rec["file"] = ti.get("file_path") or ti.get("notebook_path")
                if tool == "Edit":
                    rec["old_chars"] = len(ti.get("old_string") or "")
                    rec["new_chars"] = len(ti.get("new_string") or "")
                elif tool == "Write":
                    rec["chars"] = len(ti.get("content") or "")
            elif tool == "Bash":
                rec["command"] = (ti.get("command") or "")[:4000]
                if ti.get("description"):
                    rec["description"] = ti["description"]
            elif tool in ("Agent", "Task"):
                rec["agent_description"] = ti.get("description")
                rec["agent_type"] = ti.get("subagent_type")
            else:
                continue
            yield t, rec


def daily_markdown(date, recs):
    sessions = collections.OrderedDict()
    for r in recs:
        sessions.setdefault(r["session"], []).append(r)
    out = [f"# AI usage log: {date}", "",
           "Generated automatically from Claude Code session transcripts by "
           "`tools/extract_transcripts.py`. No narrative summary was written "
           "for this date. The full records are in "
           f"`raw/{date}.transcript.jsonl`.", ""]
    for s, rs in sessions.items():
        models = sorted({r["model"] for r in rs if r.get("model")})
        versions = sorted({r["claude_code_version"] for r in rs if r.get("claude_code_version")})
        cwds = sorted({r["cwd"] for r in rs if r.get("cwd")})
        out += [f"## Session `{s}`", "",
                f"- **Time (local):** {rs[0]['time'][11:16]}–{rs[-1]['time'][11:16]}",
                f"- **Model:** {', '.join(models) or 'not recorded'}",
                f"- **Claude Code version:** {', '.join(versions) or 'not recorded'}",
                f"- **Working directory:** {', '.join(cwds) or 'not recorded'}", ""]
        prompts = [r for r in rs if r["event"] == "UserPromptSubmit" and not r.get("subagent")]
        out += ["### Prompts", ""]
        if not prompts:
            out += ["None recorded.", ""]
        for r in prompts:
            p = r["prompt"]
            short = p if len(p) <= 600 else p[:600] + f" … [{len(p)} characters in total]"
            out += [f"- {r['time'][11:16]}: " + short.replace("\n", " "), ""]
        files = collections.Counter(r["file"] for r in rs if r.get("file"))
        out += ["### Files changed by the AI with file tools", ""]
        out += [f"- `{f}` ({n} edits)" for f, n in sorted(files.items())] or ["None."]
        out += ["", f"Shell commands run: {sum(1 for r in rs if r.get('tool') == 'Bash')} "
                "(listed in the raw file; shell commands can also change files).", ""]
    return "\n".join(out)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--projects-dir", default=os.path.expanduser("~/.claude/projects"))
    ap.add_argument("--tz", default=None, help="IANA zone; default: system local zone")
    args = ap.parse_args()
    tz = ZoneInfo(args.tz) if args.tz else datetime.datetime.now().astimezone().tzinfo

    paths = sorted(glob.glob(os.path.join(args.projects_dir,
                                          "-home-spacebar-school-psu-research*", "*.jsonl")))
    by_date = collections.defaultdict(list)
    for p in paths:
        for t, rec in records_from(p, tz):
            by_date[t.strftime("%Y-%m-%d")].append(rec)

    os.makedirs(RAW_DIR, exist_ok=True)
    for date in sorted(by_date):
        recs = sorted(by_date[date], key=lambda r: (r["time"], r["session"]))
        with open(os.path.join(RAW_DIR, f"{date}.transcript.jsonl"), "w", encoding="utf-8") as f:
            for r in recs:
                f.write(json.dumps(r, ensure_ascii=False) + "\n")
        md = os.path.join(LOG_ROOT, f"{date}.md")
        status = "kept existing"
        if not os.path.exists(md):
            with open(md, "w", encoding="utf-8") as f:
                f.write(daily_markdown(date, recs))
            status = "generated"
        n_p = sum(1 for r in recs if r["event"] == "UserPromptSubmit" and not r.get("subagent"))
        print(f"{date}: {len(recs):4d} records, {n_p:3d} prompts; {date}.md {status}")


if __name__ == "__main__":
    main()
