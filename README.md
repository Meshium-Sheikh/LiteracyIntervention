# Literacy Intervention Project
## Contents

- [What it does](#what-it-does)
- [Features](#features)
- [Project structure](#project-structure)
  - [`questions.txt` format](#questionstxt-format)
  - [`<student-name>.txt` format](#student-nametxt-format)
- [Build and run](#build-and-run)
- [How to use this project](#how-to-use-this-project)
- [Why this exists](#why-this-exists)
- [Limitations and future work](#limitations-and-future-work)
- [Authors](#authors)

A C++ diagnostic and targeted-practice tool for teachers and NGO workers
to assess, track, and support early literacy in students.

Built as a first-semester Computer Programming C++ project.


## What it does

Runs short adaptive literacy quizzes across four skills (phonics,
vocabulary, comprehension, and sentence structure)
Questions are weighted
toward each student's weakest areas, the difficulty auto-advances when a skill
is mastered, and students are flagged for intervention when a skill stalls
over three sessions.If a student has less than 3 sessions the program will be unable to classify them. Each student will have their own report as a [student Name].txt file and a class-wide
report showing the students that need the most attention, the skill the class is most weak in and the students that were flagged for intervention.

## Features

- Diagnostic across 4 skill areas: phonics, vocabulary, comprehension,
  sentence structure
- Adaptive sessions — more questions come from a student's weak areas
- Automatic level progression (3 levels per skill, advancing at ≥80%)
- Multi-session progress tracking stored per student
- Intervention flag when there is no meaningful improvement over the
  last 3 sessions
- Class-wide report: who needs attention, most common weak area, most
  improved student, average literacy level
- Streaks, personal bests, and per-skill response timing

## Project structure

```
project-folder/
├── main.cpp              # Single source file (all logic)
├── questions.txt         # Required input: question bank
├── class.txt             # Generated: student roster (one name per line)
└── <student-name>.txt    # Generated: per-student session history + flags
```

| File | Type | Description |
|------|------|-------------|
| `main.cpp` | Source | The entire program — quiz engine, adaptive weighting, reports, persistence. |
| `questions.txt` | Input (required) | Pipe-delimited question bank, up to 200 questions. Program exits if missing. |
| `class.txt` | Generated | Roster of student names. Appended on each student's first session. |
| `<student-name>.txt` | Generated | One file per student: session scores, levels, streaks, response times, and intervention flags. |

### `questions.txt` format

One question per line, fields separated by `|`:

```
Level<N>|skill|question text|opt1|opt2|opt3|opt4|correctIndex
```

- `<N>` — difficulty level (1–3), written as `Level1`, `Level2`, etc.
- `skill` — one of `phonics`, `vocabulary`, `comprehension`,
  `sentence structure`
- `correctIndex` — 0-based (0–3)

Example:

```
Level1|phonics|Which letter makes the /b/ sound?|B|D|P|T|0
Level1|vocabulary|What does "happy" mean?|sad|glad|angry|tired|1
Level2|comprehension|The cat sat on the...|mat|sky|river|cloud|0
```

Questions live in a separate text file, so new ones can be added without
touching code.

### `<student-name>.txt` format

Written as alternating blocks. The header appears only on the first session.

```
Name: Ayesha
Age: 9
Grade: C
---
Session: 1
Phonics: 3/3
Vocabulary: 2/3
Comprehension: 1/2
Sentence Structure: 0/0
LevelPhonics: 2
LevelVocabulary: 1
LevelComprehension: 1
LevelSentenceStructure: 1
BestStreak: 4
AvgTimePhonics: 6.2
AvgTimeVocabulary: 7.8
AvgTimeComprehension: 9.1
AvgTimeSentenceStructure: 0.0
---
InterventionFlags: Session 3
Flag: Phonics
Flag: Comprehension
```

- `Session` blocks are appended on every session.
- `InterventionFlags` blocks are appended only when at least one skill is
  flagged.

## Build and run

```bash
g++ -std=c++17 main.cpp -o literacy
./literacy
```

Run the binary from the same folder as `questions.txt`.

## How to use this project

### 1. Prepare the question bank

Create `questions.txt` in the same folder as the program or download questions.txt from this project(see the
[format above](#questionstxt-format)). You need questions at levels 1–3
for all four skills. The program will not start without this file.

### 2. Start the program

```bash
./literacy
```

You'll see a menu:

```
1. Run a student session
2. View class report
3. Exit
```

### 3. Run student sessions

Choose **1**, then enter the student's name.

- **First time:** you're prompted for age and grade. The student answers
  8 questions, and their file (`<name>.txt`) and roster entry are created.
- **Returning student:** the program loads their history, shows current
  skill levels, and weights the session toward their weakest skills.

After each session you'll see scores per skill, any level-ups, overall
percentage, streak, and personal best. You can optionally open the full
student report.

### 4. Repeat over time

Run a session for each student regularly (e.g. weekly). The intervention
system needs **at least 3 sessions** before it can flag a student — a
skill is flagged when it improves by 5% or less across the last three
sessions.

### 5. Review the class report

Choose **2** to see:

- Class average per skill and the most common weak area
- Students needing attention (with the specific flagged skills)
- Students with too little data yet (fewer than 3 sessions)
- Most improved student
- Average literacy level across the class
- A summary table of every student

### 6. Act on the flags

For any student flagged `[!] INTERVENTION NEEDED`, open their individual
report (run a session and choose to view it, or inspect `<name>.txt`).
Each flag names the specific skill that has stalled, so the teacher or
NGO worker knows exactly where to focus support.

## Why this exists

Most tools only report grades. This one finds each student's specific
weak skill areas, targets practice toward them, and flags students who
aren't improving — before they fall further behind.

## Limitations and future work

- Data is stored in plain text files 
- Roman Urdu support planned for question text and student names
- No input validation on quiz answers yet (a non-numeric entry will
  misbehave)

## Authors

- **Meshium Sheikh** — development
- **Rameesha Nadeem** — documentation and question bank
