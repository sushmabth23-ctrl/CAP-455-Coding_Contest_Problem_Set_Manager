#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <limits>
#include <type_traits>

using namespace std;

const size_t TITLE_SIZE = 100;
const size_t DIFFICULTY_SIZE = 20;
const size_t TOPIC_SIZE = 60;
const size_t DESCRIPTION_SIZE = 256;
const size_t CONSTRAINTS_SIZE = 256;

struct ProblemRecord {
    int problemId;
    char problemTitle[TITLE_SIZE];
    char difficultyLevel[DIFFICULTY_SIZE];
    char topic[TOPIC_SIZE];
    char description[DESCRIPTION_SIZE];
    char constraints[CONSTRAINTS_SIZE];
};

static_assert(is_trivially_copyable<ProblemRecord>::value,
              "ProblemRecord must be trivially copyable");

class Problem {
private:
    int problemId;
    string problemTitle, difficultyLevel, topic, description, constraints;

public:
    // Default constructor
    Problem() : problemId(0) {}

    // Parameterized constructor
    Problem(int id, const string& title, const string& difficulty,
            const string& t, const string& desc, const string& cons)
        : problemId(id), problemTitle(title), difficultyLevel(difficulty),
          topic(t), description(desc), constraints(cons) {}

    // Copy constructor
    Problem(const Problem& p)
        : problemId(p.problemId), problemTitle(p.problemTitle),
          difficultyLevel(p.difficultyLevel), topic(p.topic),
          description(p.description), constraints(p.constraints) {}

    // Destructor
    ~Problem() = default; // std::string automatically manages its own memory.

    int getId() const { return problemId; }

    ProblemRecord toRecord() const {
        ProblemRecord r{};
        r.problemId = problemId;
        strncpy(r.problemTitle, problemTitle.c_str(), TITLE_SIZE - 1);
        strncpy(r.difficultyLevel, difficultyLevel.c_str(), DIFFICULTY_SIZE - 1);
        strncpy(r.topic, topic.c_str(), TOPIC_SIZE - 1);
        strncpy(r.description, description.c_str(), DESCRIPTION_SIZE - 1);
        strncpy(r.constraints, constraints.c_str(), CONSTRAINTS_SIZE - 1);
        return r;
    }

    static Problem fromRecord(const ProblemRecord& r) {
        return Problem(r.problemId, r.problemTitle, r.difficultyLevel,
                       r.topic, r.description, r.constraints);
    }

    void display() const {
        cout << "\n----------------------------------------\n"
             << "Problem ID       : " << problemId << '\n'
             << "Problem Title    : " << problemTitle << '\n'
             << "Difficulty Level : " << difficultyLevel << '\n'
             << "Topic            : " << topic << '\n'
             << "Description      : " << description << '\n'
             << "Constraints      : " << constraints << '\n'
             << "----------------------------------------\n";
    }
};

int readPositiveInt(const string& prompt) {
    int value;
    while (true) {
        cout << prompt;
        if (cin >> value && value > 0) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }
        cout << "Invalid input. Enter a positive integer.\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

string readText(const string& prompt, size_t maxLength) {
    string value;
    while (true) {
        cout << prompt;
        getline(cin, value);
        if (!value.empty() && value.size() < maxLength)
            return value;
        cout << "Input cannot be empty and must be shorter than "
             << maxLength << " characters.\n";
    }
}

// Search records sequentially. seekg() positions the input pointer.
bool searchProblem(int id, Problem& result, streamoff& recordPosition) {
    ifstream file("../data/problems.dat", ios::binary);
    if (!file) return false;

    file.seekg(0, ios::end);
    streamoff fileSize = static_cast<streamoff>(file.tellg());

    for (streamoff pos = 0;
         pos + static_cast<streamoff>(sizeof(ProblemRecord)) <= fileSize;
         pos += sizeof(ProblemRecord)) {
        file.seekg(pos, ios::beg);
        ProblemRecord record{};
        file.read(reinterpret_cast<char*>(&record), sizeof(record));
        if (!file) break;

        if (record.problemId == id) {
            result = Problem::fromRecord(record);
            recordPosition = pos;
            return true;
        }
    }
    return false;
}

void addProblem() {
    int id = readPositiveInt("Enter Problem ID: ");
    Problem existing;
    streamoff pos = 0;

    if (searchProblem(id, existing, pos)) {
        cout << "Duplicate Problem ID. Record already exists.\n";
        return;
    }

    string title = readText("Enter Problem Title: ", TITLE_SIZE);
    string difficulty = readText("Enter Difficulty (Easy/Medium/Hard): ", DIFFICULTY_SIZE);
    string topic = readText("Enter Topic: ", TOPIC_SIZE);
    string description = readText("Enter Description: ", DESCRIPTION_SIZE);
    string constraints = readText("Enter Constraints: ", CONSTRAINTS_SIZE);

    Problem newProblem(id, title, difficulty, topic, description, constraints);
    Problem copiedProblem(newProblem); // Demonstrates copy constructor.
    ProblemRecord record = copiedProblem.toRecord();

    ofstream file("../data/problems.dat", ios::binary | ios::app);
    if (!file) {
        cout << "Unable to open data file for writing.\n";
        return;
    }
    file.write(reinterpret_cast<const char*>(&record), sizeof(record));
    if (file) cout << "Problem saved successfully.\n";
    else cout << "Error while saving the problem.\n";
}

void displayProblems() {
    ifstream file("../data/problems.dat", ios::binary);
    if (!file) {
        cout << "No problem records found. Add a problem first.\n";
        return;
    }

    file.seekg(0, ios::end);
    streamoff fileSize = static_cast<streamoff>(file.tellg());
    if (fileSize <= 0) {
        cout << "No problem records found.\n";
        return;
    }

    int count = 0;
    for (streamoff pos = 0;
         pos + static_cast<streamoff>(sizeof(ProblemRecord)) <= fileSize;
         pos += sizeof(ProblemRecord)) {
        file.seekg(pos, ios::beg);
        ProblemRecord record{};
        file.read(reinterpret_cast<char*>(&record), sizeof(record));
        if (!file) break;
        Problem::fromRecord(record).display();
        ++count;
    }
    cout << "\nTotal problems: " << count << '\n';
}

void searchById() {
    int id = readPositiveInt("Enter Problem ID to search: ");
    Problem p;
    streamoff pos = 0;
    if (searchProblem(id, p, pos)) {
        cout << "Problem found:\n";
        p.display();
    } else {
        cout << "Problem ID not found.\n";
    }
}

void updateProblem() {
    int id = readPositiveInt("Enter Problem ID to update: ");
    Problem oldProblem;
    streamoff pos = 0;

    if (!searchProblem(id, oldProblem, pos)) {
        cout << "Problem ID not found.\n";
        return;
    }

    cout << "Current record:";
    oldProblem.display();
    cout << "\nEnter updated details:\n";

    string title = readText("New Title: ", TITLE_SIZE);
    string difficulty = readText("New Difficulty: ", DIFFICULTY_SIZE);
    string topic = readText("New Topic: ", TOPIC_SIZE);
    string description = readText("New Description: ", DESCRIPTION_SIZE);
    string constraints = readText("New Constraints: ", CONSTRAINTS_SIZE);

    Problem updated(id, title, difficulty, topic, description, constraints);
    ProblemRecord record = updated.toRecord();

    fstream file("../data/problems.dat", ios::binary | ios::in | ios::out);
    if (!file) {
        cout << "Unable to open data file for updating.\n";
        return;
    }

    // seekp() positions the output pointer at the selected fixed-size record.
    file.seekp(pos, ios::beg);
    file.write(reinterpret_cast<const char*>(&record), sizeof(record));
    file.flush();

    if (file) cout << "Problem updated successfully.\n";
    else cout << "Error while updating the problem.\n";
}

int main() {
    int choice;
    cout << "========================================\n"
         << " CODING CONTEST PROBLEM SET MANAGER\n"
         << "========================================\n";

    do {
        cout << "\n============== MAIN MENU ==============\n"
             << "1. Add New Problem\n"
             << "2. Display All Problems\n"
             << "3. Search Problem By ID\n"
             << "4. Update Existing Problem\n"
             << "5. Exit\n"
             << "=======================================\n"
             << "Enter your choice: ";

        if (!(cin >> choice)) {
            cout << "Invalid choice. Enter a number.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        switch (choice) {
            case 1: addProblem(); break;
            case 2: displayProblems(); break;
            case 3: searchById(); break;
            case 4: updateProblem(); break;
            case 5: cout << "Thank you for using the application.\n"; break;
            default: cout << "Invalid choice. Please select 1 to 5.\n";
        }
    } while (choice != 5);

    return 0;
}
