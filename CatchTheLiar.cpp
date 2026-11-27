// CatchTheLiar.cpp : This file contains the 'main' function. Program execution begins and ends there.

#include <iostream>
#include <string>
#include <array>
#include <algorithm>
#include <random>
#include <limits>
#include <cctype>
#include <fstream>
#include <sstream>
#include <vector>

using namespace std;

struct Suspect {
    string name;
    string statement;
};

struct MysteryCase {
    string title;
    string story;
    array<Suspect, 3> suspects;
    string clue;
    string hint;
    string explanation;
    int liarIndex;
};

struct PlayerResult {
    string name;
    string difficulty;
    int casesSolved;
    int score;
};

const string LEADERBOARD_FILE = "leaderboard.txt";

// Load saved results from the file.
vector<PlayerResult> loadLeaderboard() {
    vector<PlayerResult> results;
    ifstream file(LEADERBOARD_FILE);
    string line;

    while (getline(file, line)) {
        stringstream ss(line);
        PlayerResult result;
        string solvedText;
        string scoreText;

        if (getline(ss, result.name, '|') &&
            getline(ss, result.difficulty, '|') &&
            getline(ss, solvedText, '|') &&
            getline(ss, scoreText)) {
            try {
                result.casesSolved = stoi(solvedText);
                result.score = stoi(scoreText);
                results.push_back(result);
            }
            catch (...) {
                // Skip a damaged or invalid record.
            }
        }
    }

    return results;
}

// Save a new result to the file.
void saveResult(const PlayerResult& result) {
    ofstream file(LEADERBOARD_FILE, ios::app);

    if (!file) {
        cout << "Error: Could not save the result.\n";
        cout << "Check that the game folder is writable.\n";
        return;
    }

    // Prevent the separator from breaking the file format.
    string safeName = result.name;
    replace(safeName.begin(), safeName.end(), '|', ' ');

    file << safeName << '|'
        << result.difficulty << '|'
        << result.casesSolved << '|'
        << result.score << '\n';

    file.close();
    cout << "Your result has been saved!\n";
}

// Display the saved results from highest to lowest.
void showLeaderboard() {
    vector<PlayerResult> results = loadLeaderboard();

    cout << "\n====================================\n";
    cout << "          TOP DETECTIVES\n";
    cout << "====================================\n";

    if (results.empty()) {
        cout << "No saved results yet. Play a game first!\n";
        return;
    }

    sort(results.begin(), results.end(),
        [](const PlayerResult& a, const PlayerResult& b) {
            if (a.score != b.score) {
                return a.score > b.score;
            }
            return a.casesSolved > b.casesSolved;
        });

    cout << "Rank | Name                 Score | Cases | Difficulty\n";
    cout << "*****************************************************\n";

    int displayed = 0;

    for (const PlayerResult& result : results) {
        if (displayed == 10) {
            break;
        }

        cout << displayed + 1 << ".    "
            << result.name
            << string(result.name.length() < 20
                ? 20 - result.name.length() : 1, ' ')
            << result.score << "/50   "
            << result.casesSolved << "/5    "
            << result.difficulty << '\n';

        displayed++;
    }
}

PlayerResult playGame(mt19937& rng) {
    string playerName;

    cout << "\nEnter your detective name: ";
    getline(cin, playerName);

    if (playerName.empty()) {
        playerName = "Detective";
    }

    array<MysteryCase, 5> cases = { {
        {
            "The Missing Cake",
            "A cake disappeared from the kitchen before the party.",
            {{
                {"Mia", "I was decorating the living room."},
                {"Liam", "I saw Maya near the kitchen."},
                {"Sarah", "I never went into the kitchen."}
            }},
            "A witness saw Sarah leaving the kitchen with an empty plate.",
            "Think about who denied entering the kitchen.",
            "Sarah lied because she claimed she never entered the kitchen.",
            2
        },
        {
            "The Stolen Phone",
            "A phone went missing during lunch.",
            {{
                {"Alex", "I was outside during lunch."},
                {"Jay", "I stayed in the classroom."},
                {"Nina", "I saw Jay leave the classroom."}
            }},
            "The classroom camera showed Jay leaving during lunch.",
            "Check whether a statement matches the camera evidence.",
            "Jay lied about staying in the classroom.",
            1
        },
        {
            "The Broken Vase",
            "A vase was broken while the family was away.",
            {{
                {"Zoe", "I was playing in the garden."},
                {"Ethan", "I did not enter the lounge."},
                {"Ava", "I saw Ethan in the lounge."}
            }},
            "Ava saw Ethan in the lounge shortly before the vase broke.",
            "Look for the statement that conflicts with the witness.",
            "Ethan lied about not entering the lounge.",
            1
        },
        {
            "The Missing Money",
            "Money disappeared from a desk in the study.",
            {{
                {"Ben", "I borrowed money from the desk."},
                {"Ella", "I never entered the study."},
                {"Noah", "I was reading in the library."}
            }},
            "Ben admitted taking money but claimed he returned it. The envelope was still empty.",
            "Which suspect admitted handling the money?",
            "Ben lied about returning the money.",
            0
        },
        {
            "The Missing Exam Paper",
            "An exam paper disappeared from the teacher's office.",
            {{
                {"Priya", "I was in the library."},
                {"Ryan", "I never entered the teacher's office."},
                {"Sam", "I saw Ryan near the office."}
            }},
            "A school camera showed Ryan entering the office.",
            "Compare Ryan's statement with the camera evidence.",
            "Ryan lied about never entering the office.",
            1
        }
    } };

    string difficulty;
    int lives = 0;
    int hintsLeft = 0;
    int score = 0;
    int casesSolved = 0;

    cout << "\nChoose your difficulty:\n";
    cout << "1. Easy   - 5 lives, 5 hints\n";
    cout << "2. Medium - 4 lives, 3 hints\n";
    cout << "3. Hard   - 3 lives, 1 hint\n";
    cout << "Enter 1, 2 or 3: ";

    while (true) {
        string choice;
        getline(cin, choice);

        if (choice == "1") {
            difficulty = "Easy";
            lives = 5;
            hintsLeft = 5;
            break;
        }
        else if (choice == "2") {
            difficulty = "Medium";
            lives = 4;
            hintsLeft = 3;
            break;
        }
        else if (choice == "3") {
            difficulty = "Hard";
            lives = 3;
            hintsLeft = 1;
            break;
        }
        else {
            cout << "Invalid choice. Enter 1, 2 or 3: ";
        }
    }

    shuffle(cases.begin(), cases.end(), rng);

    cout << "\nGood luck, Detective " << playerName << "!\n";
    cout << "Difficulty: " << difficulty << '\n';

    for (const MysteryCase& mystery : cases) {
        if (lives <= 0) {
            break;
        }

        bool solved = false;
        bool usedHint = false;

        cout << "\n====================================\n";
        cout << "CASE: " << mystery.title << '\n';
        cout << "====================================\n";
        cout << mystery.story << '\n';

        for (int i = 0; i < 3; i++) {
            cout << i + 1 << ". "
                << mystery.suspects[i].name << ": \""
                << mystery.suspects[i].statement << "\"\n";
        }

        cout << "\nEvidence: " << mystery.clue << '\n';

        while (!solved && lives > 0) {
            cout << "\nLives: " << lives
                << " | Hints: " << hintsLeft
                << " | Score: " << score << "/50\n";

            cout << "Choose suspect 1-3, or H for a hint: ";

            string answer;
            getline(cin, answer);

            if (answer == "H" || answer == "h") {
                if (hintsLeft > 0) {
                    cout << "HINT: " << mystery.hint << '\n';
                    hintsLeft--;
                    usedHint = true;
                }
                else {
                    cout << "No hints remaining!\n";
                }
                continue;
            }

            if (answer != "1" && answer != "2" && answer != "3") {
                cout << "Invalid input. Enter 1, 2, 3 or H.\n";
                continue;
            }

            int guess = stoi(answer) - 1;

            if (guess == mystery.liarIndex) {
                int pointsEarned = usedHint ? 5 : 10;

                cout << "\nCorrect! You caught "
                    << mystery.suspects[guess].name << "!\n";
                cout << "Explanation: " << mystery.explanation << '\n';
                cout << "Points earned: " << pointsEarned << '\n';

                score += pointsEarned;
                casesSolved++;
                solved = true;
            }
            else {
                lives--;
                cout << "Incorrect! You lost one life.\n";

                if (lives > 0) {
                    cout << "Study the evidence and try again.\n";
                }
                else {
                    cout << "You have run out of lives!\n";
                }
            }
        }
    }

    cout << "\n====================================\n";
    cout << "         INVESTIGATION OVER\n";
    cout << "====================================\n";
    cout << "Detective: " << playerName << '\n';
    cout << "Difficulty: " << difficulty << '\n';
    cout << "Cases solved: " << casesSolved << "/5\n";
    cout << "Final score: " << score << "/50\n";
    cout << "Lives remaining: " << lives << '\n';

    if (score >= 40) {
        cout << "Rank: MASTER DETECTIVE!\n";
    }
    else if (score >= 20) {
        cout << "Rank: EXPERIENCED INVESTIGATOR!\n";
    }
    else {
        cout << "Rank: ROOKIE DETECTIVE!\n";
    }

    PlayerResult result = {
        playerName, difficulty, casesSolved, score
    };

    saveResult(result);
    return result;
}

int main() {
    random_device rd;
    mt19937 rng(rd());

    cout << "====================================\n";
    cout << "          CATCH THE LIAR\n";
    cout << "         --- DETECTIVE MODE ---\n";
    cout << "====================================\n";

    bool running = true;

    while (running) {
        cout << "\nMAIN MENU\n";
        cout << "1. Play game\n";
        cout << "2. View leaderboard\n";
        cout << "3. Exit\n";
        cout << "Choose an option: ";

        string choice;
        getline(cin, choice);

        if (choice == "1") {
            playGame(rng);
        }
        else if (choice == "2") {
            showLeaderboard();
        }
        else if (choice == "3") {
            running = false;
            cout << "\nThanks for playing Catch the Liar!\n";
        }
        else {
            cout << "Invalid choice. Please enter 1, 2 or 3.\n";
        }
    }

    return 0;
}





























































