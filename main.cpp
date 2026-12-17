#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <chrono>
#include <algorithm>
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
	int bestStreak;       // longest run of correct answers in this session
	double avgTime[4];    // avg seconds per question: phonics, vocab, comprehension, sentence structure
};

struct Question {
	string text;
	string options[4];
	int correctAnswer;
	string skill;
	int level;
};

// holds the full analysis of one skill across all sessions
struct SkillAnalysis {
	string label;        // the display label
	bool flagged;        // true if intervention needed
	int percentages[20]; // percentage per session
	int sessionCount;
};

// one row of data per student, used only by the class report
struct ClassEntry {
	string name;
	int sessions;
	int latestPct[4];  // latest % per skill: phonics, vocab, comprehension, sentence structure
	bool flagged[4];   // intervention flag per skill
	int flagCount;
	int firstOverall;  // overall % in first session
	int lastOverall;   // overall % in latest session
	double avgLevel;   // mean of the four skill levels
};

// ─── Globals ─────────────────────────────────────────────────────────────────

const int MAX_QUESTIONS = 200;
const int SESSION_SIZE = 8;
const int MAX_SESSIONS = 20;
const int MAX_LEVELS = 3;
const int MAX_STUDENTS = 100;
const string ROSTER_FILE = "class.txt";

Question allQuestions[MAX_QUESTIONS];
int totalQuestions = 0;

// ─── Load Questions ──────────────────────────────────────────────────────────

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
		getline(ss, q.text, '|');
		for (int i = 0; i < 4; i++) getline(ss, q.options[i], '|');
		string ansStr;
		getline(ss, ansStr, '|');
		q.correctAnswer = stoi(ansStr);

		allQuestions[totalQuestions++] = q;
	}

	file.close();
	return true;
}

// ─── Classify & Weight ───────────────────────────────────────────────────────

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

// ─── Overall % for one session ───────────────────────────────────────────────

int overallPct(const SessionRecord& r) {
	int sc = r.scores.phonics + r.scores.vocabulary
		+ r.scores.comprehension + r.scores.sentenceStructure;
	int to = r.totals.phonics + r.totals.vocabulary
		+ r.totals.comprehension + r.totals.sentenceStructure;
	return (to > 0) ? (sc * 100) / to : 0;
}

// ─── Skill Analysis ──────────────────────────────────────────────────────────

/*
 * Builds a full trend analysis for one skill across all sessions.
 * Uses average percentage AND recent direction to assign a label.
 * Flags intervention if no improvement > 5% over last 3 sessions.
 */
SkillAnalysis analyseSkill(SessionRecord records[], int count,
	int SkillArea::* scoreField,
	int SkillTotals::* totalField) {
	SkillAnalysis a;
	a.sessionCount = count;
	a.flagged = false;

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
		if (diff > 5)  trend = "rising";
		if (diff < -5) trend = "dropping";
	}

	// intervention flag: no improvement > 5% over last 3 sessions
	if (count >= 3) {
		int oldest = a.percentages[count - 3];
		int newest = a.percentages[count - 1];
		if ((newest - oldest) <= 5) {
			a.flagged = true;
		}
	}

	// assign label
	if (a.flagged) {
		a.label = "[!] INTERVENTION NEEDED";
	}
	else if (avg >= 80 && trend == "dropping") {
		a.label = "[!] Historically strong, recent downward trend";
	}
	else if (avg >= 80) {
		a.label = "* Strong";
	}
	else if (avg >= 50 && trend == "dropping") {
		a.label = "[!] Progressing but declining";
	}
	else if (avg >= 50) {
		a.label = "[OK] Progressing";
	}
	else if (trend == "rising") {
		a.label = "[OK] Weak but improving";
	}
	else {
		a.label = "[!] Needs attention";
	}

	return a;
}

// ─── Print Skill Row ─────────────────────────────────────────────────────────

void printSkillRow(string skillName, SkillAnalysis& a) {
	// pad skill name
	cout << skillName << ": ";
	for (int i = skillName.length(); i < 20; i++) cout << " ";

	// print percentage trend
	for (int i = 0; i < a.sessionCount; i++) {
		cout << a.percentages[i] << "%";
		if (i < a.sessionCount - 1) cout << " -> ";
	}

	cout << "   " << a.label << "\n";
}

// ─── Parse Score Line ────────────────────────────────────────────────────────

void parseScoreLine(string line, int& score, int& total) {
	int colonPos = line.find(':');
	int slashPos = line.find('/');
	if (colonPos == string::npos || slashPos == string::npos) return;
	score = stoi(line.substr(colonPos + 2, slashPos - colonPos - 2));
	total = stoi(line.substr(slashPos + 1));
}

// ─── Skill name -> index (0-3) ───────────────────────────────────────────────

int skillIndex(const string& skill) {
	if (skill == "phonics")            return 0;
	if (skill == "vocabulary")         return 1;
	if (skill == "comprehension")      return 2;
	if (skill == "sentence structure") return 3;
	return -1;
}

// ─── Read All Sessions ───────────────────────────────────────────────────────

int readAllSessions(string filename, Student& s,
	SessionRecord records[], int maxRecords) {
	ifstream file(filename);
	if (!file.is_open()) return 0;

	int sessionCount = 0;
	SessionRecord current;
	current.sessionNum = 0;
	current.scores = { 0, 0, 0, 0 };
	current.totals = { 0, 0, 0, 0 };
	current.levels = { 1, 1, 1, 1 };
	current.bestStreak = 0;
	for (int k = 0; k < 4; k++) current.avgTime[k] = 0;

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
				current.scores = { 0, 0, 0, 0 };
				current.totals = { 0, 0, 0, 0 };
				current.levels = records[sessionCount - 1].levels;
				current.bestStreak = 0;
				for (int k = 0; k < 4; k++) current.avgTime[k] = 0;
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
		if (line.find("BestStreak:") != string::npos) {
			current.bestStreak = stoi(line.substr(line.find(':') + 2));
			continue;
		}
		if (line.find("AvgTimePhonics:") != string::npos) {
			current.avgTime[0] = stod(line.substr(line.find(':') + 2));
			continue;
		}
		if (line.find("AvgTimeVocabulary:") != string::npos) {
			current.avgTime[1] = stod(line.substr(line.find(':') + 2));
			continue;
		}
		if (line.find("AvgTimeComprehension:") != string::npos) {
			current.avgTime[2] = stod(line.substr(line.find(':') + 2));
			continue;
		}
		if (line.find("AvgTimeSentenceStructure:") != string::npos) {
			current.avgTime[3] = stod(line.substr(line.find(':') + 2));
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

// ─── Generate Student Report ─────────────────────────────────────────────────

void generateStudentReport(Student& s, SessionRecord records[], int count) {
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
	SkillAnalysis phonicsA = analyseSkill(records, count,
		&SkillArea::phonics, &SkillTotals::phonics);
	SkillAnalysis vocabA = analyseSkill(records, count,
		&SkillArea::vocabulary, &SkillTotals::vocabulary);
	SkillAnalysis compA = analyseSkill(records, count,
		&SkillArea::comprehension, &SkillTotals::comprehension);
	SkillAnalysis ssA = analyseSkill(records, count,
		&SkillArea::sentenceStructure, &SkillTotals::sentenceStructure);

	// ── skill performance summary ──
	cout << "\nSkill Performance Summary:\n";
	cout << string(55, '-') << "\n";
	printSkillRow("Phonics", phonicsA);
	printSkillRow("Vocabulary", vocabA);
	printSkillRow("Comprehension", compA);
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
			cout << "  [!] Phonics - no improvement in last 3 sessions.\n"
			<< "      Immediate attention needed.\n\n";
		if (vocabA.flagged)
			cout << "  [!] Vocabulary - no improvement in last 3 sessions.\n"
			<< "      Immediate attention needed.\n\n";
		if (compA.flagged)
			cout << "  [!] Comprehension - no improvement in last 3 sessions.\n"
			<< "      Immediate attention needed.\n\n";
		if (ssA.flagged)
			cout << "  [!] Sentence Structure - no improvement in last 3 sessions.\n"
			<< "      Immediate attention needed.\n\n";
		cout << "Overall: " << flagCount << " skill(s) need teacher intervention.\n";
	}
	else {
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
		SessionRecord& r = records[i];

		auto fmt = [](int score, int total, int level) -> string {
			string pct = to_string(total > 0 ? (score * 100) / total : 0);
			return to_string(score) + "/" + to_string(total)
				+ " (" + pct + "%) L" + to_string(level);
			};

		cout.width(10); cout << r.sessionNum;
		cout.width(14); cout << fmt(r.scores.phonics, r.totals.phonics, r.levels.phonics);
		cout.width(16); cout << fmt(r.scores.vocabulary, r.totals.vocabulary, r.levels.vocabulary);
		cout.width(18); cout << fmt(r.scores.comprehension, r.totals.comprehension, r.levels.comprehension);
		cout.width(20); cout << fmt(r.scores.sentenceStructure, r.totals.sentenceStructure, r.levels.sentenceStructure);
		cout << "\n";
	}

	// ── response time & streaks ──
	cout << "\n" << string(55, '-') << "\n";
	cout << "Average response time per question (seconds):\n\n";

	string timeLabels[4] = { "Phonics", "Vocabulary", "Comprehension", "Sentence Structure" };
	for (int k = 0; k < 4; k++) {
		double sum = 0;
		int n = 0;
		for (int i = 0; i < count; i++) {
			if (records[i].avgTime[k] > 0) { sum += records[i].avgTime[k]; n++; }
		}
		cout << "  " << left << setw(20) << timeLabels[k];
		if (n == 0) {
			cout << "no data\n";
		}
		else {
			cout << fixed << setprecision(1)
				<< "latest " << records[count - 1].avgTime[k] << "s | average " << (sum / n) << "s\n";
		}
	}

	int longestStreak = 0, bestOverall = 0;
	for (int i = 0; i < count; i++) {
		longestStreak = max(longestStreak, records[i].bestStreak);
		bestOverall = max(bestOverall, overallPct(records[i]));
	}
	cout << "\nLongest streak: " << longestStreak << " in a row\n";
	cout << "Personal best: " << bestOverall << "%\n";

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

// ─── Roster ──────────────────────────────────────────────────────────────────

void addToRoster(const string& name) {
	ifstream in(ROSTER_FILE);
	string line;
	while (getline(in, line)) {
		if (line == name) return;   // already on roster
	}
	in.close();

	ofstream out(ROSTER_FILE, ios::app);
	if (out.is_open()) out << name << "\n";
}

int loadRoster(string names[], int maxNames) {
	ifstream in(ROSTER_FILE);
	if (!in.is_open()) return 0;

	int count = 0;
	string line;
	while (getline(in, line) && count < maxNames) {
		if (!line.empty()) names[count++] = line;
	}
	return count;
}

// ─── Class Report ────────────────────────────────────────────────────────────

void generateClassReport() {
	string names[MAX_STUDENTS];
	int rosterCount = loadRoster(names, MAX_STUDENTS);

	if (rosterCount == 0) {
		cout << "\nNo students on record yet. Run at least one session first.\n";
		return;
	}

	string skillLabels[4] = { "Phonics", "Vocabulary", "Comprehension", "Sentence Structure" };
	int SkillArea::* scoreFields[4] = {
		&SkillArea::phonics, &SkillArea::vocabulary,
		&SkillArea::comprehension, &SkillArea::sentenceStructure
	};
	int SkillTotals::* totalFields[4] = {
		&SkillTotals::phonics, &SkillTotals::vocabulary,
		&SkillTotals::comprehension, &SkillTotals::sentenceStructure
	};

	ClassEntry entries[MAX_STUDENTS];
	int n = 0;   // students actually loaded

	// ── load every student on the roster ──
	for (int i = 0; i < rosterCount; i++) {
		Student s;
		s.name = names[i];
		s.age = 0;
		s.grade = '-';

		SessionRecord records[MAX_SESSIONS];
		int sessions = readAllSessions(names[i] + ".txt", s, records, MAX_SESSIONS);
		if (sessions == 0) continue;   // file missing or empty

		ClassEntry& e = entries[n++];
		e.name = s.name;
		e.sessions = sessions;
		e.flagCount = 0;

		for (int k = 0; k < 4; k++) {
			SkillAnalysis a = analyseSkill(records, sessions, scoreFields[k], totalFields[k]);
			e.latestPct[k] = a.percentages[sessions - 1];
			e.flagged[k] = a.flagged;
			if (a.flagged) e.flagCount++;
		}

		e.firstOverall = overallPct(records[0]);
		e.lastOverall = overallPct(records[sessions - 1]);

		SkillLevels& lv = records[sessions - 1].levels;
		e.avgLevel = (lv.phonics + lv.vocabulary + lv.comprehension + lv.sentenceStructure) / 4.0;
	}

	if (n == 0) {
		cout << "\nRoster found, but no session data could be loaded.\n";
		return;
	}

	// ── header ──
	cout << "\n" << string(60, '=') << "\n";
	cout << "  CLASS REPORT\n";
	cout << string(60, '=') << "\n";
	cout << "Total students: " << n << "\n";

	// ── class average per skill + weakest skill ──
	int classAvg[4];
	int weakest = 0;
	cout << "\nClass average per skill (latest session):\n";
	for (int k = 0; k < 4; k++) {
		int sum = 0;
		for (int i = 0; i < n; i++) sum += entries[i].latestPct[k];
		classAvg[k] = sum / n;
		if (classAvg[k] < classAvg[weakest]) weakest = k;
		cout << "  " << left << setw(20) << skillLabels[k] << classAvg[k] << "%\n";
	}
	cout << "\nMost common weak area: " << skillLabels[weakest]
		<< " (class average " << classAvg[weakest] << "%)\n";

	// ── students needing attention ──
	cout << "\n" << string(60, '-') << "\n";
	cout << "Students needing attention:\n\n";
	int attentionCount = 0;
	for (int i = 0; i < n; i++) {
		if (entries[i].flagCount > 0) {
			attentionCount++;
			cout << "  [!] " << entries[i].name << " - ";
			bool first = true;
			for (int k = 0; k < 4; k++) {
				if (entries[i].flagged[k]) {
					if (!first) cout << ", ";
					cout << skillLabels[k];
					first = false;
				}
			}
			cout << "\n";
		}
	}
	if (attentionCount == 0) cout << "  None. All students with enough data are on track.\n";

	// ── not enough data ──
	bool anyShort = false;
	for (int i = 0; i < n; i++) {
		if (entries[i].sessions < 3) {
			if (!anyShort) {
				cout << "\nNot enough data yet (fewer than 3 sessions):\n";
				anyShort = true;
			}
			cout << "  - " << entries[i].name << " (" << entries[i].sessions << " session"
				<< (entries[i].sessions == 1 ? "" : "s") << ")\n";
		}
	}

	// ── most improved ──
	cout << "\n" << string(60, '-') << "\n";
	int bestIdx = -1, bestGain = 0;
	for (int i = 0; i < n; i++) {
		if (entries[i].sessions < 2) continue;
		int gain = entries[i].lastOverall - entries[i].firstOverall;
		if (bestIdx == -1 || gain > bestGain) { bestIdx = i; bestGain = gain; }
	}
	if (bestIdx == -1) {
		cout << "Most improved: not enough data (need a student with 2+ sessions).\n";
	}
	else {
		cout << "Most improved: " << entries[bestIdx].name << " ("
			<< entries[bestIdx].firstOverall << "% -> " << entries[bestIdx].lastOverall
			<< "%, " << (bestGain >= 0 ? "+" : "") << bestGain << " points)\n";
	}

	// ── average literacy level ──
	double levelSum = 0;
	for (int i = 0; i < n; i++) levelSum += entries[i].avgLevel;
	cout << "Average literacy level: " << fixed << setprecision(1)
		<< (levelSum / n) << " / " << MAX_LEVELS << "\n";

	// ── student table ──
	cout << "\n" << string(60, '-') << "\n";
	cout << left << setw(16) << "Student" << setw(10) << "Sessions"
		<< setw(10) << "Overall" << setw(8) << "Level" << "Flags\n";
	cout << string(60, '-') << "\n";
	for (int i = 0; i < n; i++) {
		cout << left << setw(16) << entries[i].name
			<< setw(10) << entries[i].sessions
			<< setw(10) << (to_string(entries[i].lastOverall) + "%")
			<< setw(8) << fixed << setprecision(1) << entries[i].avgLevel
			<< entries[i].flagCount << "\n";
	}
	cout << string(60, '=') << "\n";
}

// ─── Advance Levels ──────────────────────────────────────────────────────────

SkillLevels advanceLevels(SkillLevels current,
	SkillArea& scores, SkillTotals& totals) {
	SkillLevels next = current;

	auto shouldAdvance = [](int score, int total) -> bool {
		if (total == 0) return false;
		return (score * 100) / total >= 80;
		};

	if (shouldAdvance(scores.phonics, totals.phonics) && next.phonics < MAX_LEVELS) next.phonics++;
	if (shouldAdvance(scores.vocabulary, totals.vocabulary) && next.vocabulary < MAX_LEVELS) next.vocabulary++;
	if (shouldAdvance(scores.comprehension, totals.comprehension) && next.comprehension < MAX_LEVELS) next.comprehension++;
	if (shouldAdvance(scores.sentenceStructure, totals.sentenceStructure) && next.sentenceStructure < MAX_LEVELS) next.sentenceStructure++;

	return next;
}

// ─── Select Session Questions ────────────────────────────────────────────────

void selectSessionQuestions(int weights[4], string skillNames[4],
	int skillLevels[4], Question sessionQ[],
	int& sessionCount) {
	sessionCount = 0;

	Question pool[4][MAX_QUESTIONS];
	int poolSize[4] = { 0, 0, 0, 0 };

	for (int i = 0; i < totalQuestions; i++) {
		for (int s = 0; s < 4; s++) {
			if (allQuestions[i].skill == skillNames[s] &&
				allQuestions[i].level == skillLevels[s]) {
				pool[s][poolSize[s]++] = allQuestions[i];
			}
		}
	}

	// Fisher-Yates shuffle per skill pool
	for (int s = 0; s < 4; s++) {
		for (int i = poolSize[s] - 1; i > 0; i--) {
			int j = rand() % (i + 1);
			Question temp = pool[s][i];
			pool[s][i] = pool[s][j];
			pool[s][j] = temp;
		}
	}

	int picked[4] = { 0, 0, 0, 0 };
	for (int s = 0; s < 4; s++) {
		int take = min(weights[s], poolSize[s]);
		for (int i = 0; i < take && sessionCount < SESSION_SIZE; i++) {
			sessionQ[sessionCount++] = pool[s][picked[s]++];
		}
	}

	// fill remaining slots if weights didn't reach SESSION_SIZE
	for (int s = 0; s < 4 && sessionCount < SESSION_SIZE; s++) {
		while (picked[s] < poolSize[s] && sessionCount < SESSION_SIZE) {
			sessionQ[sessionCount++] = pool[s][picked[s]++];
		}
	}
}

// ─── Run Quiz ────────────────────────────────────────────────────────────────

void runQuiz(Question sessionQ[], int sessionCount,
	SkillArea& scores, SkillTotals& totals,
	int& bestStreak, double avgTime[4]) {
	scores = { 0, 0, 0, 0 };
	totals = { 0, 0, 0, 0 };
	bestStreak = 0;

	double timeSum[4] = { 0, 0, 0, 0 };
	int    timeCount[4] = { 0, 0, 0, 0 };
	int streak = 0;

	for (int i = 0; i < sessionCount; i++) {
		if (sessionQ[i].skill == "phonics")            totals.phonics++;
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

		// time how long the student takes to answer (not shown on screen)
		auto start = chrono::steady_clock::now();
		cin >> ans;
		cin.ignore();
		auto end = chrono::steady_clock::now();
		double secs = chrono::duration<double>(end - start).count();

		int k = skillIndex(sessionQ[i].skill);
		if (k >= 0) {
			timeSum[k] += secs;
			timeCount[k]++;
		}

		ans--;
		bool correct = (ans == sessionQ[i].correctAnswer);

		if (sessionQ[i].skill == "phonics") { if (correct) scores.phonics++; }
		else if (sessionQ[i].skill == "vocabulary") { if (correct) scores.vocabulary++; }
		else if (sessionQ[i].skill == "comprehension") { if (correct) scores.comprehension++; }
		else if (sessionQ[i].skill == "sentence structure") { if (correct) scores.sentenceStructure++; }

		// streak tracking
		if (correct) {
			streak++;
			if (streak > bestStreak) bestStreak = streak;
			if (streak == 3)      cout << "  * 3 correct in a row! Keep going!\n";
			else if (streak == 5) cout << "  * 5 in a row! Excellent!\n";
		}
		else {
			streak = 0;
		}
	}

	for (int k = 0; k < 4; k++) {
		avgTime[k] = (timeCount[k] > 0) ? timeSum[k] / timeCount[k] : 0;
	}
}

// ─── Save Session ────────────────────────────────────────────────────────────

void saveSession(Student& s, int sessionNum, SkillArea& scores,
	SkillTotals& totals, SkillLevels& levels,
	int bestStreak, const double avgTime[4], bool firstSession) {
	string filename = s.name + ".txt";
	ofstream file(filename, ios::app);
	if (!file.is_open()) {
		cout << "Error: could not save session.\n";
		return;
	}

	if (firstSession) {
		file << "Name: " << s.name << "\n";
		file << "Age: " << s.age << "\n";
		file << "Grade: " << s.grade << "\n";
	}

	file << "---\n";
	file << "Session: " << sessionNum << "\n";
	file << "Phonics: " << scores.phonics << "/" << totals.phonics << "\n";
	file << "Vocabulary: " << scores.vocabulary << "/" << totals.vocabulary << "\n";
	file << "Comprehension: " << scores.comprehension << "/" << totals.comprehension << "\n";
	file << "Sentence Structure: " << scores.sentenceStructure << "/" << totals.sentenceStructure << "\n";
	file << "LevelPhonics: " << levels.phonics << "\n";
	file << "LevelVocabulary: " << levels.vocabulary << "\n";
	file << "LevelComprehension: " << levels.comprehension << "\n";
	file << "LevelSentenceStructure: " << levels.sentenceStructure << "\n";
	file << "BestStreak: " << bestStreak << "\n";
	file << fixed << setprecision(1);
	file << "AvgTimePhonics: " << avgTime[0] << "\n";
	file << "AvgTimeVocabulary: " << avgTime[1] << "\n";
	file << "AvgTimeComprehension: " << avgTime[2] << "\n";
	file << "AvgTimeSentenceStructure: " << avgTime[3] << "\n";
	file.close();

	cout << "Session saved to " << filename << "\n";
}

// ─── Run Student Session ─────────────────────────────────────────────────────

void runStudentSession() {
	string skillNames[4] = { "phonics", "vocabulary", "comprehension", "sentence structure" };

	cout << "===== Early Literacy Intervention System =====\n\n";

	Student s;
	s.age = 0;
	s.grade = '-';

	cout << "Enter student's name: ";
	getline(cin, s.name);

	string filename = s.name + ".txt";

	SessionRecord records[MAX_SESSIONS];
	int sessionsDone = readAllSessions(filename, s, records, MAX_SESSIONS);
	bool firstSession = (sessionsDone == 0);
	int sessionNum = sessionsDone + 1;

	SkillLevels currentLevels = { 1, 1, 1, 1 };
	if (!firstSession) currentLevels = records[sessionsDone - 1].levels;

	if (firstSession) {
		cout << "New student. Enter details.\n";
		cout << "Age: ";
		cin >> s.age;
		cin.ignore();
		cout << "Grade (A/B/C etc.): ";
		cin >> s.grade;
		cin.ignore();
	}
	else {
		cout << "Welcome back, " << s.name
			<< "! Age: " << s.age
			<< " | Grade: " << s.grade
			<< " | Sessions completed: " << sessionsDone << "\n";

		cout << "\n--- Current skill levels ---\n";
		cout << "Phonics:            Level " << currentLevels.phonics << "\n";
		cout << "Vocabulary:         Level " << currentLevels.vocabulary << "\n";
		cout << "Comprehension:      Level " << currentLevels.comprehension << "\n";
		cout << "Sentence Structure: Level " << currentLevels.sentenceStructure << "\n";
	}

	// ── weights ──
	int weights[4];
	if (firstSession) {
		for (int i = 0; i < 4; i++) weights[i] = 2;
	}
	else {
		SessionRecord& last = records[sessionsDone - 1];

		string classifications[4];
		classifications[0] = classifySkill(last.scores.phonics, last.totals.phonics);
		classifications[1] = classifySkill(last.scores.vocabulary, last.totals.vocabulary);
		classifications[2] = classifySkill(last.scores.comprehension, last.totals.comprehension);
		classifications[3] = classifySkill(last.scores.sentenceStructure, last.totals.sentenceStructure);

		cout << "\n--- Skill levels from last session ---\n";
		for (int i = 0; i < 4; i++)
			cout << skillNames[i] << ": " << classifications[i] << "\n";

		int rawTotal = 0;
		for (int i = 0; i < 4; i++) {
			weights[i] = slotWeight(classifications[i]);
			rawTotal += weights[i];
		}

		if (rawTotal != SESSION_SIZE) {
			int diff = SESSION_SIZE - rawTotal;
			for (int i = 0; i < 4 && diff != 0; i++) {
				if (diff > 0 && classifications[i] == "weak") { weights[i]++; diff--; }
				else if (diff < 0 && classifications[i] == "strong") { weights[i]--; diff++; }
			}
			for (int i = 0; i < 4 && diff != 0; i++) {
				if (diff > 0) { weights[i]++; diff--; }
				else { weights[i]--; diff++; }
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
	int bestStreak;
	double avgTime[4];
	runQuiz(sessionQ, sessionCount, scores, totals, bestStreak, avgTime);

	// ── advance levels ──
	SkillLevels newLevels = advanceLevels(currentLevels, scores, totals);

	// ── results ──
	cout << "\n--- Results ---\n";
	string skillLabels[4] = { "Phonics", "Vocabulary", "Comprehension", "Sentence Structure" };
	int* scoreArr[4] = { &scores.phonics, &scores.vocabulary, &scores.comprehension, &scores.sentenceStructure };
	int* totalArr[4] = { &totals.phonics, &totals.vocabulary, &totals.comprehension, &totals.sentenceStructure };
	int* curLvl[4] = { &currentLevels.phonics, &currentLevels.vocabulary, &currentLevels.comprehension, &currentLevels.sentenceStructure };
	int* newLvl[4] = { &newLevels.phonics, &newLevels.vocabulary, &newLevels.comprehension, &newLevels.sentenceStructure };

	for (int i = 0; i < 4; i++) {
		cout << skillLabels[i] << ": " << *scoreArr[i] << "/" << *totalArr[i];
		if (*newLvl[i] > *curLvl[i])
			cout << "  * Level up! (" << *curLvl[i] << " -> " << *newLvl[i] << ")";
		cout << "\n";
	}

	saveSession(s, sessionNum, scores, totals, newLevels, bestStreak, avgTime, firstSession);
	if (firstSession) addToRoster(s.name);

	// add this session to records so the report includes it
	SessionRecord thisSession;
	thisSession.sessionNum = sessionNum;
	thisSession.scores = scores;
	thisSession.totals = totals;
	thisSession.levels = newLevels;
	thisSession.bestStreak = bestStreak;
	for (int k = 0; k < 4; k++) thisSession.avgTime[k] = avgTime[k];
	records[sessionsDone] = thisSession;
	int totalRecords = sessionsDone + 1;

	// ── overall score, streak and personal best ──
	int thisPct = overallPct(thisSession);
	cout << "\nOverall score: " << thisPct << "%\n";
	cout << "Best streak this session: " << bestStreak << " in a row\n";

	if (!firstSession) {
		int prevBest = 0;
		for (int i = 0; i < sessionsDone; i++) {
			prevBest = max(prevBest, overallPct(records[i]));
		}
		if (thisPct > prevBest)
			cout << "*** New personal best! (previous best: " << prevBest << "%) ***\n";
		else
			cout << "Personal best: " << prevBest << "%\n";
	}

	// ── intervention check on screen ──
	if (totalRecords >= 3) {
		cout << "\n--- Intervention Check ---\n";
		string skillFieldNames[4] = { "Phonics", "Vocabulary", "Comprehension", "Sentence Structure" };

		// pointer-to-member arrays for clean iteration
		int SkillArea::* scoreFields[4] = {
			&SkillArea::phonics, &SkillArea::vocabulary,
			&SkillArea::comprehension, &SkillArea::sentenceStructure
		};
		int SkillTotals::* totalFields[4] = {
			&SkillTotals::phonics, &SkillTotals::vocabulary,
			&SkillTotals::comprehension, &SkillTotals::sentenceStructure
		};

		bool anyFlag = false;
		for (int i = 0; i < 4; i++) {
			SkillAnalysis a = analyseSkill(records, totalRecords,
				scoreFields[i], totalFields[i]);
			if (a.flagged) {
				cout << "[!] " << skillFieldNames[i]
					<< " - no improvement over last 3 sessions.\n";
				anyFlag = true;
			}
		}
		if (!anyFlag) cout << "[OK] No intervention flags this session.\n";
	}

	// ── view full report ──
	cout << "\nWould you like to view the full student report? (y/n): ";
	char choice;
	cin >> choice;
	cin.ignore();

	if (choice == 'y' || choice == 'Y') {
		generateStudentReport(s, records, totalRecords);
	}
}

// ─── Main ────────────────────────────────────────────────────────────────────

int main() {
	srand(time(0));

	if (!loadQuestionsFromFile("questions.txt")) return 1;

	int choice = 0;
	while (choice != 3) {
		cout << "\n===== Early Literacy Intervention System =====\n";
		cout << "1. Run a student session\n";
		cout << "2. View class report\n";
		cout << "3. Exit\n";
		cout << "Choice: ";
		cin >> choice;
		cin.ignore();

		if (choice == 1)      runStudentSession();
		else if (choice == 2) generateClassReport();
		else if (choice != 3) cout << "Please enter 1, 2 or 3.\n";
	}

	cout << "Goodbye!\n";
	return 0;
}
