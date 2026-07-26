#include <iostream>
#include <vector>
#include <string>
#include <cctype>
#include <fstream>
#include <map>
#include <limits>

// structs

struct Position {
    int x;
    int y;

    bool operator==(const Position& other) const {
        return x == other.x && y == other.y;
    }
};

struct Guard {
    Position pos;
    char facing;
    int movementType;

    Position getMovementVector() const {
        if (facing == '>') return {1, 0};
        if (facing == '<') return {-1, 0};
        if (facing == '^') return {0, -1};
        if (facing == 'v') return {0, 1};
        return {0, 0};
    }

    void flipDirection() {
        if (facing == '>') facing = '<';
        else if (facing == '<') facing = '>';
        else if (facing == '^') facing = 'v';
        else if (facing == 'v') facing = '^';
    }

    void turnClockwise() {
        if (facing == '^') facing = '>';
        else if (facing == '>') facing = 'v';
        else if (facing == 'v') facing = '<';
        else if (facing == '<') facing = '^';
    }
};

struct Door {
    Position pos;
    int group;
};

struct Switch {
    Position pos;
    int group;
};

// helper functions

std::string toLowerCase(std::string str) {
    for (char& c : str) {
        c = std::tolower(c);
    }
    return str;
}

// level class

class Level {
private:
    std::string name;
    int rows;
    int cols;
    std::vector<std::string> grid;
    Position playerPos;
    Position goalPos;
    std::vector<Guard> guards;
    std::vector<Door> doors;
    std::vector<Switch> switches;
    std::map<int, bool> doorGroupStates;
    bool isLoaded;

    void clearInputBuffer() {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

public:
    Level() : name(""), rows(0), cols(0), playerPos{-1, -1}, goalPos{-1, -1}, isLoaded(false) {}

    Level(std::string levelName, int r, int c, std::vector<std::string> levelGrid)
        : name(levelName), rows(r), cols(c), grid(levelGrid), playerPos{-1, -1}, goalPos{-1, -1}, isLoaded(true) {
        parseGridEntities();
    }

    std::string getName() const { return name; }
    bool isValid() const { return isLoaded; }
    int getRows() const { return rows; }
    int getCols() const { return cols; }

    Position getPlayerPos() const { return playerPos; }
    Position getGoalPos() const { return goalPos; }
    const std::vector<Guard>& getGuards() const { return guards; }
    const std::vector<Door>& getDoors() const { return doors; }
    const std::vector<Switch>& getSwitches() const { return switches; }

    char getCell(int x, int y) const {
        if (isOutOfBounds({x, y})) return '#';
        return grid[y][x];
    }

    void setCell(int x, int y, char c) {
        if (!isOutOfBounds({x, y})) {
            grid[y][x] = c;
        }
    }

    void addDoor(int x, int y, char doorChar) {
        int group = std::toupper(doorChar);
        doors.push_back({{x, y}, group});
        doorGroupStates[group] = false;
        grid[y][x] = ' ';
    }

    void addSwitch(int x, int y, char switchChar) {
        int group = std::toupper(switchChar);
        switches.push_back({{x, y}, group});
        grid[y][x] = ' ';
    }

    void addGuard(int x, int y, char facing, int movType) {
        guards.push_back({{x, y}, facing, movType});
        grid[y][x] = ' ';
    }

    void setPlayer(int x, int y) {
        playerPos = {x, y};
        grid[y][x] = ' ';
    }

    void setGoal(int x, int y) {
        goalPos = {x, y};
        grid[y][x] = ' ';
    }

    void parseGridEntities() {
        guards.clear();
        doors.clear();
        switches.clear();
        
        for (int y = 0; y < rows; ++y) {
            for (int x = 0; x < cols; ++x) {
                char cell = grid[y][x];
                if (cell == '@') {
                    playerPos = {x, y};
                    grid[y][x] = ' ';
                } else if (cell == '$') {
                    goalPos = {x, y};
                    grid[y][x] = ' ';
                } else if (cell == '<' || cell == '>' || cell == '^' || cell == 'v') {
                    guards.push_back({{x, y}, cell, 1});
                    grid[y][x] = ' ';
                } else if (cell >= 'A' && cell <= 'Z') {
                    doors.push_back({{x, y}, cell});
                    doorGroupStates[cell] = false;
                    grid[y][x] = ' ';
                } else if (cell >= 'a' && cell <= 'z') {
                    switches.push_back({{x, y}, std::toupper(cell)});
                    grid[y][x] = ' ';
                }
            }
        }
    }

    bool isOutOfBounds(const Position& p) const {
        return p.y < 0 || p.y >= getRows() || p.x < 0 || p.x >= getCols();
    }

    bool isWall(const Position& p) const {
        if (isOutOfBounds(p)) return true;
        return grid[p.y][p.x] == '#';
    }

    bool isClosedDoor(const Position& p) const {
        if (isOutOfBounds(p)) return false;
        for (const auto& d : doors) {
            if (d.pos == p) {
                auto it = doorGroupStates.find(d.group);
                if (it != doorGroupStates.end()) {
                    return !it->second;
                }
                return true;
            }
        }
        return false;
    }

    void toggleGroupsAt(const Position& p) {
        for (const auto& s : switches) {
            if (s.pos == p) {
                doorGroupStates[s.group] = !doorGroupStates[s.group];
                std::cout << "\nSwitch '" << (char)std::tolower(s.group) << "' toggled door '" << (char)s.group << "'.\n";
            }
        }
        for (const auto& d : doors) {
            if (d.pos == p) {
                doorGroupStates[d.group] = !doorGroupStates[d.group];
            }
        }
    }

    bool checkGuardVision() {
        for (const auto& guard : guards) {
            Position dir = guard.getMovementVector();
            Position check = guard.pos;

            while (true) {
                check.x += dir.x;
                check.y += dir.y;

                if (isOutOfBounds(check)) break;
                if (isWall(check) || check == goalPos || isClosedDoor(check)) {
                    break;
                }

                bool guardBlocked = false;
                for (const auto& g : guards) {
                    if (g.pos == check) {
                        guardBlocked = true;
                        break;
                    }
                }
                if (guardBlocked) break;

                if (check == playerPos) {
                    return true;
                }
            }
        }
        return false;
    }

    void updateGuards() {
        for (auto& guard : guards) {
            Position dir = guard.getMovementVector();
            Position nextPos = {guard.pos.x + dir.x, guard.pos.y + dir.y};

            bool blocked = isOutOfBounds(nextPos) || isWall(nextPos) || nextPos == goalPos || isClosedDoor(nextPos);

            if (blocked) {
                if (guard.movementType == 2) {
                    guard.turnClockwise();
                } else {
                    guard.flipDirection();
                }
                dir = guard.getMovementVector();
                nextPos = {guard.pos.x + dir.x, guard.pos.y + dir.y};
            }

            if (!isOutOfBounds(nextPos) && !isWall(nextPos) && !(nextPos == goalPos) && !isClosedDoor(nextPos)) {
                guard.pos = nextPos;
            }

            toggleGroupsAt(guard.pos);
        }
    }

    void display() {
        std::vector<std::string> displayGrid = grid;
        
        for (const auto& d : doors) {
            auto it = doorGroupStates.find(d.group);
            bool isOpen = (it != doorGroupStates.end() && it->second);
            if (isOpen) {
                displayGrid[d.pos.y][d.pos.x] = ' ';
            } else {
                displayGrid[d.pos.y][d.pos.x] = (char)d.group;
            }
        }

        for (const auto& s : switches) {
            displayGrid[s.pos.y][s.pos.x] = (char)std::tolower(s.group);
        }

        if (goalPos.x >= 0 && goalPos.y >= 0) {
            displayGrid[goalPos.y][goalPos.x] = '$';
        }

        for (const auto& guard : guards) {
            displayGrid[guard.pos.y][guard.pos.x] = guard.facing;
        }

        if (playerPos.x >= 0 && playerPos.y >= 0) {
            displayGrid[playerPos.y][playerPos.x] = '@';
        }

        std::cout << "\n  ";
        for (int j = 0; j < cols; ++j) std::cout << (j % 10) << " ";
        std::cout << "\n";

        for (int i = 0; i < rows; ++i) {
            std::cout << i << " ";
            for (int j = 0; j < cols; ++j) {
                std::cout << displayGrid[i][j] << " ";
            }
            std::cout << "\n";
        }
    }

    void inspectTile() {
        int r, c;
        std::cout << "Enter row to inspect: ";
        if (!(std::cin >> r)) {
            clearInputBuffer();
            std::cout << "Invalid input.\n";
            return;
        }
        std::cout << "Enter column to inspect: ";
        if (!(std::cin >> c)) {
            clearInputBuffer();
            std::cout << "Invalid input.\n";
            return;
        }

        Position p{c, r};
        if (isOutOfBounds(p)) {
            std::cout << "Coordinates out of bounds.\n";
            return;
        }

        std::cout << "\n--- Inspection (" << r << ", " << c << ") ---\n";
        if (p == playerPos) {
            std::cout << "Object: Player (@)\n";
        } else if (p == goalPos) {
            std::cout << "Object: Goal ($)\n";
        } else {
            bool foundEntity = false;
            for (const auto& g : guards) {
                if (g.pos == p) {
                    std::cout << "Object: Guard facing " << g.facing << "\n";
                    std::cout << "Type: " << (g.movementType == 2 ? "Clockwise" : "Standard") << "\n";
                    foundEntity = true;
                }
            }
            for (const auto& d : doors) {
                if (d.pos == p) {
                    std::cout << "Object: Door '" << (char)d.group << "'\n";
                    auto it = doorGroupStates.find(d.group);
                    bool isOpen = (it != doorGroupStates.end() && it->second);
                    std::cout << "Status: " << (isOpen ? "Open" : "Closed") << "\n";
                    foundEntity = true;
                }
            }
            for (const auto& s : switches) {
                if (s.pos == p) {
                    std::cout << "Object: Switch '" << (char)std::tolower(s.group) << "'\n";
                    foundEntity = true;
                }
            }

            if (!foundEntity) {
                char tileChar = grid[r][c];
                if (tileChar == '#') {
                    std::cout << "Object: Wall (#)\n";
                } else {
                    std::cout << "Object: Empty Space\n";
                }
            }
        }
        std::cout << "-----------------------\n";
    }

    void play() {
        std::cout << "\nStarting level: " << name << "\n";
        while (true) {
            display();

            if (checkGuardVision()) {
                std::cout << "\nYou were spotted! Game Over!\n";
                return;
            }

            std::cout << "Move (W/A/S/D) or 'inspect': ";
            std::string input;
            std::cin >> input;

            if (toLowerCase(input) == "inspect") {
                inspectTile();
                continue;
            }

            if (input.length() != 1) {
                std::cout << "Invalid command!\n";
                continue;
            }

            char moveChar = std::toupper(input[0]);
            Position nextPlayerPos = playerPos;

            if (moveChar == 'W') nextPlayerPos.y--;
            else if (moveChar == 'S') nextPlayerPos.y++;
            else if (moveChar == 'A') nextPlayerPos.x--;
            else if (moveChar == 'D') nextPlayerPos.x++;
            else {
                std::cout << "Use W, A, S, or D to move.\n";
                continue;
            }

            if (isWall(nextPlayerPos)) {
                std::cout << "Path blocked by wall!\n";
                continue;
            }

            if (isClosedDoor(nextPlayerPos)) {
                std::cout << "Door is closed.\n";
                continue;
            }

            playerPos = nextPlayerPos;

            toggleGroupsAt(playerPos);

            if (playerPos == goalPos) {
                display();
                std::cout << "\nYou win!\n";
                return;
            }

            for (const auto& guard : guards) {
                if (playerPos == guard.pos) {
                    std::cout << "\nYou walked into a guard! Game Over!\n";
                    return;
                }
            }

            updateGuards();

            for (const auto& guard : guards) {
                if (playerPos == guard.pos) {
                    std::cout << "\nA guard caught you! Game Over!\n";
                    return;
                }
            }
        }
    }
};

// editor & file

void loadCreateLevel(std::vector<Level>& levels) {
    std::string levelName;
    int rows, cols;

    std::cout << "\n--- Level Editor ---\n";
    std::cout << "Enter level name: ";
    std::cin >> levelName;

    while (levelName.empty()) {
        std::cout << "Name cannot be empty: ";
        std::cin >> levelName;
    }

    std::cout << "Enter rows (min 5): ";
    while (!(std::cin >> rows) || rows < 5) {
        std::cout << "Invalid. Must be at least 5: ";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

    std::cout << "Enter columns (min 6): ";
    while (!(std::cin >> cols) || cols < 6) {
        std::cout << "Invalid. Must be at least 6: ";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

    std::vector<std::string> initGrid(rows, std::string(cols, ' '));
    for (int i = 0; i < rows; ++i) {
        initGrid[i][0] = '#';
        initGrid[i][cols - 1] = '#';
    }
    for (int j = 0; j < cols; ++j) {
        initGrid[0][j] = '#';
        initGrid[rows - 1][j] = '#';
    }

    Level newLevel(levelName, rows, cols, initGrid);

    while (true) {
        newLevel.display();

        std::cout << "\n1. Wall (#)\n";
        std::cout << "2. Player (@)\n";
        std::cout << "3. Goal ($)\n";
        std::cout << "4. Guard (^, v, <, >)\n";
        std::cout << "5. Door (A-Z)\n";
        std::cout << "6. Switch (a-z)\n";
        std::cout << "7. Erase\n";
        std::cout << "8. Inspect\n";
        std::cout << "9. Save & Exit\n";
        std::cout << "Select tool (1-9): ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cout << "Invalid input.\n";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 9) {
            std::ofstream outFile(levelName + ".lvl");
            if (!outFile) {
                std::cout << "Error: Could not save file.\n";
                continue;
            }

            outFile << rows << " " << cols << "\n";
            for (int r = 0; r < rows; ++r) {
                for (int c = 0; c < cols; ++c) {
                    if (newLevel.getCell(c, r) == '#') {
                        outFile << "Wall " << r << " " << c << "\n";
                    }
                }
            }

            Position pPos = newLevel.getPlayerPos();
            if (pPos.x >= 0 && pPos.y >= 0) {
                outFile << "Player " << pPos.x << " " << pPos.y << "\n";
            }

            Position gPos = newLevel.getGoalPos();
            if (gPos.x >= 0 && gPos.y >= 0) {
                outFile << "Goal " << gPos.x << " " << gPos.y << "\n";
            }

            for (const auto& g : newLevel.getGuards()) {
                outFile << "Guard " << g.pos.x << " " << g.pos.y << " " << g.facing << " " << g.movementType << "\n";
            }

            for (const auto& d : newLevel.getDoors()) {
                outFile << "Door " << d.pos.x << " " << d.pos.y << " " << (char)d.group << "\n";
            }

            for (const auto& s : newLevel.getSwitches()) {
                outFile << "Switch " << s.pos.x << " " << s.pos.y << " " << (char)s.group << "\n";
            }

            outFile.close();

            std::cout << "Saved as " << levelName << ".lvl\n";
            levels.push_back(newLevel);
            break;
        }

        if (choice == 8) {
            newLevel.inspectTile();
            continue;
        }

        if (choice < 1 || choice > 9) {
            std::cout << "Invalid choice.\n";
            continue;
        }

        int r, c;
        std::cout << "Row: ";
        std::cin >> r;
        std::cout << "Column: ";
        std::cin >> c;

        if (r < 0 || r >= rows || c < 0 || c >= cols) {
            std::cout << "Coordinates out of bounds.\n";
            continue;
        }

        if ((r == 0 || r == rows - 1 || c == 0 || c == cols - 1) && choice != 1) {
            std::cout << "Perimeter must remain walls.\n";
            continue;
        }

        if (choice == 1) {
            newLevel.setCell(c, r, '#');
        } else if (choice == 2) {
            newLevel.setPlayer(c, r);
        } else if (choice == 3) {
            newLevel.setGoal(c, r);
        } else if (choice == 4) {
            int movType;
            char dir;
            std::cout << "Movement Type (1: Bounce, 2: Clockwise): ";
            std::cin >> movType;
            std::cout << "Facing direction (W/A/S/D): ";
            std::cin >> dir;
            dir = std::toupper(dir);
            char symbol = '^';
            if (dir == 'W') symbol = '^';
            else if (dir == 'A') symbol = '<';
            else if (dir == 'S') symbol = 'v';
            else if (dir == 'D') symbol = '>';
            newLevel.addGuard(c, r, symbol, movType);
        } else if (choice == 5) {
            char doorChar;
            std::cout << "Door letter (A-Z): ";
            std::cin >> doorChar;
            newLevel.addDoor(c, r, doorChar);
        } else if (choice == 6) {
            char switchChar;
            std::cout << "Switch letter (a-z): ";
            std::cin >> switchChar;
            newLevel.addSwitch(c, r, switchChar);
        } else if (choice == 7) {
            if (r == 0 || r == rows - 1 || c == 0 || c == cols - 1) {
                std::cout << "Cannot erase perimeter walls.\n";
            } else {
                newLevel.setCell(c, r, ' ');
            }
        }
    }
}

void loadCustomLevel(std::vector<Level>& levels) {
    std::string filename;
    std::cout << "Enter file name: ";
    std::cin >> filename;

    if (filename.find(".lvl") == std::string::npos) {
        filename += ".lvl";
    }

    std::ifstream file(filename);
    if (!file) {
        std::cout << "Error opening file '" << filename << "'.\n";
        return;
    }

    int rows, cols;
    if (!(file >> rows >> cols)) {
        std::cout << "Error reading dimensions.\n";
        return;
    }

    std::vector<std::string> initGrid(rows, std::string(cols, ' '));
    for (int i = 0; i < rows; ++i) {
        initGrid[i][0] = '#';
        initGrid[i][cols - 1] = '#';
    }
    for (int j = 0; j < cols; ++j) {
        initGrid[0][j] = '#';
        initGrid[rows - 1][j] = '#';
    }

    Level loadedLvl(filename.substr(0, filename.find(".lvl")), rows, cols, initGrid);

    std::string objType;
    while (file >> objType) {
        if (objType == "Wall") {
            int r, c;
            file >> r >> c;
            if (r >= 0 && r < rows && c >= 0 && c < cols) {
                loadedLvl.setCell(c, r, '#');
            }
        } else if (objType == "Player") {
            int x, y;
            file >> x >> y;
            loadedLvl.setPlayer(x, y);
        } else if (objType == "Goal") {
            int x, y;
            file >> x >> y;
            loadedLvl.setGoal(x, y);
        } else if (objType == "Guard") {
            int x, y;
            char facing;
            int movType;
            file >> x >> y >> facing >> movType;
            loadedLvl.addGuard(x, y, facing, movType);
        } else if (objType == "Door") {
            int x, y;
            char group;
            file >> x >> y >> group;
            loadedLvl.addDoor(x, y, group);
        } else if (objType == "Switch") {
            int x, y;
            char group;
            file >> x >> y >> group;
            loadedLvl.addSwitch(x, y, group);
        }
    }
    file.close();

    std::cout << "Loaded level '" << filename << "'.\n";
    levels.push_back(loadedLvl);
    loadedLvl.play();
}

// main 

int main() {
    std::vector<Level> levels;

    levels.push_back(Level("A New Enemy", 5, 9, {
        "#########",
        "##@ ^   #",
        "##  > ###",
        "##      $#",
        "#########"
    }));

    {
        std::vector<std::string> grid2 = {
            "#################",
            "#@              #",
            "# ##### ####### #",
            "# #      A    # #",
            "# #     #  $  # #",
            "# #     #     # #",
            "# ##### ####### #",
            "#     a         #",
            "#################"
        };
        Level l2("The Square Sector", 9, 17, grid2);
        l2.addGuard(4, 3, '>', 2);
        levels.push_back(l2);
    }

    {
        std::vector<std::string> grid3 = {
            "#########################",
            "#@                      #",
            "# ## ################## #",
            "# #         B     c#  # #",
            "# # a       C$A       # #",
            "# #    b      <       # #",
            "# ###################   #",
            "#                       #",
            "#########################"
        };
        Level l3("The Rectangular Vault", 9, 25, grid3);
        l3.addGuard(5, 3, '>', 2);
        levels.push_back(l3);
    }

    char playAgain = 'y';
    while (playAgain == 'y' || playAgain == 'Y') {
        std::cout << " ULTRA-SPY \n";
        std::cout << "Select a level:\n";
        for (size_t i = 0; i < levels.size(); ++i) {
            std::cout << " " << (i + 1) << ") " << levels[i].getName() << "\n";
        }
        std::cout << " " << (levels.size() + 1) << ") Create Custom Level\n";
        std::cout << " " << (levels.size() + 2) << ") Load Custom Level\n";
        std::cout << "Type 'exit' to quit.\n";
        std::cout << "\nEnter choice: ";

        std::string choiceStr;
        std::cin >> std::ws;
        std::getline(std::cin, choiceStr);

        std::string lowerChoice = toLowerCase(choiceStr);
        if (lowerChoice == "exit") {
            break;
        }

        Level selectedLevel;
        bool validSelection = false;

        int choiceNum = -1;
        try {
            choiceNum = std::stoi(choiceStr);
        } catch (...) {
            choiceNum = -1;
        }

        if (choiceNum >= 1 && choiceNum <= (int)levels.size()) {
            selectedLevel = levels[choiceNum - 1];
            validSelection = true;
        } else if (choiceNum == (int)levels.size() + 1) {
            loadCreateLevel(levels);
            continue;
        } else if (choiceNum == (int)levels.size() + 2) {
            loadCustomLevel(levels);
            continue;
        } else {
            for (const auto& lvl : levels) {
                if (lowerChoice == toLowerCase(lvl.getName())) {
                    selectedLevel = lvl;
                    validSelection = true;
                    break;
                }
            }
        }

        if (validSelection) {
            selectedLevel.play();
        } else {
            std::cout << "\nInvalid selection.\n";
        }

        std::cout << "\nReturn to menu? (y/n): ";
        std::cin >> playAgain;
    }

    std::cout << "\nExiting game...\n";
    return 0;
}