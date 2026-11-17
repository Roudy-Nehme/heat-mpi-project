# AI Logging Rules — HEAT MPI Project

Every AI interaction must be recorded.

For every interaction:
1. Append an entry to llm_log/LOG.md.
2. Record the date and time.
3. Record the team member's name.
4. Record the AI tool and model.
5. Include the complete user prompt verbatim.
6. Include the complete AI response verbatim.
7. List every file created or modified, with line ranges.
8. Never delete or modify previous log entries.
9. Commit logging changes alongside code changes.

All AI-generated code must be reviewed,
understood, tested, and verified by the team.
