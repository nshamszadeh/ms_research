# AI usage logs

This folder records how AI tools were used in the thesis work: which model and version, on which dates, with which prompts, and what the AI wrote or changed. It covers sessions run under `/home/spacebar/school/psu/research` (`ms_research`, the SPIRES checkouts, and the research root).

## Layout

| Path | What it is | Written by |
|---|---|---|
| `YYYY-MM-DD.md` | Daily log: session, model, version, key prompts, what the AI did, what the author did, how it was checked | Claude, at the end of each task. Dates before logging began were generated from transcripts and say so at the top |
| `raw/YYYY-MM-DD.jsonl` | One JSON line per event, recorded live by a Claude Code hook (from 2026-12-01) | `tools/ai_usage_hook.py`, automatically |
| `raw/YYYY-MM-DD.transcript.jsonl` | The same kind of record, rebuilt from Claude Code's session transcripts | `tools/extract_transcripts.py` |
| `tools/` | The hook and the extractor | — |

The raw files are the evidence; the daily logs are the readable account. If they disagree, the raw files win.

## What is recorded automatically

The hook is registered in `~/.claude/settings.json` (user settings), so it runs for every Claude Code session, but it only writes when the session's working directory is under the research folder. Events:

| Event | Fields recorded |
|---|---|
| `SessionStart` / `SessionEnd` | time, session id, working directory, start source or end reason |
| `UserPromptSubmit` | the full prompt (capped at 20,000 characters) |
| `PostToolUse` on `Edit`, `Write`, `NotebookEdit`, `MultiEdit` | file path and size of the change |
| `PostToolUse` on `Bash` | the command (capped at 4,000 characters) and its description |

Every record also carries the model (for example `claude-opus-5-5`) and the Claude Code version, read from the session transcript. On the first prompt of a new session the model may be `null`, because no reply has been recorded yet; the next record has it.

## Limits

- **Shell commands can change files.** Edits made through `sed`, scripts or `git apply` appear only as the command, not as a file record. Claude has been asked to use its file tools for changes to the thesis repositories so that they are recorded as file edits.
- **Coverage.** Sessions started outside the research folder are not logged. Other AI tools (chat interfaces, editor assistants) are not covered; add a manual entry to the daily log for those.
- **Transcripts expire.** Claude Code deletes local transcripts after `cleanupPeriodDays` (30 by default). Run `python3 tools/extract_transcripts.py` before they expire to keep a record; it regenerates `raw/*.transcript.jsonl` and creates any missing daily log without touching existing ones.
- **Privacy.** The raw files contain full prompts and shell commands, so `raw/` is listed in `ms_research/.gitignore` and stays on this computer. The daily logs are committed and quote prompts too (up to 600 characters each in generated logs).
- **Local only.** Because `raw/` is not in git and transcripts expire, the raw records exist only on this computer. Back them up separately if they need to outlive it.

## Provenance terms used in the daily logs

- **AI-written**: Claude produced the text or code.
- **AI-edited**: Claude changed text or code the author wrote.
- **Author-written**: written by the author; Claude may have reviewed it.
- **AI-reviewed / AI-tested**: Claude read or tested it without changing it.
