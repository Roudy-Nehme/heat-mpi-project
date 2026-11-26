# AI Interaction Log

## 2026-11-13 14:31:30 +02:00 (Asia/Beirut)

- Team member: RoudyInUSJ (Git author name)
- AI tool and model: Codex, GPT-6
- Files created: `AGENTS.md` (lines 1–13), `llm_log/LOG.md` (lines 1–81).
- Local folders created: `src/`, `scripts/`, `results/`, `plots/`, `llm_log/`.

### User prompt

````text
# hase 2 — Set up VS Code

## Step 4. Install VS Code

Open [Visual Studio Code](https://code.visualstudio.com/?utm_source=chatgpt.com) and download the Windows installer.

Install it with the default settings.

Then open GitHub Desktop, select your `heat-mpi-project` repository, and choose Repository → Open in Visual Studio Code. If that option isn't available, open VS Code and use File → Open Folder, selecting your project folder.

You should see `README.md` in the Explorer panel.

## Step 5. Create the first project files

In VS Code, right-click your project folder and choose New Folder or New File to create the following:
```
heat-mpi-project/
│
├── src/
├── scripts/
├── results/
├── plots/
├── llm_log/
│   └── LOG.md
│
├── AGENTS.md
└── README.md
```

For now, it's okay if most folders are empty.

Open `AGENTS.md` and paste:
```markdown
# AI Logging Rules

For every AI interaction in this project:

1. Record the date and time.
2. Record the team member.
3. Record the AI tool and model.
4. Save the full user prompt.
5. Save the complete AI response.
6. Record files created or modified,
   including line ranges.
7. Never delete previous log entries.
8. Commit the logs with code changes.
```

Your professor requires this. For ChatGPT conversations in the browser, you must also manually save or export the complete conversation into `llm_log`; the file above won't automatically capture this chat.

Then return to GitHub Desktop:

1. You will see your new files under Changes.
2. In the bottom-left Summary field, enter `Initial project setup`.
3. Click Commit to main.
4. Click Push origin.

Your saved files are now on GitHub. Empty folders won't appear online until they contain a file. 

i opened vs code now do these
````

### AI response

````text
I’ll check the repository, create the project structure and AI log, then commit and push the setup to `main`.

I created `AGENTS.md`, `llm_log/LOG.md`, and the four project folders, then committed and pushed `Initial project setup` to `origin/main`. The empty folders are available locally and will appear on GitHub once they contain tracked files. The command to reopen the folder in VS Code was blocked, so I couldn’t verify the Explorer view.
````

## 2026-11-13 14:35:25 +02:00 (Asia/Beirut)

- Team member: RoudyInUSJ (Git author name)
- AI tool and model: Codex, GPT-6
- Files modified: `llm_log/LOG.md` (lines 83–101).

### User prompt

````text
verify and  make sure youa ded everything'
````

### AI response

````text
I’ll compare the local files and GitHub commit against your checklist, including the AI log.

I verified that GitHub’s `main` contains `README.md`, `AGENTS.md` with all eight rules, and `llm_log/LOG.md` with both interactions. The local `src/`, `scripts/`, `results/`, and `plots/` folders are present and empty, so GitHub won’t display them yet. The working tree is clean. I verified the files on disk. The VS Code Explorer view remains unverified.
````

## Retrospective ChatGPT Conversation Archive

- Team member: Roudy Nehme
- AI tool: ChatGPT
- Coverage: Parts 0-4 and final preparation.

### Parts 0-3 - Guide MPI Project Setup

https://chatgpt.com/g/g-p-6af8ac828654819182f4be83e46c6a55-heat-mpi/shared/c/6afb213b-e8b8-83eb-8843-aee4b6d0259b?owner_user_id=user-5sVQp5Z8NYhAeR4q4GCTm9iX

### Part 4 - Part 4 Command Setup

https://chatgpt.com/g/g-p-6af8ac828654819182f4be83e46c6a55-heat-mpi/shared/c/6b0084fc-4a08-83eb-952f-58000bd3ebe5?owner_user_id=user-5sVQp5Z8NYhAeR4q4GCTm9iX

### Logging limitations

Logging was consolidated retrospectively.
Shared links require ChatGPT authentication.
PDF exports omitted assistant responses.
Complete offline transcripts and per-interaction
metadata remain outstanding.

