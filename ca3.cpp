#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <limits>
#include <cstring>
#include <algorithm>
#include <cctype>

using namespace std;

// Keep this layout and field order unchanged to read CA2 problems.dat files.
struct ProblemRecord {
    int problemId;
    char problemTitle[100];
    char difficultyLevel[20];
    char topic[60];
    char description[256];
    char constraints[256];
};

class Problem {
protected:
    int problemId;
    string problemTitle, difficultyLevel, topic, description, constraints;

public:
    Problem() : problemId(0) {}
    Problem(int id) : problemId(id) {} // int-to-class conversion
    Problem(int id, const string& title, const string& difficulty,
            const string& top, const string& desc, const string& cons)
        : problemId(id), problemTitle(title), difficultyLevel(difficulty),
          topic(top), description(desc), constraints(cons) {}

    virtual ~Problem() = default;

    int getId() const { return problemId; }
    string getDifficulty() const { return difficultyLevel; }

    // Class-to-basic conversion: a Problem can be converted to its ID.
    operator int() const { return problemId; }

    virtual string category() const { return "General Problem"; }

    virtual void display() const {
        cout << "\nID: " << problemId
             << "\nTitle: " << problemTitle
             << "\nDifficulty: " << difficultyLevel
             << "\nTopic: " << topic
             << "\nDescription: " << description
             << "\nConstraints: " << constraints
             << "\nCategory: " << category() << "\n";
    }

    virtual Problem* clone() const { return new Problem(*this); }

    ProblemRecord toRecord() const {
        ProblemRecord r{};
        r.problemId = problemId;
        strncpy(r.problemTitle, problemTitle.c_str(), sizeof(r.problemTitle)-1);
        strncpy(r.difficultyLevel, difficultyLevel.c_str(), sizeof(r.difficultyLevel)-1);
        strncpy(r.topic, topic.c_str(), sizeof(r.topic)-1);
        strncpy(r.description, description.c_str(), sizeof(r.description)-1);
        strncpy(r.constraints, constraints.c_str(), sizeof(r.constraints)-1);
        return r;
    }

    static Problem* fromRecord(const ProblemRecord& r);

    // Required operator overloads.
    friend ostream& operator<<(ostream& out, const Problem& p);
    friend istream& operator>>(istream& in, Problem& p);
    bool operator==(const Problem& other) const { return problemId == other.problemId; }
    bool operator<(const Problem& other) const { return problemId < other.problemId; }
    bool operator!=(const Problem& other) const { return !(*this == other); } // extra operator
};

class PracticeProblem : public Problem {
public:
    using Problem::Problem;
    string category() const override { return "Practice Problem"; }
    void display() const override {
        Problem::display();
        cout << "Recommended use: Individual coding practice.\n";
    }
    Problem* clone() const override { return new PracticeProblem(*this); }
};

class ContestProblem : public Problem {
public:
    using Problem::Problem;
    string category() const override { return "Contest Problem"; }
    void display() const override {
        Problem::display();
        cout << "Recommended use: Timed contest or assessment.\n";
    }
    Problem* clone() const override { return new ContestProblem(*this); }
};

ostream& operator<<(ostream& out, const Problem& p) {
    out << "[" << p.problemId << "] " << p.problemTitle
        << " | " << p.difficultyLevel << " | " << p.topic
        << " | " << p.category();
    return out;
}

istream& operator>>(istream& in, Problem& p) {
    cout << "Problem title: ";
    getline(in, p.problemTitle);
    cout << "Difficulty (Easy/Medium/Hard): ";
    getline(in, p.difficultyLevel);
    cout << "Topic: ";
    getline(in, p.topic);
    cout << "Description: ";
    getline(in, p.description);
    cout << "Constraints: ";
    getline(in, p.constraints);
    return in;
}

Problem* Problem::fromRecord(const ProblemRecord& r) {
    string difficulty = r.difficultyLevel;
    if (difficulty == "Easy" || difficulty == "easy")
        return new PracticeProblem(r.problemId, r.problemTitle, r.difficultyLevel,
                                   r.topic, r.description, r.constraints);
    return new ContestProblem(r.problemId, r.problemTitle, r.difficultyLevel,
                              r.topic, r.description, r.constraints);
}

const string DATA_FILE = "data/problems.dat";
vector<Problem*> problems;

string lowerText(string s) {
    transform(s.begin(), s.end(), s.begin(),
              [](unsigned char c){ return static_cast<char>(tolower(c)); });
    return s;
}

void clearInput() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

int readPositiveId(const string& prompt) {
    int id;
    while (true) {
        cout << prompt;
        if (cin >> id && id > 0) {
            clearInput();
            return id;
        }
        cout << "Invalid ID. Enter a positive integer.\n";
        clearInput();
    }
}

bool idExists(int id) {
    Problem key(id); // int-to-class conversion constructor
    for (const Problem* p : problems)
        if (*p == key) return true;
    return false;
}

void loadData() {
    ifstream file(DATA_FILE, ios::binary);
    if (!file) return;
    ProblemRecord r{};
    while (file.read(reinterpret_cast<char*>(&r), sizeof(r))) {
        problems.push_back(Problem::fromRecord(r));
    }
}

bool saveData() {
    ofstream file(DATA_FILE, ios::binary | ios::trunc);
    if (!file) {
        cout << "Could not open data/problems.dat for writing.\n";
        return false;
    }
    for (const Problem* p : problems) {
        ProblemRecord r = p->toRecord();
        file.write(reinterpret_cast<const char*>(&r), sizeof(r));
        if (!file) return false;
    }
    return true;
}

Problem* createByDifficulty(int id) {
    Problem temp(id);
    cin >> temp;
    string difficulty = lowerText(temp.getDifficulty());
    // The CA2 record format stores difficulty, so the derived type is inferred on reload.
    if (difficulty == "easy") {
        // Copy entered base data into a derived instance through the common input object.
        ProblemRecord r = temp.toRecord();
        return new PracticeProblem(r.problemId, r.problemTitle, r.difficultyLevel,
                                   r.topic, r.description, r.constraints);
    }
    ProblemRecord r = temp.toRecord();
    return new ContestProblem(r.problemId, r.problemTitle, r.difficultyLevel,
                              r.topic, r.description, r.constraints);
}

void addProblem() {
    int id = readPositiveId("Enter new Problem ID: ");
    if (idExists(id)) {
        cout << "Duplicate ID. A problem with this ID already exists.\n";
        return;
    }
    Problem* p = createByDifficulty(id);
    problems.push_back(p);
    if (saveData()) cout << "Problem added and saved successfully.\n";
}

void displayProblems() {
    if (problems.empty()) {
        cout << "No problem records available.\n";
        return;
    }
    sort(problems.begin(), problems.end(),
         [](const Problem* a, const Problem* b){ return *a < *b; });
    cout << "\n--- ALL CODING PROBLEMS ---\n";
    for (const Problem* p : problems) {
        cout << *p << '\n'; // overloaded <<
        p->display();       // runtime polymorphism
    }
    cout << "Total problems: " << problems.size() << '\n';
}

void searchProblem() {
    int id = readPositiveId("Enter Problem ID to search: ");
    Problem key(id);
    for (const Problem* p : problems) {
        if (*p == key) {
            cout << "Problem found:\n" << *p << '\n';
            p->display();
            return;
        }
    }
    cout << "Problem ID not found.\n";
}

void updateProblem() {
    int id = readPositiveId("Enter Problem ID to update: ");
    for (size_t i = 0; i < problems.size(); ++i) {
        if (static_cast<int>(*problems[i]) == id) { // conversion to int
            cout << "Existing record:\n";
            problems[i]->display();
            cout << "Update this record? (Y/N): ";
            char confirm;
            cin >> confirm;
            clearInput();
            if (toupper(static_cast<unsigned char>(confirm)) != 'Y') {
                cout << "Update cancelled.\n";
                return;
            }
            Problem* replacement = createByDifficulty(id);
            delete problems[i];
            problems[i] = replacement;
            if (saveData()) cout << "Problem updated successfully.\n";
            return;
        }
    }
    cout << "Problem ID not found. Nothing updated.\n";
}

void deleteProblem() {
    int id = readPositiveId("Enter Problem ID to delete: ");
    for (size_t i = 0; i < problems.size(); ++i) {
        if (static_cast<int>(*problems[i]) == id) {
            cout << "Selected record:\n";
            problems[i]->display();
            cout << "Permanently delete this problem? (Y/N): ";
            char confirm;
            cin >> confirm;
            clearInput();
            if (toupper(static_cast<unsigned char>(confirm)) != 'Y') {
                cout << "Delete cancelled. Record retained.\n";
                return;
            }
            delete problems[i];
            problems.erase(problems.begin() + static_cast<long>(i));
            if (saveData()) cout << "Problem deleted successfully.\n";
            return;
        }
    }
    cout << "Problem ID not found. Nothing deleted.\n";
}

void showMenu() {
    cout << "\n========== CODING CONTEST PROBLEM SET MANAGER ==========\n"
         << "1. Add Problem\n"
         << "2. Display All Problems\n"
         << "3. Search by ID\n"
         << "4. Update Problem\n"
         << "5. Delete Problem\n"
         << "6. Exit\n"
         << "Choice: ";
}

int main() {
    loadData();
    int choice = 0;
    do {
        showMenu();
        if (!(cin >> choice)) {
            cout << "Invalid menu input. Enter a number from 1 to 6.\n";
            clearInput();
            continue;
        }
        clearInput();
        switch (choice) {
            case 1: addProblem(); break;
            case 2: displayProblems(); break;
            case 3: searchProblem(); break;
            case 4: updateProblem(); break;
            case 5: deleteProblem(); break;
            case 6: cout << "Exiting. Saved records are retained.\n"; break;
            default: cout << "Invalid choice. Select 1 to 6.\n";
        }
    } while (choice != 6);

    for (Problem* p : problems) delete p; // virtual destructor enables safe cleanup
    problems.clear();
    return 0;
}
