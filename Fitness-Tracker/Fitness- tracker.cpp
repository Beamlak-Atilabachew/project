#include <iostream>
#include <unordered_map>
#include <vector>
#include <stack>
#include <queue>
#include <map>
#include <algorithm>
#include <iomanip>
#include <fstream>
using namespace std;

/* ===================== CONSTANTS ===================== */
const int DAYS = 7;
string dayNames[DAYS] = {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"};
string timeOptions[4] = {"None", "Morning", "Afternoon", "Evening"};

/* ===================== STRUCTURES ===================== */

struct Workout
{
    string type;
    int duration;
    int calories;
    string date;
    Workout *next;
};

struct User
{
    int userID;
    string username;
    string displayName;

    Workout *workoutHead;

    // WEEKLY WORKOUT PLANNER
    int workoutTypeCount;
    string *workoutTypes;    // Row labels
    string **weeklySchedule; // [workoutType][day], stores Morning/Afternoon/Evening
    bool **doneSchedule;     // Marks if the planned workout is done

    User *left;
    User *right;

    User(int id, string u, string d)
        : userID(id), username(u), displayName(d),
          workoutHead(NULL),
          workoutTypeCount(0),
          workoutTypes(NULL),
          weeklySchedule(NULL),
          doneSchedule(NULL),
          left(NULL), right(NULL) {}
};

/* ===================== GLOBAL STORAGE ===================== */

unordered_map<string, string> credentialTable;          // Hash
unordered_map<string, vector<Workout *>> workoutByDate; // Hash
map<int, vector<int>> friendGraph;                      // Graph

User *userBST = NULL; // BST
int userCounter = 1;

stack<User *> undoWorkoutStack;  // Stack
stack<int> goalStack;            // Stack
queue<string> notificationQueue; // Queue

/* ===================== BST ===================== */

User *insertUserBST(User *root, User *u)
{
    if (!root)
        return u;
    if (u->userID < root->userID)
        root->left = insertUserBST(root->left, u);
    else
        root->right = insertUserBST(root->right, u);
    return root;
}
User *findUserByUsername(User *root, string username)
{
    if (!root)
        return NULL;
    if (root->username == username)
        return root;
    User *l = findUserByUsername(root->left, username);
    if (l)
        return l;
    return findUserByUsername(root->right, username);
}

User *findUserByID(User *root, int id)
{
    if (!root || root->userID == id)
        return root;
    if (id < root->userID)
        return findUserByID(root->left, id);
    return findUserByID(root->right, id);
}

/* ===================== AUTH ===================== */

bool registerUser(string u, string p, string d)
{
    if (credentialTable.count(u))
    {
        cout << "Username already exists\n";
        return false;
    }
    credentialTable[u] = p;
    User *user = new User(userCounter++, u, d);
    userBST = insertUserBST(userBST, user);
    cout << "Registration successful\n";
    return true;
}

User *loginUser(string u, string p)
{
    if (!credentialTable.count(u) || credentialTable[u] != p)
    {
        cout << "Invalid credentials\n";
        return NULL;
    }
    cout << "Login successful\n";
    return findUserByUsername(userBST, u);
}

/* ===================== WORKOUT LOG ===================== */

void addWorkout(User *user, string type, int duration, int calories, string date)
{
    Workout *w = new Workout{type, duration, calories, date, NULL};
    if (!user->workoutHead)
        user->workoutHead = w;
    else
    {
        Workout *t = user->workoutHead;
        while (t->next)
            t = t->next;
        t->next = w;
    }
    workoutByDate[date].push_back(w);
    undoWorkoutStack.push(user);
    notificationQueue.push("Workout added successfully");

    // Mark the scheduled slot as done
    for (int i = 0; i < user->workoutTypeCount; i++)
    {
        if (user->workoutTypes[i] == type)
        {
            for (int d = 0; d < DAYS; d++)
            {
                if (user->weeklySchedule[i][d] != "None")
                {
                    user->doneSchedule[i][d] = true;
                }
            }
        }
    }
}

void viewWorkouts(User *user)
{
    Workout *t = user->workoutHead;
    if (!t)
    {
        cout << "No workouts logged\n";
    }
    else
    {
        cout << "\n===== Logged Workouts =====\n";
        while (t)
        {
            cout << t->date << " | " << t->type
                 << " | " << t->duration << " mins | "
                 << t->calories << " cal\n";
            t = t->next;
        }
    }

    // Also show weekly schedule with done/undone
    if (user->weeklySchedule)
    {
        cout << "\n===== Weekly Schedule =====\n";
        cout << "Workout \\ Day\t";
        for (int d = 0; d < DAYS; d++)
            cout << dayNames[d] << "\t";
        cout << endl;
        for (int i = 0; i < user->workoutTypeCount; i++)
        {
            cout << user->workoutTypes[i] << "\t\t";
            for (int d = 0; d < DAYS; d++)
            {
                if (user->weeklySchedule[i][d] == "None")
                    cout << "None\t";
                else
                    cout << user->weeklySchedule[i][d];
                if (user->doneSchedule[i][d])
                    cout << " ✔";
                else
                    cout << " ✗";
                cout << "\t";
            }
            cout << endl;
        }
    }
}

void undoLastWorkout()
{
    if (undoWorkoutStack.empty())
        return;
    User *u = undoWorkoutStack.top();
    undoWorkoutStack.pop();

    if (!u->workoutHead)
        return;
    if (!u->workoutHead->next)
    {
        delete u->workoutHead;
        u->workoutHead = NULL;
    }
    else
    {
        Workout *t = u->workoutHead;
        while (t->next->next)
            t = t->next;
        delete t->next;
        t->next = NULL;
    }
}

/* ===================== ANALYTICS ===================== */

int totalCalories(User *u)
{
    int sum = 0;
    Workout *t = u->workoutHead;
    while (t)
    {
        sum += t->calories;
        t = t->next;
    }
    return sum;
}

void workoutAnalytics(User *u)
{
    int count = 0, maxDur = 0;
    Workout *t = u->workoutHead;
    while (t)
    {
        count++;
        maxDur = max(maxDur, t->duration);
        t = t->next;
    }
    cout << "Total workouts: " << count << endl;
    cout << "Total calories: " << totalCalories(u) << endl;
    cout << "Longest workout: " << maxDur << " mins\n";
}

int workoutStreak(User *u)
{
    vector<string> dates;
    Workout *t = u->workoutHead;
    while (t)
    {
        dates.push_back(t->date);
        t = t->next;
    }
    if (dates.empty())
        return 0;
    sort(dates.begin(), dates.end());
    int streak = 1;
    for (int i = 1; i < dates.size(); i++)
        if (dates[i] != dates[i - 1])
            streak++;
    return streak;
}

void mostFrequentWorkout(User *u)
{
    unordered_map<string, int> freq;
    Workout *t = u->workoutHead;
    while (t)
    {
        freq[t->type]++;
        t = t->next;
    }
    string most;
    int maxCount = 0;
    for (auto &p : freq)
    {
        if (p.second > maxCount)
        {
            maxCount = p.second;
            most = p.first;
        }
    }
    if (maxCount > 0)
        cout << "Most frequent workout: " << most << endl;
}

/* ===================== HASH SEARCH ===================== */

void searchWorkoutByDate(string date)
{
    if (!workoutByDate.count(date))
    {
        cout << "No workouts found on " << date << endl;
        return;
    }
    cout << "Workouts on " << date << ":\n";
    for (auto w : workoutByDate[date])
        cout << w->type << " | " << w->duration << " mins | " << w->calories << " cal\n";
}

/* ===================== GOALS ===================== */

void setGoal(int g)
{
    goalStack.push(g);
    cout << "Goal set successfully\n";
}
void undoGoal()
{
    if (!goalStack.empty())
    {
        cout << "Removed goal: " << goalStack.top() << "\n";
        goalStack.pop();
    }
}
void checkGoal(User *u)
{
    if (goalStack.empty())
    {
        cout << "No goal set\n";
        return;
    }
    int goal = goalStack.top();
    int burned = totalCalories(u);
    if (burned >= goal)
        cout << "Goal achieved! 🎉\n";
    else
        cout << "Remaining calories: " << goal - burned << "\n";
}

/* ===================== GRAPH ===================== */

void addFriend(int u, int v)
{
    friendGraph[u].push_back(v);
    friendGraph[v].push_back(u);
}

void bfsFriends(int start)
{
    queue<int> q;
    unordered_map<int, bool> vis;
    q.push(start);
    vis[start] = true;
    cout << "BFS friends: ";
    while (!q.empty())
    {
        int u = q.front();
        q.pop();
        cout << u << " ";
        for (int v : friendGraph[u])
            if (!vis[v])
            {
                vis[v] = true;
                q.push(v);
            }
    }
    cout << endl;
}

void dfsFriends(int u, unordered_map<int, bool> &vis)
{
    vis[u] = true;
    cout << u << " ";
    for (int v : friendGraph[u])
        if (!vis[v])
            dfsFriends(v, vis);
}

/* ===================== WEEKLY PLANNER ===================== */

#include <iomanip> // Add at the top

#include <iomanip> // Make sure this is included at the top

#include <iomanip> // ensure this is included

void createWeeklyPlanner(User *u)
{
    cout << "\n=== Create Weekly Planner ===\n";

    // Step 1: Enter workouts
    cout << "How many different workouts do you want to plan for the week? ";
    cin >> u->workoutTypeCount;
    cin.ignore();

    u->workoutTypes = new string[u->workoutTypeCount];
    u->weeklySchedule = new string *[u->workoutTypeCount];
    u->doneSchedule = new bool *[u->workoutTypeCount];

    for (int i = 0; i < u->workoutTypeCount; i++)
    {
        cout << "Enter workout type #" << i + 1 << ": ";
        getline(cin, u->workoutTypes[i]);

        u->weeklySchedule[i] = new string[DAYS * 3];
        u->doneSchedule[i] = new bool[DAYS * 3];
        for (int j = 0; j < DAYS * 3; j++)
            u->weeklySchedule[i][j] = "None";
        for (int j = 0; j < DAYS * 3; j++)
            u->doneSchedule[i][j] = false;
    }

    // Step 2: Assign workouts to the calendar using numbers
    const string timeSlots[3] = {"Morning", "Afternoon", "Evening"};
    const int colWidth = 12;

    for (int i = 0; i < u->workoutTypeCount; i++)
    {
        cout << "\nWorkout #" << i + 1 << ": " << u->workoutTypes[i] << endl;
    }

    for (int i = 0; i < u->workoutTypeCount; i++)
    {
        cout << i + 1 << " = " << u->workoutTypes[i] << "\n";
    }
    cout << "0 = None\n";

    // Fill calendar
    for (int i = 0; i < u->workoutTypeCount; i++)
    {
        cout << "\n=== Assign \"" << u->workoutTypes[i] << "\" to your weekly calendar ===\n";

        // Display table header
        cout << setw(colWidth) << "Time Slot \\ Day";
        for (int d = 0; d < DAYS; d++)
            cout << setw(colWidth) << dayNames[d];
        cout << endl;

        for (int t = 0; t < 3; t++)
        {
            cout << setw(colWidth) << timeSlots[t];
            for (int d = 0; d < DAYS; d++)
            {
                cout << setw(colWidth) << "[]";
            }
            cout << endl;
        }

        // User input for each cell
        for (int t = 0; t < 3; t++)
        {
            for (int d = 0; d < DAYS; d++)
            {
                int choice;
                cout << dayNames[d] << " " << timeSlots[t] << " (Enter number 0-" << u->workoutTypeCount << "): ";
                cin >> choice;
                if (choice == 0)
                    u->weeklySchedule[i][d * 3 + t] = "None";
                else
                    u->weeklySchedule[i][d * 3 + t] = u->workoutTypes[choice - 1];
            }
        }
    }
    notificationQueue.push("Weekly planner created successfully!");
}

void viewWeeklyPlanner(User *u)
{
    if (!u->weeklySchedule)
    {
        cout << "No weekly planner created\n";
        return;
    }
    cout << "\n===== Weekly Planner =====\n";
    cout << "Workout \\ Day\t";
    for (int d = 0; d < DAYS; d++)
        cout << dayNames[d] << "\t";
    cout << endl;
    for (int i = 0; i < u->workoutTypeCount; i++)
    {
        cout << u->workoutTypes[i] << "\t\t";
        for (int d = 0; d < DAYS; d++)
        {
            cout << u->weeklySchedule[i][d];
            if (u->weeklySchedule[i][d] != "None")
            {
                cout << (u->doneSchedule[i][d] ? " ✔" : " ✗");
            }
            cout << "\t";
        }
        cout << endl;
    }
}

/* ===================== NOTIFICATIONS ===================== */

void showNotifications()
{
    if (notificationQueue.empty())
    {
        cout << "No notifications\n";
        return;
    }
    while (!notificationQueue.empty())
    {
        cout << "- " << notificationQueue.front() << endl;
        notificationQueue.pop();
    }
}

#include <fstream>

// Save all users
void saveUsers()
{
    ofstream f("users.txt");
    for (User *u = userBST; u != NULL;)
    { // in-order traversal
        stack<User *> s;
        User *curr = u;
        while (curr || !s.empty())
        {
            while (curr)
            {
                s.push(curr);
                curr = curr->left;
            }
            curr = s.top();
            s.pop();
            f << curr->userID << "," << curr->username << "," << curr->displayName << "\n";
            curr = curr->right;
        }
        break; // traverse only once from root
    }

    // Save credentials
    ofstream fc("credentials.txt");
    for (auto &p : credentialTable)
        fc << p.first << "," << p.second << "\n";

    // Save workouts
    ofstream fw("workouts.txt");
    for (User *u = userBST; u != NULL;)
    {
        stack<User *> s;
        User *curr = u;
        while (curr || !s.empty())
        {
            while (curr)
            {
                s.push(curr);
                curr = curr->left;
            }
            curr = s.top();
            s.pop();
            Workout *w = curr->workoutHead;
            while (w)
            {
                fw << curr->userID << "," << w->type << "," << w->duration << "," << w->calories << "," << w->date << "\n";
                w = w->next;
            }
            curr = curr->right;
        }
        break;
    }

    // Save weekly schedule
    ofstream fs("schedule.txt");
    for (User *u = userBST; u != NULL;)
    {
        stack<User *> s;
        User *curr = u;
        while (curr || !s.empty())
        {
            while (curr)
            {
                s.push(curr);
                curr = curr->left;
            }
            curr = s.top();
            s.pop();
            for (int i = 0; i < curr->workoutTypeCount; i++)
            {
                for (int d = 0; d < DAYS; d++)
                {
                    for (int t = 0; t < 3; t++)
                    {
                        fs << curr->userID << "," << i << "," << d << "," << t << "," << curr->weeklySchedule[i][d * 3 + t] << "\n";
                    }
                }
            }
            curr = curr->right;
        }
        break;
    }
}

void loadUsers()
{
    // Load credentials
    ifstream fc("credentials.txt");
    string line;
    while (getline(fc, line))
    {
        size_t pos = line.find(",");
        string u = line.substr(0, pos);
        string p = line.substr(pos + 1);
        credentialTable[u] = p;
    }

    // Load users
    ifstream fu("users.txt");
    while (getline(fu, line))
    {
        int pos1 = line.find(",");
        int pos2 = line.find(",", pos1 + 1);
        int id = stoi(line.substr(0, pos1));
        string username = line.substr(pos1 + 1, pos2 - pos1 - 1);
        string displayName = line.substr(pos2 + 1);
        User *u = new User(id, username, displayName);
        userBST = insertUserBST(userBST, u);
        userCounter = max(userCounter, id + 1);
    }

    // Load workouts
    ifstream fw("workouts.txt");
    while (getline(fw, line))
    {
        int pos1 = line.find(",");
        int pos2 = line.find(",", pos1 + 1);
        int pos3 = line.find(",", pos2 + 1);
        int pos4 = line.find(",", pos3 + 1);
        int id = stoi(line.substr(0, pos1));
        string type = line.substr(pos1 + 1, pos2 - pos1 - 1);
        int duration = stoi(line.substr(pos2 + 1, pos3 - pos2 - 1));
        int calories = stoi(line.substr(pos3 + 1, pos4 - pos3 - 1));
        string date = line.substr(pos4 + 1);

        User *u = findUserByID(userBST, id);
        addWorkout(u, type, duration, calories, date);
    }

    // Load weekly schedule
    ifstream fs("schedule.txt");
    while (getline(fs, line))
    {
        int pos1 = line.find(",");
        int pos2 = line.find(",", pos1 + 1);
        int pos3 = line.find(",", pos2 + 1);
        int pos4 = line.find(",", pos3 + 1);

        int id = stoi(line.substr(0, pos1));
        int wIndex = stoi(line.substr(pos1 + 1, pos2 - pos1 - 1));
        int dIndex = stoi(line.substr(pos2 + 1, pos3 - pos2 - 1));
        int tIndex = stoi(line.substr(pos3 + 1, pos4 - pos3 - 1));
        string val = line.substr(pos4 + 1);

        User *u = findUserByID(userBST, id);
        if (!u->weeklySchedule)
        {
            u->weeklySchedule = new string *[u->workoutTypeCount];
            u->doneSchedule = new bool *[u->workoutTypeCount];
            for (int i = 0; i < u->workoutTypeCount; i++)
            {
                u->weeklySchedule[i] = new string[DAYS * 3];
                u->doneSchedule[i] = new bool[DAYS * 3];
                for (int j = 0; j < DAYS * 3; j++)
                {
                    u->weeklySchedule[i][j] = "None";
                    u->doneSchedule[i][j] = false;
                }
            }
        }
        u->weeklySchedule[wIndex][dIndex * 3 + tIndex] = val;
    }
}

/* ===================== MAIN ===================== */

int main()
{
    loadUsers();
    User *currentUser = NULL;
    while (true)
    {
        cout << "\n===== MAIN MENU =====\n";
        cout << "1.Register\n2.Login\n3.Exit\nChoice: ";
        int c;
        cin >> c;

        if (c == 1)
        {
            string u, p, d;
            cout << "Enter Username: ";
            cin >> u;
            cout << "Enter Password: ";
            cin >> p;
            cout << "Enter Display Name: ";
            cin >> d;
            registerUser(u, p, d);
        }
        else if (c == 2)
        {
            string u, p;
            cout << "Enter Username: ";
            cin >> u;
            cout << "Enter Password: ";
            cin >> p;
            currentUser = loginUser(u, p);
            if (!currentUser)
                continue;

            // Prompt to create planner first if not done
            if (!currentUser->weeklySchedule)
            {
                cout << "You need to create a weekly planner first.\n";
                createWeeklyPlanner(currentUser);
            }

            int ch;
            do
            {
                cout << "\n===== USER DASHBOARD =====\n";
                cout << "1.Add Workout\n2.View Workouts & Weekly Planner\n3.Undo Workout\n";
                cout << "4.Workout Analytics\n5.Workout Streak\n6.Most Frequent Workout\n";
                cout << "7.Search Workout by Date\n8.Set Goal\n9.Undo Goal\n10.Check Goal\n";
                cout << "11.View Notifications\n12.Logout\nChoice: ";
                cin >> ch;

                if (ch == 1)
                {
                    cout << "\nSelect workout from your weekly planner:\n";
                    for (int i = 0; i < currentUser->workoutTypeCount; i++)
                        cout << i + 1 << ". " << currentUser->workoutTypes[i] << endl;
                    int sel;
                    cout << "Choice: ";
                    cin >> sel;
                    if (sel < 1 || sel > currentUser->workoutTypeCount)
                    {
                        cout << "Invalid\n";
                        continue;
                    }
                    string type = currentUser->workoutTypes[sel - 1];

                    int du, cal;
                    string date;
                    cout << "Duration (mins): ";
                    cin >> du;
                    cout << "Calories Burned: ";
                    cin >> cal;
                    cout << "Date (YYYY-MM-DD): ";
                    cin >> date;
                    addWorkout(currentUser, type, du, cal, date);
                }
                else if (ch == 2)
                    viewWorkouts(currentUser);
                else if (ch == 3)
                    undoLastWorkout();
                else if (ch == 4)
                    workoutAnalytics(currentUser);
                else if (ch == 5)
                    cout << "Workout Streak: " << workoutStreak(currentUser) << endl;
                else if (ch == 6)
                    mostFrequentWorkout(currentUser);
                else if (ch == 7)
                {
                    string d;
                    cout << "Enter Date (YYYY-MM-DD): ";
                    cin >> d;
                    searchWorkoutByDate(d);
                }
                else if (ch == 8)
                {
                    int g;
                    cout << "Enter Goal (calories): ";
                    cin >> g;
                    setGoal(g);
                }
                else if (ch == 9)
                    undoGoal();
                else if (ch == 10)
                    checkGoal(currentUser);
                else if (ch == 11)
                    showNotifications();
            } while (ch != 12);
        }
        else
            break;
    }
    saveUsers();
    return 0;
}
