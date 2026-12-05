#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstdlib>
#include <ctime>
using namespace std;

// ─── Structs ─────────────────────────────────────────────────────────────────

struct Student {
    string name;
    int age;
    char grade;
};

struct SkillArea {
    int phonics;
    int vocabulary;
    int comprehension;
    int sentenceStructure;
};

struct SkillTotals {
    int phonics;
    int vocabulary;
    int comprehension;
    int sentenceStructure;
};

struct SkillLevels {
    int phonics;
    int vocabulary;
    int comprehension;
    int sentenceStructure;
};

struct SessionRecord {
    int sessionNum;
    SkillArea scores;
    SkillTotals totals;
    SkillLevels levels;
};

struct Question {
    string text;
    string options[4];
    int correctAnswer;
    string skill;
    int level;
};

// NEW: holds the full analysis of one skill across all sessions
struct SkillAnalysis {
    string label;       // the display label
    bool flagged;       // true if intervention needed
    int percentages[20];// percentage per session
    int sessionCount;
};

// ─── Globals ─────────────────────────────────────────────────────────────────

const int MAX_QUESTIONS = 200;
const int SESSION_SIZE  = 8;
const int MAX_SESSIONS  = 20;
const int MAX_LEVELS    = 3;

Question allQuestions[MAX_QUESTIONS];
int totalQuestions = 0;

// ─── Load Questions ───────────────────────────────────────────────────────────

bool loadQuestionsFromFile(string filename) {
    ifstream file(filename);
    if (!file.is_open()) {
        cout << "Error: Could not open " << filename << "\n";
        return false;
    }

    string line;
    while (getline(file, line) && totalQuestions < MAX_QUESTIONS) {
        if (line.empty()) continue;

        stringstream ss(line);
        Question q;

        string levelStr;
        getline(ss, levelStr, '|');
        q.level = stoi(levelStr.substr(5));

        getline(ss, q.skill, '|');
        getline(ss, q.text,  '|');
        for (int i = 0; i < 4; i++) getline(ss, q.options[i], '|');
        string ansStr;
        getline(ss, ansStr, '|');
        q.correctAnswer = stoi(ansStr);

        allQuestions[totalQuestions++] = q;
    }

    file.close();
    return true;
}

// ─── Classify & Weight ────────────────────────────────────────────────────────

string classifySkill(int score, int total) {
    if (total == 0) return "average";
    int pct = (score * 100) / total;
    if (pct >= 80) return "strong";
    if (pct >= 50) return "average";
    return "weak";
}

int slotWeight(string classification) {
    if (classification == "weak")    return 3;
    if (classification == "average") return 2;
    return 1;
}

// ─── Skill Analysis ───────────────────────────────────────────────────────────

/*
 * Builds a full trend analysis for one skill across all sessions.
 * Uses average percentage AND recent direction to assign a label.
 * Flags intervention if no improvement > 5% over last 3 sessions.
 */
SkillAnalysis analyseSkill(SessionRecord records[], int count,
                            int SkillArea::*scoreField,
                            int SkillTotals::*totalField) {
    SkillAnalysis a;
    a.sessionCount = count;
    a.flagged      = false;

    // build percentage array
    for (int i = 0; i < count; i++) {
        int sc = records[i].scores.*scoreField;
        int to = records[i].totals.*totalField;
        a.percentages[i] = (to > 0) ? (sc * 100) / to : 0;
    }

    // average across all sessions
    int sum = 0;
    for (int i = 0; i < count; i++) sum += a.percentages[i];
    int avg = sum / count;

    // recent trend: compare last session to second-to-last
    // "dropping" = more than 5% lower, "rising" = more than 5% higher
    string trend = "stable";
    if (count >= 2) {
        int diff = a.percentages[count - 1] - a.percentages[count - 2];
        if (diff >  5) trend = "rising";
        if (diff < -5) trend = "dropping";
    }

    // intervention flag: no improvement > 5% over last 3 sessions
    if (count >= 3) {
        int oldest  = a.percentages[count - 3];
        int newest  = a.percentages[count - 1];
        if ((newest - oldest) <= 5) {
            a.flagged = true;
        }
    }

    // assign label
    if (a.flagged) {
        a.label = "⚠ INTERVENTION NEEDED";
    } else if (avg >= 80 && trend == "dropping") {
        a.label = "⚠ Historically strong, recent downward trend";
    } else if (avg >= 80) {
        a.label = "✦ Strong";
    } else if (avg >= 50 && trend == "dropping") {
        a.label = "⚠ Progressing but declining";
    } else if (avg >= 50) {
        a.label = "✔ Progressing";
    } else if (trend == "rising") {
        a.label = "✔ Weak but improving";
    } else {
        a.label = "⚠ Needs attention";
    }

    return a;
}

// ─── Print Skill Row ──────────────────────────────────────────────────────────

void printSkillRow(string skillName, SkillAnalysis &a) {
    // pad skill name
    cout << skillName << ": ";
    for (int i = skillName.length(); i < 20; i++) cout << " ";

    // print percentage trend
    for (int i = 0; i < a.sessionCount; i++) {
        cout << a.percentages[i] << "%";
        if (i < a.sessionCount - 1) cout << " → ";
    }

    cout << "   " << a.label << "\n";
}

// ─── Generate Student Report ──────────────────────────────────────────────────

void generateStudentReport(Student &s, SessionRecord records[], int count) {
    cout << "\n";
    cout << string(55, '=') << "\n";
    cout << "  Student Report: " << s.name << "\n";
    cout << "  Age: " << s.age << " | Grade: " << s.grade
         << " | Sessions completed: " << count << "\n";
    cout << string(55, '=') << "\n";

    if (count == 0) {
        cout << "No sessions recorded yet.\n";
        return;
    }

    // analyse all four skills
    SkillAnalysis phonicsA    = analyseSkill(records, count,
                                    &SkillArea::phonics,
                                    &SkillTotals::phonics);
    SkillAnalysis vocabA      = analyseSkill(records, count,
                                    &SkillArea::vocabulary,
                                    &SkillTotals::vocabulary);
    SkillAnalysis compA       = analyseSkill(records, count,
                                    &SkillArea::comprehension,
                                    &SkillTotals::comprehension);
    SkillAnalysis ssA         = analyseSkill(records, count,
                                    &SkillArea::sentenceStructure,
                                    &SkillTotals::sentenceStructure);

    // ── skill performance summary ──
    cout << "\nSkill Performance Summary:\n";
    cout << string(55, '-') << "\n";
    printSkillRow("Phonics",            phonicsA);
    printSkillRow("Vocabulary",         vocabA);
    printSkillRow("Comprehension",      compA);
    printSkillRow("Sentence Structure", ssA);

    // ── intervention flags ──
    int flagCount = 0;
    if (phonicsA.flagged) flagCount++;
    if (vocabA.flagged)   flagCount++;
    if (compA.flagged)    flagCount++;
    if (ssA.flagged)      flagCount++;

    cout << "\n" << string(55, '-') << "\n";
    if (flagCount > 0) {
        cout << "Intervention Flags:\n\n";
        if (phonicsA.flagged)
            cout << "  ⚠ Phonics — no improvement in last 3 sessions.\n"
                 << "    Immediate attention needed.\n\n";
        if (vocabA.flagged)
            cout << "  ⚠ Vocabulary — no improvement in last 3 sessions.\n"
                 << "    Immediate attention needed.\n\n";
        if (compA.flagged)
            cout << "  ⚠ Comprehension — no improvement in last 3 sessions.\n"
                 << "    Immediate attention needed.\n\n";
        if (ssA.flagged)
            cout << "  ⚠ Sentence Structure — no improvement in last 3 sessions.\n"
                 << "    Immediate attention needed.\n\n";
        cout << "Overall: " << flagCount << " skill(s) need teacher intervention.\n";
    } else {
        cout << "No intervention flags. Student is on track.\n";
    }

    // ── full session history ──
    cout << "\n" << string(55, '-') << "\n";
    cout << "Full Session History:\n\n";
    cout << left;
    cout.width(10); cout << "Session";
    cout.width(14); cout << "Phonics";
    cout.width(16); cout << "Vocabulary";
    cout.width(18); cout << "Comprehension";
    cout.width(20); cout << "Sent. Structure";
    cout << "\n" << string(78, '-') << "\n";

    for (int i = 0; i < count; i++) {
        SessionRecord &r = records[i];

        auto fmt = [](int score, int total, int level) -> string {
            string pct = to_string(total > 0 ? (score * 100) / total : 0);
            return to_string(score) + "/" + to_string(total)
                 + " (" + pct + "%) L" + to_string(level);
        };

        cout.width(10); cout << r.sessionNum;
        cout.width(14); cout << fmt(r.scores.phonics,           r.totals.phonics,           r.levels.phonics);
        cout.width(16); cout << fmt(r.scores.vocabulary,        r.totals.vocabulary,        r.levels.vocabulary);
        cout.width(18); cout << fmt(r.scores.comprehension,     r.totals.comprehension,     r.levels.comprehension);
        cout.width(20); cout << fmt(r.scores.sentenceStructure, r.totals.sentenceStructure, r.levels.sentenceStructure);
        cout << "\n";
    }

    // ── save flags to file ──
    if (flagCount > 0) {
        ofstream file(s.name + ".txt", ios::app);
        if (file.is_open()) {
            file << "---\n";
            file << "InterventionFlags: Session " << count << "\n";
            if (phonicsA.flagged) file << "Flag: Phonics\n";
            if (vocabA.flagged)   file << "Flag: Vocabulary\n";
            if (compA.flagged)    file << "Flag: Comprehension\n";
            if (ssA.flagged)      file << "Flag: Sentence Structure\n";
            file.close();
        }
    }

    cout << string(55, '=') << "\n";
}

// ─── Advance Levels ───────────────────────────────────────────────────────────

SkillLevels advanceLevels(SkillLevels current,
                           SkillArea &scores, SkillTotals &totals) {
    SkillLevels next = current;

    auto shouldAdvance = [](int score, int total) -> bool {
        if (total == 0) return false;
        return (score * 100) / total >= 80;
    };

    if (shouldAdvance(scores.phonics,           totals.phonics)           && next.phonics           < MAX_LEVELS) next.phonics++;
    if (shouldAdvance(scores.vocabulary,        totals.vocabulary)        && next.vocabulary        < MAX_LEVELS) next.vocabulary++;
    if (shouldAdvance(scores.comprehension,     totals.comprehension)     && next.comprehension     < MAX_LEVELS) next.comprehension++;
    if (shouldAdvance(scores.sentenceStructure, totals.sentenceStructure) && next.sentenceStructure < MAX_LEVELS) next.sentenceStructure++;

    return next;
}

// ─── Select Session Questions ─────────────────────────────────────────────────

void selectSessionQuestions(int weights[4], string skillNames[4],
                             int skillLevels[4], Question sessionQ[],
                             int &sessionCount) {
    sessionCount = 0;

    Question pool[4][MAX_QUESTIONS];
    int poolSize[4] = {0, 0, 0, 0};

    for (int i = 0; i < totalQuestions; i++) {
        for (int s = 0; s < 4; s++) {
            if (allQuestions[i].skill == skillNames[s] &&
                allQuestions[i].level == skillLevels[s]) {
                pool[s][poolSize[s]++] = allQuestions[i];
            }
        }
    }

    for (int s = 0; s < 4; s++) {
        for (int i = poolSize[s] - 1; i > 0; i--) {
            int j = rand() % (i + 1);
            Question temp = pool[s][i];
            pool[s][i]    = pool[s][j];
            pool[s][j]    = temp;
        }
    }

    int picked[4] = {0, 0, 0, 0};
    for (int s = 0; s < 4; s++) {
        int take = min(weights[s], poolSize[s]);
        for (int i = 0; i < take && sessionCount < SESSION_SIZE; i++) {
            sessionQ[sessionCount++] = pool[s][picked[s]++];
        }
    }

    for (int s = 0; s < 4 && sessionCount < SESSION_SIZE; s++) {
        while (picked[s] < poolSize[s] && sessionCount < SESSION_SIZE) {
            sessionQ[sessionCount++] = pool[s][picked[s]++];
        }
    }
}

// ─── Parse Score Line ─────────────────────────────────────────────────────────

void parseScoreLine(string line, int &score, int &total) {
    int colonPos = line.find(':');
    int slashPos = line.find('/');
    if (colonPos == string::npos || slashPos == string::npos) return;
    score = stoi(line.substr(colonPos + 2, slashPos - colonPos - 2));
    total = stoi(line.substr(slashPos + 1));
}

// ─── Read All Sessions ────────────────────────────────────────────────────────

int readAllSessions(string filename, Student &s,
                    SessionRecord records[], int maxRecords) {
    ifstream file(filename);
    if (!file.is_open()) return 0;

    int sessionCount = 0;
    SessionRecord current;
    current.sessionNum = 0;
    current.levels = {1, 1, 1, 1};
    bool inSession = false;

    string line;
    while (getline(file, line)) {
        if (line.empty()) continue;

        if (line.find("Age:") != string::npos) {
            s.age = stoi(line.substr(line.find(':') + 2));
            continue;
        }
        if (line.find("Grade:") != string::npos) {
            s.grade = line[line.find(':') + 2];
            continue;
        }

        if (line == "---") {
            if (inSession && sessionCount < maxRecords) {
                records[sessionCount++] = current;
                current.sessionNum = 0;
                current.scores  = {0, 0, 0, 0};
                current.totals  = {0, 0, 0, 0};
                current.levels  = records[sessionCount - 1].levels;
            }
            inSession = false;
            continue;
        }

        // skip intervention flag blocks
        if (line.find("InterventionFlags:") != string::npos) continue;
        if (line.find("Flag:") != string::npos) continue;

        if (line.find("Session:") != string::npos) {
            current.sessionNum = stoi(line.substr(line.find(':') + 2));
            inSession = true;
            continue;
        }

        if (line.find("LevelPhonics:") != string::npos)
            current.levels.phonics = stoi(line.substr(line.find(':') + 2));
        else if (line.find("LevelVocabulary:") != string::npos)
            current.levels.vocabulary = stoi(line.substr(line.find(':') + 2));
        else if (line.find("LevelComprehension:") != string::npos)
            current.levels.comprehension = stoi(line.substr(line.find(':') + 2));
        else if (line.find("LevelSentenceStructure:") != string::npos)
            current.levels.sentenceStructure = stoi(line.substr(line.find(':') + 2));

        if (inSession) {
            if (line.find("Phonics:") != string::npos)
                parseScoreLine(line, current.scores.phonics, current.totals.phonics);
            else if (line.find("Vocabulary:") != string::npos)
                parseScoreLine(line, current.scores.vocabulary, current.totals.vocabulary);
            else if (line.find("Comprehension:") != string::npos)
                parseScoreLine(line, current.scores.comprehension, current.totals.comprehension);
            else if (line.find("Sentence Structure:") != string::npos)
                parseScoreLine(line, current.scores.sentenceStructure, current.totals.sentenceStructure);
        }
    }

    if (inSession && sessionCount < maxRecords) {
        records[sessionCount++] = current;
    }

    file.close();
    return sessionCount;
}

// ─── Run Quiz ─────────────────────────────────────────────────────────────────

void runQuiz(Question sessionQ[], int sessionCount,
             SkillArea &scores, SkillTotals &totals) {
    scores = {0, 0, 0, 0};
    totals = {0, 0, 0, 0};

    for (int i = 0; i < sessionCount; i++) {
        if      (sessionQ[i].skill == "phonics")            totals.phonics++;
        else if (sessionQ[i].skill == "vocabulary")         totals.vocabulary++;
        else if (sessionQ[i].skill == "comprehension")      totals.comprehension++;
        else if (sessionQ[i].skill == "sentence structure") totals.sentenceStructure++;
    }

    int ans;
    for (int i = 0; i < sessionCount; i++) {
        cout << "\nQ" << (i + 1) << ". [" << sessionQ[i].skill
             << " | Level " << sessionQ[i].level << "] "
             << sessionQ[i].text << "\n";
        for (int j = 0; j < 4; j++) {
            cout << "   " << (j + 1) << ". " << sessionQ[i].options[j] << "\n";
        }
        cout << "Your answer (1-4): ";
        cin >> ans;
        cin.ignore();
        ans--;

        bool correct = (ans == sessionQ[i].correctAnswer);
        if      (sessionQ[i].skill == "phonics")            { if (correct) scores.phonics++; }
        else if (sessionQ[i].skill == "vocabulary")         { if (correct) scores.vocabulary++; }
        else if (sessionQ[i].skill == "comprehension")      { if (correct) scores.comprehension++; }
        else if (sessionQ[i].skill == "sentence structure") { if (correct) scores.sentenceStructure++; }
    }
}

// ─── Save Session ─────────────────────────────────────────────────────────────

void saveSession(Student &s, int sessionNum, SkillArea &scores,
                 SkillTotals &totals, SkillLevels &levels, bool firstSession) {
    string filename = s.name + ".txt";
    ofstream file(filename, ios::app);
    if (!file.is_open()) {
        cout << "Error: could not save session.\n";
        return;
    }

    if (firstSession) {
        file << "Name: "  << s.name  << "\n";
        file << "Age: "   << s.age   << "\n";
        file << "Grade: " << s.grade << "\n";
    }

    file << "---\n";
    file << "Session: "                << sessionNum                    << "\n";
    file << "Phonics: "                << scores.phonics                << "/" << totals.phonics           << "\n";
    file << "Vocabulary: "             << scores.vocabulary             << "/" << totals.vocabulary        << "\n";
    file << "Comprehension: "          << scores.comprehension          << "/" << totals.comprehension     << "\n";
    file << "Sentence Structure: "     << scores.sentenceStructure      << "/" << totals.sentenceStructure << "\n";
    file << "LevelPhonics: "           << levels.phonics                << "\n";
    file << "LevelVocabulary: "        << levels.vocabulary             << "\n";
    file << "LevelComprehension: "     << levels.comprehension          << "\n";
    file << "LevelSentenceStructure: " << levels.sentenceStructure      << "\n";
    file.close();

    cout << "Session saved to " << filename << "\n";
}

// ─── Main ─────────────────────────────────────────────────────────────────────

int main() {
    srand(time(0));

    if (!loadQuestionsFromFile("questions.txt")) return 1;

    string skillNames[4] = {"phonics", "vocabulary", "comprehension", "sentence structure"};

    cout << "===== Early Literacy Intervention System =====\n\n";

    Student s;
    s.age   = 0;
    s.grade = '-';

    cout << "Enter student's name: ";
    getline(cin, s.name);

    string filename = s.name + ".txt";

    SessionRecord records[MAX_SESSIONS];
    int sessionsDone = readAllSessions(filename, s, records, MAX_SESSIONS);
    bool firstSession = (sessionsDone == 0);
    int sessionNum    = sessionsDone + 1;

    SkillLevels currentLevels = {1, 1, 1, 1};
    if (!firstSession) currentLevels = records[sessionsDone - 1].levels;

    if (firstSession) {
        cout << "New student. Enter details.\n";
        cout << "Age: ";
        cin >> s.age;
        cin.ignore();
        cout << "Grade (A/B/C etc.): ";
        cin >> s.grade;
        cin.ignore();
    } else {
        cout << "Welcome back, " << s.name
             << "! Age: " << s.age
             << " | Grade: " << s.grade
             << " | Sessions completed: " << sessionsDone << "\n";

        cout << "\n--- Current skill levels ---\n";
        cout << "Phonics:            Level " << currentLevels.phonics            << "\n";
        cout << "Vocabulary:         Level " << currentLevels.vocabulary         << "\n";
        cout << "Comprehension:      Level " << currentLevels.comprehension      << "\n";
        cout << "Sentence Structure: Level " << currentLevels.sentenceStructure  << "\n";
    }

    // ── weights ──
    int weights[4];
    if (firstSession) {
        for (int i = 0; i < 4; i++) weights[i] = 2;
    } else {
        SessionRecord &last = records[sessionsDone - 1];

        string classifications[4];
        classifications[0] = classifySkill(last.scores.phonics,           last.totals.phonics);
        classifications[1] = classifySkill(last.scores.vocabulary,        last.totals.vocabulary);
        classifications[2] = classifySkill(last.scores.comprehension,     last.totals.comprehension);
        classifications[3] = classifySkill(last.scores.sentenceStructure, last.totals.sentenceStructure);

        cout << "\n--- Skill levels from last session ---\n";
        for (int i = 0; i < 4; i++)
            cout << skillNames[i] << ": " << classifications[i] << "\n";

        int rawTotal = 0;
        for (int i = 0; i < 4; i++) {
            weights[i] = slotWeight(classifications[i]);
            rawTotal  += weights[i];
        }

        if (rawTotal != SESSION_SIZE) {
            int diff = SESSION_SIZE - rawTotal;
            for (int i = 0; i < 4 && diff != 0; i++) {
                if (diff > 0 && classifications[i] == "weak")        { weights[i]++; diff--; }
                else if (diff < 0 && classifications[i] == "strong") { weights[i]--; diff++; }
            }
            for (int i = 0; i < 4 && diff != 0; i++) {
                if (diff > 0) { weights[i]++; diff--; }
                else          { weights[i]--; diff++; }
            }
        }

        cout << "\n--- This session's question distribution ---\n";
        for (int i = 0; i < 4; i++)
            cout << skillNames[i] << ": " << weights[i]
                 << " questions (Level " << (&currentLevels.phonics)[i] << ")\n";
    }

    // ── select and run ──
    int skillLevels[4] = {
        currentLevels.phonics,
        currentLevels.vocabulary,
        currentLevels.comprehension,
        currentLevels.sentenceStructure
    };

    Question sessionQ[SESSION_SIZE];
    int sessionCount = 0;
    selectSessionQuestions(weights, skillNames, skillLevels, sessionQ, sessionCount);

    cout << "\n--- Session " << sessionNum << " ---\n";

    SkillArea scores;
    SkillTotals totals;
    runQuiz(sessionQ, sessionCount, scores, totals);

    // ── advance levels ──
    SkillLevels newLevels = advanceLevels(currentLevels, scores, totals);

    // ── results ──
    cout << "\n--- Results ---\n";
    string skillLabels[4]   = {"Phonics", "Vocabulary", "Comprehension", "Sentence Structure"};
    int* scoreArr[4] = {&scores.phonics, &scores.vocabulary, &scores.comprehension, &scores.sentenceStructure};
    int* totalArr[4] = {&totals.phonics, &totals.vocabulary, &totals.comprehension, &totals.sentenceStructure};
    int* curLvl[4]   = {&currentLevels.phonics, &currentLevels.vocabulary, &currentLevels.comprehension, &currentLevels.sentenceStructure};
    int* newLvl[4]   = {&newLevels.phonics,     &newLevels.vocabulary,     &newLevels.comprehension,     &newLevels.sentenceStructure};

    for (int i = 0; i < 4; i++) {
        cout << skillLabels[i] << ": " << *scoreArr[i] << "/" << *totalArr[i];
        if (*newLvl[i] > *curLvl[i])
            cout << "  ✦ Level up! (" << *curLvl[i] << " → " << *newLvl[i] << ")";
        cout << "\n";
    }

    saveSession(s, sessionNum, scores, totals, newLevels, firstSession);

    // add this session to records so the report includes it
    SessionRecord thisSession;
    thisSession.sessionNum = sessionNum;
    thisSession.scores     = scores;
    thisSession.totals     = totals;
    thisSession.levels     = newLevels;
    records[sessionsDone]  = thisSession;
    int totalRecords       = sessionsDone + 1;

    // ── intervention check on screen ──
    if (totalRecords >= 3) {
        cout << "\n--- Intervention Check ---\n";
        string skillFieldNames[4] = {"Phonics", "Vocabulary", "Comprehension", "Sentence Structure"};

        // pointer-to-member arrays for clean iteration
        int SkillArea::*  scoreFields[4] = {&SkillArea::phonics, &SkillArea::vocabulary, &SkillArea::comprehension, &SkillArea::sentenceStructure};
        int SkillTotals::*totalFields[4] = {&SkillTotals::phonics, &SkillTotals::vocabulary, &SkillTotals::comprehension, &SkillTotals::sentenceStructure};

        bool anyFlag = false;
        for (int i = 0; i < 4; i++) {
            SkillAnalysis a = analyseSkill(records, totalRecords,
                                           scoreFields[i], totalFields[i]);
            if (a.flagged) {
                cout << "⚠ " << skillFieldNames[i]
                     << " — no improvement over last 3 sessions.\n";
                anyFlag = true;
            }
        }
        if (!anyFlag) cout << "✔ No intervention flags this session.\n";
    }

    // ── view full report ──
    cout << "\nWould you like to view the full student report? (y/n): ";
    char choice;
    cin >> choice;
    cin.ignore();

    if (choice == 'y' || choice == 'Y') {
        generateStudentReport(s, records, totalRecords);
    }

    return 0;
}
