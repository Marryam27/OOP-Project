#include"heist.h"
#include<iostream>
#include<string>
#include <fstream>

using namespace std;

// Removes spaces around file values so comparisons utilize clean text.
static string cleanText(string value)
{
    while (!value.empty() && (value[0] == ' ' || value[0] == '\t' || value[0] == '\r')) value.erase(0, 1);
    while (!value.empty() && (value[value.length() - 1] == ' ' || value[value.length() - 1] == '\t' || value[value.length() - 1] == '\r')) value.erase(value.length() - 1, 1);
    return value;
}
//implementation of class GameEngine
GameEngine* GameEngine::instance = nullptr;
GameEngine& GameEngine::getInstance()
{
    if (instance == nullptr) instance = new GameEngine();
    return *instance;
}
GameEngine::GameEngine()
{
    currentstate = Menu;
    playerPtr = nullptr;
    cottagePtr = nullptr;
    boardPtr = nullptr;
    rackPtr = nullptr;
}
GameEngine::~GameEngine()
{
    delete playerPtr;
    delete cottagePtr;
    delete boardPtr;
    delete rackPtr;
}
void GameEngine::displayTitle() {
    cout << "====================== THE LOCKER HEIST====================== " << endl;
}
void GameEngine::displayMainMenu()
{
    cout << "====================== MAIN MENU ======================" << endl;
    cout << "1. New Game\n2. View Leader/Score Board\n3. About\n4. Rules\n5. Exit" << endl;
    cout << "Enter your choice: ";
}
void GameEngine::run()
{
    GameFiles files;
    LeaderScoreBoard scores;

    // Create the sample data files before trying to load them.
    // Existing files are left untouched so saved/user data is preserved.
    files.createAllFiles();

    if (!files.loadAllData())
    {
        cout << "ERROR: Game data could not be loaded. Check the required text files." << endl;
        return;
    }
    files.displayAbout();
    int choice = 0;
    while (currentstate != Exit)
    {
        displayMainMenu();
        if (!(cin >> choice)) { cin.clear(); cin.ignore(10000, '\n'); cout << "ERROR: Enter a number." << endl; continue; }
        switch (choice)
        {
        case NewGame + 1: startNewGame(files); break;
        case ViewLeaderScoreBoard + 1: scores.displayScores(); break;
        case About + 1: files.displayAbout(); break;
        case Rules + 1: files.displayRules(); break;
        case ExitMenu + 1: currentstate = Exit; cout << "Thank you for playing!" << endl; break;
        default: cout << "ERROR: Invalid menu choice." << endl;
        }
        cout << endl;
    }
}

void GameEngine::startNewGame(GameFiles& files)
{
    string playerName;
    cout << "Enter detective name (use _ or . instead of spaces): ";
    cin >> playerName;
    if (playerName.empty() || playerName.find(' ') != string::npos)
        throw GameException("Detective name cannot be empty or contain spaces.");

    delete playerPtr; delete cottagePtr; delete boardPtr; delete rackPtr;
    playerPtr = new Detective(playerName, 100, 0);
    cottagePtr = new Cottage();
    boardPtr = new Scrabble();
    rackPtr = new TileRack();
    files.transferLocationData(*cottagePtr);

    // Randomly select one of the seven suspects; victim is not included.
    int culpritIndex = 1 + rand() % 7;
    CharacterData culpritData = files.getCharacterData(culpritIndex);
    string role = culpritData.role;
    int profile = 0;
    for (int i = 0; i < 7; i++) if (files.getClueProfile(i).culpritRole == role) profile = i;
    ClueData selected = files.getClueProfile(profile);
    cout << "\nInvestigation started. Maximum turns: 25 | Credibility: 100" << endl;
    cout << "You must collect all letters, form both words, and accuse the culprit." << endl;

    bool locationDone[7] = { false,false,false,false,false,false,false };
    bool characterDone[8] = { false,false,false,false,false,false,false,false };
    bool word1Correct = false, word2Correct = false;
    int turns = 0, credibility = 100;
    LeaderScoreBoard score;
    while (turns < 25 && credibility > 0 && currentstate != Won)
    {
        cout << "\n------ GAME MENU ------\n1. Visit a Location\n2. Interview a Person\n3. View Scrabble Board\n4. Form a Word\n5. Accuse a Suspect\n6. Quit\nChoice: ";
        int option; if (!(cin >> option)) { cin.clear(); cin.ignore(10000, '\n'); cout << "ERROR: Invalid input." << endl; continue; }
        if (option == 3) { cout << "Word 1: "; boardPtr->displayWord(Word1); cout << "Word 2: "; boardPtr->displayWord(Word2); continue; }
        if (option == 6) { currentstate = Menu; break; }
        if (option == 1)
        {
            cottagePtr->displayLocations(); cout << "Select location (1-7): "; int index; cin >> index; index--;
            if (index < 0 || index >= 7) { credibility -= 5; turns++; cout << "ERROR: Invalid location. Credibility -5." << endl; continue; }
            if (locationDone[index]) { char again; cout << "Already searched. Search again? (Y/N): "; cin >> again; if (again != 'Y' && again != 'y') continue; }
            LocationData ld = files.getLocationData(index); string letter;
            if (role == "Cook") letter = ld.cook; else if (role == "Guard") letter = ld.guard; else if (role == "Servant") letter = ld.servant; else if (role == "Partner_1") letter = ld.partner1; else if (role == "Partner_2") letter = ld.partner2; else if (role == "PA") letter = ld.pa; else letter = ld.child;
            int pos = ld.word1Position - 1;
            if (!letter.empty()) { try { boardPtr->placeLetter(Word1, pos, letter[0]); rackPtr->addTile(letter[0]); locationDone[index] = true; cout << "Letter " << letter[0] << " collected at position " << pos + 1 << " of Word 1." << endl; } catch (GameException e) { cout << e.what() << endl; } }
            turns++;
        }
        else if (option == 2)
        {
            cout << "\nCHARACTERS\n"; for (int i = 0; i < 8; i++) cout << i + 1 << ". " << files.getCharacterData(i).name << " (" << files.getCharacterData(i).role << ")" << (characterDone[i] ? " - Interviewed" : " - NOT Interviewed") << endl;
            cout << "Select person (1-8): "; int index; cin >> index; index--;
            if (index < 0 || index >= 8) { credibility -= 5; turns++; cout << "ERROR: Invalid person. Credibility -5." << endl; continue; }
            CharacterData cd = files.getCharacterData(index);
            if (characterDone[index]) { char again; cout << "Already interviewed. Interview again? (Y/N): "; cin >> again; if (again != 'Y' && again != 'y')continue; }
            if (cd.role == "Victim" && credibility < 80) { cout << "Credibility must be at least 80 to interview the victim." << endl; credibility -= 5; turns++; continue; }
            if ((cd.role == "Partner_1" || cd.role == "Partner_2") && credibility < 50) { cout << "Credibility must be at least 50 to interview a partner." << endl; credibility -= 5; turns++; continue; }
            if (cd.role == "PA" && credibility < 35) { cout << "Credibility must be at least 35 to interview the PA." << endl; credibility -= 5; turns++; continue; }
            if (cd.role == "Child" && credibility < 75) { cout << "Credibility must be at least 75 to interview the child." << endl; credibility -= 5; turns++; continue; }
            // The selected culprit profile determines which column is used for every interview.
            string letter;
            if (role == "Cook") letter = cd.cook;
            else if (role == "Guard") letter = cd.guard;
            else if (role == "Servant") letter = cd.servant;
            else if (role == "Partner_1") letter = cd.partner1; else if (role == "Partner_2") letter = cd.partner2;
            else if (role == "PA") letter = cd.pa;
            else letter = cd.child;
            if (!letter.empty()) { boardPtr->placeLetter(Word2, cd.word2Position - 1, letter[0]); rackPtr->addTile(letter[0]); cout << "Letter " << letter[0] << " collected at position " << cd.word2Position << " of Word 2." << endl; }
            else cout << "No letter clue is available for this character." << endl;
            characterDone[index] = true; turns++;
        }
        else if (option == 4)
        {
            cout << "Word 1: "; boardPtr->displayWord(Word1); cout << "Word 2: "; boardPtr->displayWord(Word2);
            string formed; cout << "Enter the word you want to check: "; cin >> formed;
            if ((boardPtr->isWordComplete(Word1) && formed == selected.word1) ||
                (boardPtr->isWordComplete(Word2) && formed == selected.word2))
            {
                cout << "Correct word!" << endl;
                if (formed == selected.word1) word1Correct = true;
                else word2Correct = true;
            }
            else { credibility -= 10; cout << "Wrong or incomplete word. Credibility -10." << endl; }
            turns++;
        }
        else if (option == 5)
        {
            if (!word1Correct || !word2Correct) { cout << "Form both words before accusing a suspect." << endl; turns++; continue; }
            cout << "Select suspect to accuse (1-7): "; int index; cin >> index;
            if (index < 1 || index>7) { credibility -= 5; turns++; cout << "ERROR: Invalid suspect." << endl; continue; }
            if (index == culpritIndex) { cout << "\n*** CASE SOLVED! YOU FOUND THE CULPRIT. ***" << endl; currentstate = Won; score.addScore(playerName, "WIN", credibility, 25 - turns, role, "21-11-26"); }
            else { credibility -= 5; turns++; cout << "Wrong accusation. Credibility -5." << endl; }
        }
        else { cout << "ERROR: Invalid game choice." << endl; credibility -= 5; turns++; }
        playerPtr->setCredibility(credibility); playerPtr->setTurns(turns);
        if (credibility <= 0 || turns >= 25) { currentstate = Lost; cout << "\nInvestigation failed. The culprit was " << culpritData.name << " (" << role << ")." << endl; score.addScore(playerName, "LOSE", 0, 25 - turns, role, "21-11-26"); }
    }
    currentstate = Menu;
}
//implementation of class Character
Character::Character()
{
    characterName = "";
    characterRole = "";
    nationality = "";
    isCulprit = false;
}
Character::Character(string name, string role, string nationality, bool culprit)
{
    characterName = name;
    characterRole = role;
    this->nationality = nationality;
    isCulprit = culprit;
}
void Character::setName(string name)
{
    characterName = name;
}
void Character::setRole(string role)
{
    characterRole = role;
}
void Character::setNationality(string nationality)
{
    this->nationality = nationality;
}
void Character::setCulprit(bool culprit)
{
    isCulprit = culprit;
}
string Character::getName()
{
    return characterName;
}
string Character::getRole()
{
    return characterRole;
}
string Character::getNationality()
{
    return nationality;
}
bool Character::getCulprit()
{
    return isCulprit;
}
Character::~Character()
{
}

//implementation of class Victim
Victim::Victim() : Character("", "Business Owner", "", false)
{
}
Victim::Victim(string name, string nationality)
    : Character(name, "Business Owner", nationality, false)
{
}
void Victim::display()
{
    cout << "Name: " << characterName << endl;
    cout << "Role: " << characterRole << endl;
    cout << "Nationality: " << nationality << endl;
}

//implementation of class Detective
Detective::Detective() : Character("", "Detective", "", false)
{
    credibility = 100;
    turns = 0;
}
Detective::Detective(string name, int credibility, int turns)
    : Character(name, "Detective", "", false)
{
    this->credibility = credibility;
    this->turns = turns;
}
void Detective::setCredibility(int credibility)
{
    this->credibility = credibility;
}
void Detective::setTurns(int turns)
{
    this->turns = turns;
}
int Detective::getCredibility()
{
    return credibility;
}
int Detective::getTurns()
{
    return turns;
}
void Detective::display()
{
    cout << "Name: " << characterName << endl;
    cout << "Role: " << characterRole << endl;
    cout << "Credibility: " << credibility << endl;
    cout << "Turns: " << turns << endl;
}

//implementation of class Suspect
Suspect::Suspect() : Character("", "Suspect", "", false)
{
}
Suspect::Suspect(string name, string role, string nationality, bool culprit)
    : Character(name, role, nationality, culprit)
{
}
void Suspect::display()
{
    cout << "Name: " << characterName << endl;
    cout << "Role: " << characterRole << endl;
    cout << "Nationality: " << nationality << endl;
}

//implementation of class BuissnessRelations
BusinessRelations::BusinessRelations()
    : Suspect("", "Business Relation", "", false)
{
}
BusinessRelations::BusinessRelations(string name, string role, string nationality, bool culprit)
    : Suspect(name, role, nationality, culprit)
{
}

//implementation of class HouseHelp
HouseHelp::HouseHelp()
    : Suspect("", "House Help", "", false)
{
}
HouseHelp::HouseHelp(string name, string role, string nationality, bool culprit)
    : Suspect(name, role, nationality, culprit)
{
}

//implementation of class CloseRelations
CloseRelations::CloseRelations()
    : Suspect("", "Close Relation", "", false)
{
}
CloseRelations::CloseRelations(string name, string role, string nationality, bool culprit)
    : Suspect(name, role, nationality, culprit)
{
}

//implementation of class Partner
Partner::Partner()
    : BusinessRelations("", "Partner", "", false)
{
    clueRowChar = Word1;
    letterClueChar = ' ';
    boardPosChar = 0;
}
Partner::Partner(string name, string nationality, bool culprit,
    Wordrow clueRow, char letter, int boardPos)
    : BusinessRelations(name, "Partner", nationality, culprit)
{
    clueRowChar = clueRow;
    letterClueChar = letter;
    boardPosChar = boardPos;
}

void Partner::setClueRow(Wordrow clueRow)
{
    clueRowChar = clueRow;
}

void Partner::setLetterClue(char letter)
{
    letterClueChar = letter;
}

void Partner::setBoardPos(int boardPos)
{
    boardPosChar = boardPos;
}

Wordrow Partner::getClueRow()
{
    return clueRowChar;
}

char Partner::getLetterClue()
{
    return letterClueChar;
}

int Partner::getBoardPos()
{
    return boardPosChar;
}

void Partner::display()
{
    cout << "Name: " << characterName << endl;
    cout << "Role: " << characterRole << endl;
    cout << "Nationality: " << nationality << endl;
}

//implementation of class Cook 
Cook::Cook()
    : HouseHelp("", "Cook", "", false)
{
    clueRowChar = Word1;
    letterClueChar = ' ';
    boardPosChar = 0;
}

Cook::Cook(string name, string nationality, bool culprit,
    Wordrow clueRow, char letter, int boardPos)
    : HouseHelp(name, "Cook", nationality, culprit)
{
    clueRowChar = clueRow;
    letterClueChar = letter;
    boardPosChar = boardPos;
}

void Cook::setClueRow(Wordrow clueRow)
{
    clueRowChar = clueRow;
}

void Cook::setLetterClue(char letter)
{
    letterClueChar = letter;
}

void Cook::setBoardPos(int boardPos)
{
    boardPosChar = boardPos;
}

Wordrow Cook::getClueRow()
{
    return clueRowChar;
}

char Cook::getLetterClue()
{
    return letterClueChar;
}

int Cook::getBoardPos()
{
    return boardPosChar;
}

void Cook::display()
{
    cout << "Name: " << characterName << endl;
    cout << "Role: " << characterRole << endl;
    cout << "Nationality: " << nationality << endl;
}

//implementation of class Gaurd
Guard::Guard()
    : HouseHelp("", "Guard", "", false)
{
    clueRowChar = Word1;
    letterClueChar = ' ';
    boardPosChar = 0;
}
Guard::Guard(string name, string nationality, bool culprit,
    Wordrow clueRow, char letter, int boardPos)
    : HouseHelp(name, "Guard", nationality, culprit)
{
    clueRowChar = clueRow;
    letterClueChar = letter;
    boardPosChar = boardPos;
}

void Guard::setClueRow(Wordrow clueRow)
{
    clueRowChar = clueRow;
}

void Guard::setLetterClue(char letter)
{
    letterClueChar = letter;
}

void Guard::setBoardPos(int boardPos)
{
    boardPosChar = boardPos;
}

Wordrow Guard::getClueRow()
{
    return clueRowChar;
}

char Guard::getLetterClue()
{
    return letterClueChar;
}

int Guard::getBoardPos()
{
    return boardPosChar;
}

void Guard::display()
{
    cout << "Name: " << characterName << endl;
    cout << "Role: " << characterRole << endl;
    cout << "Nationality: " << nationality << endl;
}

//implementation of class Servant
Servant::Servant()
    : HouseHelp("", "Servant", "", false)
{
    clueRowChar = Word1;
    letterClueChar = ' ';
    boardPosChar = 0;
}

//implementation of class Servant
Servant::Servant(string name, string nationality, bool culprit,
    Wordrow clueRow, char letter, int boardPos)
    : HouseHelp(name, "Servant", nationality, culprit)
{
    clueRowChar = clueRow;
    letterClueChar = letter;
    boardPosChar = boardPos;
}

void Servant::setClueRow(Wordrow clueRow)
{
    clueRowChar = clueRow;
}

void Servant::setLetterClue(char letter)
{
    letterClueChar = letter;
}

void Servant::setBoardPos(int boardPos)
{
    boardPosChar = boardPos;
}

Wordrow Servant::getClueRow()
{
    return clueRowChar;
}

char Servant::getLetterClue()
{
    return letterClueChar;
}

int Servant::getBoardPos()
{
    return boardPosChar;
}

void Servant::display()
{
    cout << "Name: " << characterName << endl;
    cout << "Role: " << characterRole << endl;
    cout << "Nationality: " << nationality << endl;
}
Child::Child()
    : CloseRelations("", "Owner's Child", "", false)
{
    clueRowChar = Word1;
    letterClueChar = ' ';
    boardPosChar = 0;
}

//implementation of class Child 
Child::Child(string name, string nationality, bool culprit,
    Wordrow clueRow, char letter, int boardPos)
    : CloseRelations(name, "Owner's Child", nationality, culprit)
{
    clueRowChar = clueRow;
    letterClueChar = letter;
    boardPosChar = boardPos;
}

void Child::setClueRow(Wordrow clueRow)
{
    clueRowChar = clueRow;
}

void Child::setLetterClue(char letter)
{
    letterClueChar = letter;
}

void Child::setBoardPos(int boardPos)
{
    boardPosChar = boardPos;
}

Wordrow Child::getClueRow()
{
    return clueRowChar;
}

char Child::getLetterClue()
{
    return letterClueChar;
}

int Child::getBoardPos()
{
    return boardPosChar;
}

void Child::display()
{
    cout << "Name: " << characterName << endl;
    cout << "Role: " << characterRole << endl;
    cout << "Nationality: " << nationality << endl;
}

//implementation of class PA
PA::PA()
    : Suspect("", "PA", "", false),
    BusinessRelations("", "PA", "", false),
    CloseRelations("", "PA", "", false)
{
    clueRowChar = Word1;
    letterClueChar = ' ';
    boardPosChar = 0;
}

PA::PA(string name, string nationality, bool culprit,
    Wordrow clueRow, char letter, int boardPos)
    : Suspect(name, "PA", nationality, culprit),
    BusinessRelations(name, "PA", nationality, culprit),
    CloseRelations(name, "PA", nationality, culprit)
{
    clueRowChar = clueRow;
    letterClueChar = letter;
    boardPosChar = boardPos;
}

void PA::setClueRow(Wordrow clueRow)
{
    clueRowChar = clueRow;
}

void PA::setLetterClue(char letter)
{
    letterClueChar = letter;
}

void PA::setBoardPos(int boardPos)
{
    boardPosChar = boardPos;
}

Wordrow PA::getClueRow()
{
    return clueRowChar;
}

char PA::getLetterClue()
{
    return letterClueChar;
}

int PA::getBoardPos()
{
    return boardPosChar;
}

void PA::display()
{
    cout << "Name: " << characterName << endl;
    cout << "Role: " << characterRole << endl;
    cout << "Nationality: " << nationality << endl;
}

//implementation of class Cottage
Cottage::Cottage()
{
    locationCache = new Location[locationCount];

    locationCache[0].locName = "Bedroom 1";
    locationCache[1].locName = "Bedroom 2";
    locationCache[2].locName = "Study Room";
    locationCache[3].locName = "Garden";
    locationCache[4].locName = "Kitchen";
    locationCache[5].locName = "Dining Room";
    locationCache[6].locName = "Living Room";

    for (int i = 0; i < locationCount; i++)
    {
        locationCache[i].letterClueLoc = ' ';
        locationCache[i].boardPosLoc = 0;
        locationCache[i].locRow = Word1;
        locationCache[i].locSearchFlag = false;
    }
}
int Cottage::getLocationCount()
{
    return locationCount;
}
Cottage::~Cottage()
{
    delete[] locationCache;
}
void Cottage::displayLocations()
{
    cout << "--------- AVAILABLE LOCATIONS ---------" << endl;

    for (int i = 0; i < locationCount; i++)
    {
        cout << i + 1 << ". " << locationCache[i].locName << endl;
    }
}
Cottage::Cottage(const Cottage& other)
{
    locationCache = new Location[locationCount];

    for (int i = 0; i < locationCount; i++)
    {
        locationCache[i] = other.locationCache[i];
    }
}
Cottage& Cottage::operator=(const Cottage& other)
{
    if (this != &other)
    {
        delete[] locationCache;

        locationCache = new Location[locationCount];

        for (int i = 0; i < locationCount; i++)
        {
            locationCache[i] = other.locationCache[i];
        }
    }

    return *this;
}
bool Cottage::isLocationSearched(int index)
{
    if (index < 0 || index >= locationCount)
    {
        return false;
    }

    return locationCache[index].locSearchFlag;
}
void Cottage::searchLocation(int index)
{
    if (index < 0 || index >= locationCount)
    {
        cout << "Invalid location!" << endl;
        return;
    }

    if (locationCache[index].locSearchFlag == true)
    {
        char choice;

        cout << "This location has already been searched." << endl;
        cout << "Do you want to search it again? (Y/N): ";
        cin >> choice;

        if (choice != 'Y' && choice != 'y')
        {
            return;
        }
    }

    cout << "Searching " << locationCache[index].locName << "..." << endl;
    cout << "Clue Letter: " << locationCache[index].letterClueLoc << endl;
    cout << "Board Position: " << locationCache[index].boardPosLoc << endl;

    locationCache[index].locSearchFlag = true;
}
void Cottage::setLocationData(int index, string name, char letter, int position)
{
    if (index < 0 || index >= locationCount)
    {
        return;
    }

    locationCache[index].locName = name;
    locationCache[index].letterClueLoc = letter;
    locationCache[index].boardPosLoc = position;
    locationCache[index].locRow = Word1;
}

//implementation of class Scrabble
Scrabble::Scrabble()
{
    board = new Tile * [2];

    board[0] = new Tile[word1Size];
    board[1] = new Tile[word2Size];

    for (int i = 0; i < word1Size; i++)
    {
        board[0][i].tileletter = ' ';
        board[0][i].filled = false;
    }

    for (int i = 0; i < word2Size; i++)
    {
        board[1][i].tileletter = ' ';
        board[1][i].filled = false;
    }
}
Scrabble::Scrabble(const Scrabble& other)
{
    board = new Tile * [2];

    board[0] = new Tile[word1Size];
    board[1] = new Tile[word2Size];

    for (int i = 0; i < word1Size; i++)
    {
        board[0][i] = other.board[0][i];
    }

    for (int i = 0; i < word2Size; i++)
    {
        board[1][i] = other.board[1][i];
    }
}
Scrabble& Scrabble::operator=(const Scrabble& other)
{
    if (this != &other)
    {
        delete[] board[0];
        delete[] board[1];
        delete[] board;

        board = new Tile * [2];

        board[0] = new Tile[word1Size];
        board[1] = new Tile[word2Size];

        for (int i = 0; i < word1Size; i++)
        {
            board[0][i] = other.board[0][i];
        }

        for (int i = 0; i < word2Size; i++)
        {
            board[1][i] = other.board[1][i];
        }
    }

    return *this;
}
Scrabble::~Scrabble()
{
    delete[] board[0];
    delete[] board[1];
    delete[] board;
}
void Scrabble::placeLetter(Wordrow row, int position, char letter)
{
    int rowIndex;
    int size;

    if (row == Word1)
    {
        rowIndex = 0;
        size = word1Size;
    }
    else
    {
        rowIndex = 1;
        size = word2Size;
    }

    if (position < 0 || position >= size)
    {
        cout << "Invalid board position!" << endl;
        return;
    }

    if (board[rowIndex][position].filled == true)
    {
        cout << "This position is already filled!" << endl;
        return;
    }

    board[rowIndex][position].tileletter = letter;
    board[rowIndex][position].filled = true;
}
void Scrabble::displayWord(Wordrow row)
{
    int rowIndex;
    int size;

    if (row == Word1)
    {
        rowIndex = 0;
        size = word1Size;
    }
    else
    {
        rowIndex = 1;
        size = word2Size;
    }

    for (int i = 0; i < size; i++)
    {
        if (board[rowIndex][i].filled == true)
        {
            cout << board[rowIndex][i].tileletter << " ";
        }
        else
        {
            cout << "_ ";
        }
    }

    cout << endl;
}
bool Scrabble::isWordComplete(Wordrow row)
{
    int rowIndex;
    int size;

    if (row == Word1)
    {
        rowIndex = 0;
        size = word1Size;
    }
    else
    {
        rowIndex = 1;
        size = word2Size;
    }

    for (int i = 0; i < size; i++)
    {
        if (board[rowIndex][i].filled == false)
        {
            return false;
        }
    }

    return true;
}

//implemenatation of class TileRack
TileRack::TileRack()
{
    tiles = new Tile[rackSize];
    tileCount = 0;

    for (int i = 0; i < rackSize; i++)
    {
        tiles[i].tileletter = ' ';
        tiles[i].filled = false;
    }
}

TileRack::~TileRack()
{
    delete[] tiles;
}
TileRack::TileRack(const TileRack& other)
{
    tiles = new Tile[rackSize];
    tileCount = other.tileCount;

    for (int i = 0; i < rackSize; i++)
    {
        tiles[i] = other.tiles[i];
    }
}
TileRack& TileRack::operator=(const TileRack& other)
{
    if (this != &other)
    {
        delete[] tiles;

        tiles = new Tile[rackSize];
        tileCount = other.tileCount;

        for (int i = 0; i < rackSize; i++)
        {
            tiles[i] = other.tiles[i];
        }
    }

    return *this;
}
bool TileRack::addTile(char letter)
{
    if (isFull())
    {
        cout << "Rack is full!" << endl;
        return false;
    }

    for (int i = 0; i < rackSize; i++)
    {
        if (tiles[i].filled == false)
        {
            tiles[i].tileletter = letter;
            tiles[i].filled = true;
            tileCount++;

            return true;
        }
    }

    return false;
}
bool TileRack::removeTile(int position)
{
    if (position < 0 || position >= rackSize)
    {
        cout << "Invalid position!" << endl;
        return false;
    }

    if (tiles[position].filled == false)
    {
        cout << "This position is empty!" << endl;
        return false;
    }

    tiles[position].tileletter = ' ';
    tiles[position].filled = false;
    tileCount--;

    return true;
}
void TileRack::displayRack()
{
    cout << "--------- TILE RACK ---------" << endl;

    for (int i = 0; i < rackSize; i++)
    {
        if (tiles[i].filled == true)
        {
            cout << "Position " << i + 1 << ": "
                << tiles[i].tileletter << endl;
        }
    }

    if (isEmpty())
    {
        cout << "Rack is empty!" << endl;
    }
}
bool TileRack::isFull()
{
    return tileCount == rackSize;
}

bool TileRack::isEmpty()
{
    return tileCount == 0;
}

int TileRack::getTileCount()
{
    return tileCount;
}

//implementation of class LeaderScoreBoard
void LeaderScoreBoard::addScore(string detectiveName, string result,
    int credibility, int turnsLeft, string culprit, string date)
{
    ofstream file("scoreBoard.txt", ios::app);

    if (!file.is_open())
    {
        cout << "Unable to open score board file!" << endl;
        return;
    }

    file << detectiveName << " | "
        << result << " | "
        << credibility << " | "
        << turnsLeft << " | "
        << culprit << " | "
        << date << endl;

    file.close();

    cout << "Score saved successfully!" << endl;
}

void LeaderScoreBoard::displayScores()
{
    ifstream file("scoreBoard.txt");

    if (!file)
    {
        cout << "Unable to open score board file!" << endl;
        return;
    }

    string line;

    cout << "------------ LEADER BOARD ------------" << endl;

    while (getline(file, line))
    {
        cout << line << endl;
    }

    file.close();
}

//implementation of class GameFiles

// Creates a file from supplied default data only when it is missing or empty.
// Existing files are preserved so previously saved game data is not overwritten.
void GameFiles::createFile(string filename, string header, int lineCount)
{
    (void)header;
    (void)lineCount;
    ifstream check(filename.c_str());
    string firstLine;
    if (check.is_open() && getline(check, firstLine) && !firstLine.empty())
    {
        check.close();
        return;
    }
    check.close();

    cout << "Creating missing game file: " << filename << endl;
    ofstream file(filename.c_str());
    if (!file.is_open())
    {
        cout << "ERROR: Could not create " << filename << endl;
        return;
    }

    if (filename == "clue.txt")
    {
        file << "Culprit_Role|Word_1|Word_2\n"
            << "Cook|KITCHEN|COOKBOOK\n"
            << "Guard|WATCHER|SENTINEL\n"
            << "Servant|BUTLERS|HOUSEKEEP\n"
            << "Partner_1|BUSINES|INVESTOR\n"
            << "Partner_2|FINANCE|ACCOUNTS\n"
            << "PA|PHARAOH|PYRAMIDS\n"
            << "Child|STUDENT|PLAYTIME\n";
    }
    else if (filename == "locations.txt")
    {
        file << "Place|W1Pos|Cook|Guard|Servant|Partner_1|Partner_2|PA|Child\n"
            << "Bedroom_1|1|K|W|B|B|F|P|S\n"
            << "Bedroom_2|2|I|A|U|U|I|H|T\n"
            << "Study_Room|3|T|T|T|S|N|A|U\n"
            << "Garden|4|C|C|L|I|A|R|D\n"
            << "Kitchen|5|H|H|E|N|N|A|E\n"
            << "Dining_Room|6|E|E|R|E|C|O|N\n"
            << "Living_Room|7|N|R|S|S|E|H|T\n";
    }
    else if (filename == "characters.txt")
    {
        file << "Name|Role|Nationality|W2Pos|Cook|Guard|Servant|Partner_1|Partner_2|PA|Child|isCulprit\n"
            << "Jean|Business_Owner|French|1|C|S|H|I|A|P|P|0\n"
            << "Alfred|Cook|Italian|2|O|E|O|N|C|Y|L|0\n"
            << "George|Guard|German|3|O|N|U|V|C|R|A|0\n"
            << "Robert|Servant|British|4|K|T|S|E|O|A|Y|0\n"
            << "Sarah|Partner_1|American|5|B|I|E|S|U|M|T|0\n"
            << "Daniel|Partner_2|Russian|6|O|N|P|T|N|I|I|0\n"
            << "Ahmed|PA|Egyptian|7|O|E|E|O|T|D|M|0\n"
            << "Noah|Child|French|8|K|L|P|R|S|S|E|0\n";
    }
    else if (filename == "rules.txt")
    {
        file << "Max_Turns=25\nStarting_Credibility=100\nEvery_Wrong_Turn=-5\n"
            << "Every_Wrong_Word=-10\nWin_Condition=Accuse_Correct_Culprit\n"
            << "Lose_Condition=Credibility_Zero_Or_Turns_Exhausted\n";
    }
    else if (filename == "scoreBoard.txt")
    {
        file << "Detective|Result|Credibility|Turns_Left|Culprit|Date\n";
    }
    else if (filename == "about.txt")
    {
        file << "===============THE LOCKER HEIST===============\nA Detective Game backed by OOP Principles\n"
            << "\nABOUT THE GAME\n"
            << "A wealthy business owner hosted a party at their cottage. During the party, a locker hidden behind a bookshelf in the study room was robbed. The locker contained valuable documents and assets. Eight people were present in the cottage that night and one of them is the culprit.\n"
            << "\nYour mission is to identify the culprit before your credibility runs out. Visit locations, interview people, collect letters, form both words, and accuse the culprit.\n";
    }
    file.close();
}

// Creates the required game files at startup using the manual's sample data.
// Existing non-empty files are not overwritten.
void GameFiles::createAllFiles()
{
    createFile("about.txt", "", 0);
    createFile("rules.txt", "", 0);
    createFile("clue.txt", "", 0);
    createFile("locations.txt", "", 0);
    createFile("characters.txt", "", 0);
    createFile("scoreBoard.txt", "", 0);
}

// Opens any text file and prints it line by line under a heading.
// Returns false if the file cannot be opened.
bool GameFiles::displayFile(string filename, string heading)
{
    ifstream file(filename);

    if (!file.is_open())
    {
        cout << "ERROR: File not found: " << filename << endl;
        return false;
    }

    string line;

    cout << endl << "------------ " << heading << " ------------" << endl;

    while (getline(file, line))
    {
        cout << line << endl;
    }

    file.close();
    return true;
}

// Each function below forwards its file name and heading to displayFile.
void GameFiles::displayAbout() { displayFile("about.txt", "ABOUT THE GAME"); }
void GameFiles::displayCharacters() { displayFile("characters.txt", "CHARACTERS"); }
void GameFiles::displayLocations() { displayFile("locations.txt", "LOCATIONS"); }
void GameFiles::displayClue() { displayFile("clue.txt", "CLUE INFORMATION"); }
void GameFiles::displayRules() { displayFile("rules.txt", "GAME RULES"); }

// Returns the text after the '=' sign in a line like "Max_Turns=25".
// If there is no '=', the line is returned unchanged.
string GameFiles::getValue(string line)
{
    int pos = line.find('=');

    if (pos == -1)
    {
        return line;
    }

    return line.substr(pos + 1);
}

// Reads clue.txt into the clueProfiles array (skips the header line).
// Returns false if the file is missing or a line is incomplete.
bool GameFiles::loadClueData()
{
    ifstream file("clue.txt");

    if (!file.is_open())
    {
        cout << "ERROR: Could not open clue.txt" << endl;
        return false;
    }

    string line;
    getline(file, line);                 // skip the header line

    for (int i = 0; i < 7; i++)
    {
        if (!getline(file, clueProfiles[i].culpritRole, '|') ||
            !getline(file, clueProfiles[i].word1, '|') ||
            !getline(file, clueProfiles[i].word2))
        {
            cout << "ERROR: Invalid clue data!" << endl;
            file.close();
            return false;
        }
        clueProfiles[i].culpritRole = cleanText(clueProfiles[i].culpritRole);
        clueProfiles[i].word1 = cleanText(clueProfiles[i].word1);
        clueProfiles[i].word2 = cleanText(clueProfiles[i].word2);
    }

    file.close();
    cout << "Clue data loaded successfully!" << endl;
    return true;
}

// Prints all 7 clue profiles stored in memory.
// Used to check that clue.txt was read correctly.
void GameFiles::displayClueData()
{
    for (int i = 0; i < 7; i++)
    {
        cout << "Profile " << i + 1 << endl;
        cout << "Culprit Role: " << clueProfiles[i].culpritRole << endl;
        cout << "Word 1: " << clueProfiles[i].word1 << endl;
        cout << "Word 2: " << clueProfiles[i].word2 << endl;
        cout << endl;
    }
}

// Reads locations.txt into the locationData array (skips the header line).
// Returns false if the file is missing or a line is incomplete.
bool GameFiles::loadLocationData()
{
    ifstream file("locations.txt");

    if (!file.is_open())
    {
        cout << "ERROR: Could not open locations.txt" << endl;
        return false;
    }

    string line;
    string position;

    getline(file, line);                 // skip the header line

    for (int i = 0; i < 7; i++)
    {
        if (!getline(file, locationData[i].place, '|') ||
            !getline(file, position, '|') ||
            !getline(file, locationData[i].cook, '|') ||
            !getline(file, locationData[i].guard, '|') ||
            !getline(file, locationData[i].servant, '|') ||
            !getline(file, locationData[i].partner1, '|') ||
            !getline(file, locationData[i].partner2, '|') ||
            !getline(file, locationData[i].pa, '|') ||
            !getline(file, locationData[i].child))
        {
            cout << "ERROR: Invalid location data!" << endl;
            file.close();
            return false;
        }

        locationData[i].place = cleanText(locationData[i].place);
        locationData[i].cook = cleanText(locationData[i].cook);
        locationData[i].guard = cleanText(locationData[i].guard);
        locationData[i].servant = cleanText(locationData[i].servant);
        locationData[i].partner1 = cleanText(locationData[i].partner1);
        locationData[i].partner2 = cleanText(locationData[i].partner2);
        locationData[i].pa = cleanText(locationData[i].pa);
        locationData[i].child = cleanText(locationData[i].child);
        locationData[i].word1Position = stoi(position);   // text to number
    }

    file.close();
    cout << "Location data loaded successfully!" << endl;
    return true;
}

// Prints all 7 locations stored in memory.
// Used to check that locations.txt was read correctly.
void GameFiles::displayLocationData()
{
    for (int i = 0; i < 7; i++)
    {
        cout << endl;
        cout << "Location " << i + 1 << endl;
        cout << "Place: " << locationData[i].place << endl;
        cout << "Word 1 Position: " << locationData[i].word1Position << endl;
        cout << "Cook: " << locationData[i].cook << endl;
        cout << "Guard: " << locationData[i].guard << endl;
        cout << "Servant: " << locationData[i].servant << endl;
        cout << "Partner 1: " << locationData[i].partner1 << endl;
        cout << "Partner 2: " << locationData[i].partner2 << endl;
        cout << "PA: " << locationData[i].pa << endl;
        cout << "Child: " << locationData[i].child << endl;
    }
}

// Reads characters.txt into the characterData array (skips the header line).
// Returns false if the file is missing or a line is incomplete.
bool GameFiles::loadCharacterData()
{
    ifstream file("characters.txt");

    if (!file.is_open())
    {
        cout << "ERROR: Could not open characters.txt" << endl;
        return false;
    }

    string line;
    string position;
    string culprit;

    getline(file, line);                 // skip the header line

    for (int i = 0; i < 8; i++)
    {
        if (!getline(file, characterData[i].name, '|') ||
            !getline(file, characterData[i].role, '|') ||
            !getline(file, characterData[i].nationality, '|') ||
            !getline(file, position, '|') ||
            !getline(file, characterData[i].cook, '|') ||
            !getline(file, characterData[i].guard, '|') ||
            !getline(file, characterData[i].servant, '|') ||
            !getline(file, characterData[i].partner1, '|') ||
            !getline(file, characterData[i].partner2, '|') ||
            !getline(file, characterData[i].pa, '|') ||
            !getline(file, characterData[i].child, '|') ||
            !getline(file, culprit))
        {
            cout << "ERROR: Invalid character data!" << endl;
            file.close();
            return false;
        }

        characterData[i].name = cleanText(characterData[i].name);
        characterData[i].role = cleanText(characterData[i].role);
        characterData[i].nationality = cleanText(characterData[i].nationality);
        characterData[i].cook = cleanText(characterData[i].cook);
        characterData[i].guard = cleanText(characterData[i].guard);
        characterData[i].servant = cleanText(characterData[i].servant);
        characterData[i].partner1 = cleanText(characterData[i].partner1);
        characterData[i].partner2 = cleanText(characterData[i].partner2);
        characterData[i].pa = cleanText(characterData[i].pa);
        characterData[i].child = cleanText(characterData[i].child);
        characterData[i].word2Position = stoi(position);
        characterData[i].isCulprit = (stoi(culprit) == 1);
    }

    file.close();
    cout << "Character data loaded successfully!" << endl;
    return true;
}

// Prints all 8 characters stored in memory.
// Used to check that characters.txt was read correctly.
void GameFiles::displayCharacterData()
{
    for (int i = 0; i < 8; i++)
    {
        cout << endl;
        cout << "Character " << i + 1 << endl;
        cout << "Name: " << characterData[i].name << endl;
        cout << "Role: " << characterData[i].role << endl;
        cout << "Nationality: " << characterData[i].nationality << endl;
        cout << "Word 2 Position: " << characterData[i].word2Position << endl;
        cout << "Cook: " << characterData[i].cook << endl;
        cout << "Guard: " << characterData[i].guard << endl;
        cout << "Servant: " << characterData[i].servant << endl;
        cout << "Partner 1: " << characterData[i].partner1 << endl;
        cout << "Partner 2: " << characterData[i].partner2 << endl;
        cout << "PA: " << characterData[i].pa << endl;
        cout << "Child: " << characterData[i].child << endl;
        cout << "Is Culprit: " << characterData[i].isCulprit << endl;
    }
}

// Reads the 6 lines of rules.txt into gameRules.
// getValue removes the text before '=' so only the value is stored.
bool GameFiles::loadRules()
{
    ifstream file("rules.txt");
    if (!file.is_open())
    {
        gameRules.maxTurns = "25";
        gameRules.startingCredibility = "100";
        gameRules.wrongTurnPenalty = "5";
        gameRules.wrongWordPenalty = "10";
        gameRules.winCondition = "Accuse Correct Culprit";
        gameRules.loseCondition = "Credibility is Zero or Turns Exhausted";
        cout << "ERROR: rules.txt missing. Default rules loaded." << endl;
        return true;
    }
    string line;
    string values[6];
    for (int i = 0; i < 6; i++)
    {
        if (!getline(file, line))
        {
            file.close();
            gameRules.maxTurns = "25";
            gameRules.startingCredibility = "100";
            gameRules.wrongTurnPenalty = "5";
            gameRules.wrongWordPenalty = "10";
            gameRules.winCondition = "Accuse Correct Culprit";
            gameRules.loseCondition = "Credibility is Zero or Turns Exhausted";
            cout << "ERROR: rules.txt corrupted. Default rules loaded." << endl;
            return true;
        }
        values[i] = getValue(line);
    }
    file.close();
    try { stoi(values[0]); stoi(values[1]); stoi(values[2]); stoi(values[3]); }
    catch (...) {
        gameRules.maxTurns = "25"; gameRules.startingCredibility = "100";
        gameRules.wrongTurnPenalty = "5"; gameRules.wrongWordPenalty = "10";
        gameRules.winCondition = "Accuse Correct Culprit";
        gameRules.loseCondition = "Credibility is Zero or Turns Exhausted";
        cout << "ERROR: rules.txt corrupted. Default rules loaded." << endl;
        return true;
    }
    gameRules.maxTurns = values[0]; gameRules.startingCredibility = values[1];
    gameRules.wrongTurnPenalty = values[2]; gameRules.wrongWordPenalty = values[3];
    gameRules.winCondition = values[4]; gameRules.loseCondition = values[5];
    cout << "Rules loaded successfully!" << endl;
    return true;
}

// Prints the rules stored in memory.
// Used to check that rules.txt was read correctly.
void GameFiles::displayLoadedRules()
{
    cout << endl;
    cout << "Maximum Turns: " << gameRules.maxTurns << endl;
    cout << "Starting Credibility: " << gameRules.startingCredibility << endl;
    cout << "Wrong Turn Penalty: " << gameRules.wrongTurnPenalty << endl;
    cout << "Wrong Word Penalty: " << gameRules.wrongWordPenalty << endl;
    cout << "Win Condition: " << gameRules.winCondition << endl;
    cout << "Lose Condition: " << gameRules.loseCondition << endl;
}

// Loads clue, location, character and rules data one after another.
// Stops and returns false as soon as any file fails to load.
bool GameFiles::loadAllData()
{
    if (!loadClueData())
        return false;

    if (!loadLocationData())
        return false;

    if (!loadCharacterData())
        return false;

    if (!loadRules())
        return false;

    cout << "All game data loaded successfully!" << endl;
    return true;
}
void GameFiles::transferLocationData(Cottage& cottage)
{
    for (int i = 0; i < 7; i++)
    {
        cottage.setLocationData(
            i,
            locationData[i].place,
            ' ',
            locationData[i].word1Position
        );
    }
}
GameFiles::GameFiles()
{
    characterCount = 0;

    for (int i = 0; i < 8; i++)
    {
        characters[i] = nullptr;
    }
}
void GameFiles::createCharacterObjects()
{
    characterCount = 0;

    for (int i = 0; i < 8; i++)
    {
        if (characterData[i].role == "Victim")
        {
            characters[characterCount] = new Victim(
                characterData[i].name,
                characterData[i].nationality
            );
        }
        else if (characterData[i].role == "Cook")
        {
            characters[characterCount] = new Cook(
                characterData[i].name,
                characterData[i].nationality,
                characterData[i].isCulprit,
                Word2,
                characterData[i].cook[0],
                characterData[i].word2Position
            );
        }
        else if (characterData[i].role == "Guard")
        {
            characters[characterCount] = new Guard(
                characterData[i].name,
                characterData[i].nationality,
                characterData[i].isCulprit,
                Word2,
                characterData[i].guard[0],
                characterData[i].word2Position
            );
        }
        else if (characterData[i].role == "Servant")
        {
            characters[characterCount] = new Servant(
                characterData[i].name,
                characterData[i].nationality,
                characterData[i].isCulprit,
                Word2,
                characterData[i].servant[0],
                characterData[i].word2Position
            );
        }
        else if (characterData[i].role == "Partner")
        {
            char letter = (i == 4) ?
                characterData[i].partner1[0] :
                characterData[i].partner2[0];

            characters[characterCount] = new Partner(
                characterData[i].name,
                characterData[i].nationality,
                characterData[i].isCulprit,
                Word2,
                letter,
                characterData[i].word2Position
            );
        }
        else if (characterData[i].role == "PA")
        {
            characters[characterCount] = new PA(
                characterData[i].name,
                characterData[i].nationality,
                characterData[i].isCulprit,
                Word2,
                characterData[i].pa[0],
                characterData[i].word2Position
            );
        }
        else if (characterData[i].role == "Child")
        {
            characters[characterCount] = new Child(
                characterData[i].name,
                characterData[i].nationality,
                characterData[i].isCulprit,
                Word2,
                characterData[i].child[0],
                characterData[i].word2Position
            );
        }
        else
        {
            cout << "ERROR: Unknown character role!" << endl;
            continue;
        }

        characterCount++;
    }

    cout << "Character objects created successfully!" << endl;
}
void GameFiles::displayCreatedCharacters()
{
    cout << endl << "========== CREATED CHARACTERS ==========" << endl;

    for (int i = 0; i < characterCount; i++)
    {
        if (characters[i] != nullptr)
        {
            characters[i]->display();
            cout << endl;
        }
    }
}

// These accessors allow GameEngine to utilize the loaded file records.
ClueData GameFiles::getClueProfile(int index) { if (index < 0 || index >= 7) throw GameException("Invalid clue profile."); return clueProfiles[index]; }
LocationData GameFiles::getLocationData(int index) { if (index < 0 || index >= 7) throw GameException("Invalid location record."); return locationData[index]; }
CharacterData GameFiles::getCharacterData(int index) { if (index < 0 || index >= 8) throw GameException("Invalid character record."); return characterData[index]; }
int GameFiles::getCharacterCount() { return characterCount; }
Character* GameFiles::getCharacter(int index) { if (index < 0 || index >= characterCount) throw GameException("Invalid character."); return characters[index]; }
RulesData GameFiles::getRules() { return gameRules; }

// Releases the character objects created dynamically by GameFiles.
GameFiles::~GameFiles()
{
    for (int i = 0; i < 8; i++)
    {
        delete characters[i];
        characters[i] = nullptr;
    }
}

// Operators compare and display the small data objects used by the game.
bool operator==(const Tile& left, const Tile& right)
{
    return left.tileletter == right.tileletter;
}
ostream& operator<<(ostream& out, const Tile& tile)
{
    out << tile.tileletter;
    return out;
}
istream& operator>>(istream& in, Tile& tile)
{
    in >> tile.tileletter;
    tile.filled = true;
    return in;
}
ostream& operator<<(ostream& out, const Location& location)
{
    out << location.locName << " - Letter: " << location.letterClueLoc
        << " - Position: " << location.boardPosLoc;
    return out;
}
istream& operator>>(istream& in, Location& location)
{
    in >> location.locName >> location.letterClueLoc >> location.boardPosLoc;
    return in;
}
ostream& operator<<(ostream& out, const Character& character)
{
    out << character.characterName << " (" << character.characterRole << ")";
    return out;
}
istream& operator>>(istream& in, Character& character)
{
    in >> character.characterName >> character.characterRole >> character.nationality;
    return in;
}
ostream& operator<<(ostream& out, Scrabble& board)
{
    out << "Word 1: ";
    for (int i = 0; i < 7; i++) out << (board.board[0][i].filled ? board.board[0][i].tileletter : '_') << ' ';
    out << "\nWord 2: ";
    for (int i = 0; i < 8; i++) out << (board.board[1][i].filled ? board.board[1][i].tileletter : '_') << ' ';
    return out;
}
istream& operator>>(istream& in, Scrabble& board)
{
    char letter;
    for (int i = 0; i < 7; i++) if (in >> letter) { board.board[0][i].tileletter = letter; board.board[0][i].filled = true; }
    for (int i = 0; i < 8; i++) if (in >> letter) { board.board[1][i].tileletter = letter; board.board[1][i].filled = true; }
    return in;
}
string operator+(TileRack& first, TileRack& second)
{
    string merged;
    for (int i = 0; i < 8; i++) if (first.tiles[i].filled) merged += first.tiles[i].tileletter;
    merged += ' ';
    for (int i = 0; i < 8; i++) if (second.tiles[i].filled) merged += second.tiles[i].tileletter;
    return merged;
}
