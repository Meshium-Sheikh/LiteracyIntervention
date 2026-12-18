# Literacy Intervention project

A C++ diagnostic and targeted-practice tool for teachers and NGO workers
to assess, track, and support early literacy in students.

## Why this exists
Most tools only report grades. This one finds each student's specific weak
skill areas, targets practice toward them, and flags students who aren't
improving before they fall further behind.

## Features
- Diagnostic across 4 skill areas: phonics, vocabulary, comprehension, sentence structure
- Adaptive sessions: more questions come from a student's weak areas
- Multi-session progress tracking stored per student
- Intervention flag when there's no meaningful improvement over 3 sessions
- Class-wide report: who needs attention, most common weak area, most improved
- Streaks, personal best, and response timer

## Question bank format
Questions live in `questions.txt`, so you can add more without touching code.
Format: `skill | level | question | options | answer`

## Build and run
g++ -std=c++17 main.cpp -o literacy
./literacy

## Project structure
(short list of files and the data files the program creates)

## Limitations / future work
- Data is stored in text files (planned: export to Python for analysis)
- Roman Urdu support

## Authors
- Meshium Sheikh: development
- Rameesha Nadeem: documentation and question bank
