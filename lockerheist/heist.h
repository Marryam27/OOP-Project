#include<iostream>
#include<cstring>
#include<exception>
using namespace std;
enum Wordrow {
	Word1,
	Word2
};
struct Tile {
	char tileletter;
	bool filled;
	friend bool operator==(const Tile& left, const Tile& right);
	friend ostream& operator<<(ostream& out, const Tile& tile);
	friend istream& operator>>(istream& in, Tile& tile);
};
struct clue {
	char clueLetter;
	int cluePosition;
	Wordrow cluerow;
};
struct Location {
	string locName;
	char letterClueLoc;
	int boardPosLoc;
	Wordrow locRow;
	bool locSearchFlag;
	friend ostream& operator<<(ostream& out, const Location& location);
	friend istream& operator>>(istream& in, Location& location);
};
enum Gamestate {
	Menu,
	Playing,
	Won,
	Lost,
	Exit
};
enum Menuchoice {
	NewGame,
	ViewLeaderScoreBoard,
	About,
	Rules,
	ExitMenu
};
struct ClueData
{
	string culpritRole;
	string word1;
	string word2;
};
struct LocationData
{
	string place;
	int word1Position;
	string cook;
	string guard;
	string servant;
	string partner1;
	string partner2;
	string pa;
	string child;
};
struct CharacterData
{
	string name;
	string role;
	string nationality;
	int word2Position;
	string cook;
	string guard;
	string servant;
	string partner1;
	string partner2;
	string pa;
	string child;
	bool isCulprit;
};
struct RulesData
{
	string maxTurns;
	string startingCredibility;
	string wrongTurnPenalty;
	string wrongWordPenalty;
	string winCondition;
	string loseCondition;
};
class Detective;
class Cottage;
class Scrabble;
class TileRack;
class GameFiles;

class GameEngine {
private:
	static GameEngine* instance;
	GameEngine();
	Gamestate currentstate;
	Detective* playerPtr;
	Cottage* cottagePtr;
	Scrabble* boardPtr;
	TileRack* rackPtr;
public:
	static GameEngine& getInstance();
	~GameEngine();
	void displayTitle();
	void displayMainMenu();
	void run();
	void startNewGame(GameFiles& files);
};
class Character
{
protected:
	string characterName;
	string characterRole;
	string nationality;
	bool isCulprit;

public:
	friend class GameEngine;
	friend ostream& operator<<(ostream& out, const Character& character);
	friend istream& operator>>(istream& in, Character& character);
	Character();
	Character(string name, string role, string nationality, bool culprit);

	virtual void display() = 0;

	void setName(string name);
	void setRole(string role);
	void setNationality(string nationality);
	void setCulprit(bool culprit);

	string getName();
	string getRole();
	string getNationality();
	bool getCulprit();

	virtual ~Character();
};
class Victim : public Character
{
public:
	Victim();
	Victim(string name, string nationality);

	void display() override;
};
class Detective : public Character
{
private:
	int credibility;
	int turns;

public:
	Detective();
	Detective(string name, int credibility, int turns);

	void setCredibility(int credibility);
	void setTurns(int turns);

	int getCredibility();
	int getTurns();

	void display() override;
};


class Suspect : public Character
{
public:
	Suspect();
	Suspect(string name, string role, string nationality, bool culprit);

	void display() override;
};
class BusinessRelations : virtual public Suspect
{
public:
	BusinessRelations();
	BusinessRelations(string name, string role, string nationality, bool culprit);

	virtual void display() override = 0;
};


class HouseHelp : virtual public Suspect
{
public:
	HouseHelp();
	HouseHelp(string name, string role, string nationality, bool culprit);

	virtual void display() override = 0;
};


class CloseRelations : virtual public Suspect
{
public:
	CloseRelations();
	CloseRelations(string name, string role, string nationality, bool culprit);

	virtual void display() override = 0;
};
class Partner : public BusinessRelations
{
private:
	Wordrow clueRowChar;
	char letterClueChar;
	int boardPosChar;

public:
	Partner();
	Partner(string name, string nationality, bool culprit,
		Wordrow clueRow, char letter, int boardPos);

	void setClueRow(Wordrow clueRow);
	void setLetterClue(char letter);
	void setBoardPos(int boardPos);

	Wordrow getClueRow();
	char getLetterClue();
	int getBoardPos();

	void display() override;
};
class Cook : public HouseHelp
{
private:
	Wordrow clueRowChar;
	char letterClueChar;
	int boardPosChar;

public:
	Cook();
	Cook(string name, string nationality, bool culprit,
		Wordrow clueRow, char letter, int boardPos);

	void setClueRow(Wordrow clueRow);
	void setLetterClue(char letter);
	void setBoardPos(int boardPos);

	Wordrow getClueRow();
	char getLetterClue();
	int getBoardPos();

	void display() override;
};


class Guard : public HouseHelp
{
private:
	Wordrow clueRowChar;
	char letterClueChar;
	int boardPosChar;

public:
	Guard();
	Guard(string name, string nationality, bool culprit,
		Wordrow clueRow, char letter, int boardPos);

	void setClueRow(Wordrow clueRow);
	void setLetterClue(char letter);
	void setBoardPos(int boardPos);

	Wordrow getClueRow();
	char getLetterClue();
	int getBoardPos();

	void display() override;
};


class Servant : public HouseHelp
{
private:
	Wordrow clueRowChar;
	char letterClueChar;
	int boardPosChar;

public:
	Servant();
	Servant(string name, string nationality, bool culprit,
		Wordrow clueRow, char letter, int boardPos);

	void setClueRow(Wordrow clueRow);
	void setLetterClue(char letter);
	void setBoardPos(int boardPos);

	Wordrow getClueRow();
	char getLetterClue();
	int getBoardPos();

	void display() override;
};
class Child : public CloseRelations
{
private:
	Wordrow clueRowChar;
	char letterClueChar;
	int boardPosChar;

public:
	Child();
	Child(string name, string nationality, bool culprit,
		Wordrow clueRow, char letter, int boardPos);

	void setClueRow(Wordrow clueRow);
	void setLetterClue(char letter);
	void setBoardPos(int boardPos);

	Wordrow getClueRow();
	char getLetterClue();
	int getBoardPos();

	void display() override;
};
class PA : public BusinessRelations, public CloseRelations
{
private:
	Wordrow clueRowChar;
	char letterClueChar;
	int boardPosChar;

public:
	PA();
	PA(string name, string nationality, bool culprit,
		Wordrow clueRow, char letter, int boardPos);

	void setClueRow(Wordrow clueRow);
	void setLetterClue(char letter);
	void setBoardPos(int boardPos);

	Wordrow getClueRow();
	char getLetterClue();
	int getBoardPos();

	void display() override;
};
class Cottage
{
private:
	Location* locationCache;
	static const int locationCount = 7;

public:
	Cottage();
	Cottage(const Cottage& other);
	Cottage& operator=(const Cottage& other);
	~Cottage();

	int getLocationCount();
	void displayLocations();

	bool isLocationSearched(int index);
	void searchLocation(int index);
	void setLocationData(int index, string name, char letter, int position);
};
class Scrabble
{
private:
	Tile** board;
	static const int word1Size = 7;
	static const int word2Size = 8;

public:
	Scrabble();
	Scrabble(const Scrabble& other);
	Scrabble& operator=(const Scrabble& other);
	~Scrabble();
	void placeLetter(Wordrow row, int position, char letter);
	void displayWord(Wordrow row);
	bool isWordComplete(Wordrow row);
	friend ostream& operator<<(ostream& out, Scrabble& board);
	friend istream& operator>>(istream& in, Scrabble& board);
};
class TileRack
{
private:
	Tile* tiles;
	int tileCount;
	static const int rackSize = 8;

public:
	TileRack();
	TileRack(const TileRack& other);
	TileRack& operator=(const TileRack& other);
	~TileRack();

	bool addTile(char letter);
	bool removeTile(int position);

	void displayRack();

	bool isFull();
	bool isEmpty();

	int getTileCount();
	friend string operator+(TileRack& first, TileRack& second);
};
class LeaderScoreBoard
{
public:
	void addScore(string detectiveName, string result, int credibility,
		int turnsLeft, string culprit, string date);

	void displayScores();
};

class GameFiles
{
private:
	ClueData clueProfiles[7];
	LocationData locationData[7];
	CharacterData characterData[8];
	RulesData gameRules;

	bool displayFile(string filename, string heading);
	string getValue(string line);

	Character* characters[8];
	int characterCount;
public:
	void createFile(string filename, string header, int lineCount);
	void createAllFiles();

	void displayAbout();
	void displayCharacters();
	void displayLocations();
	void displayClue();
	void displayRules();

	bool loadClueData();
	void displayClueData();

	bool loadLocationData();
	void displayLocationData();

	bool loadCharacterData();
	void displayCharacterData();

	bool loadRules();
	void displayLoadedRules();

	bool loadAllData();

	void transferLocationData(Cottage& cottage);

	GameFiles();
	~GameFiles();

	void createCharacterObjects();
	void displayCreatedCharacters();
	ClueData getClueProfile(int index);
	LocationData getLocationData(int index);
	CharacterData getCharacterData(int index);
	int getCharacterCount();
	Character* getCharacter(int index);
	RulesData getRules();
};

class GameException {
private:
	string message;
public:
	GameException(string msg) : message("ERROR: " + msg) {}
	string what() { return message; }
};

template <class T>
class DynamicArray {
private:
	T* data;
	int arraySize;
public:
	DynamicArray(int size = 0) { arraySize = size; data = (size > 0) ? new T[size] : nullptr; }
	DynamicArray(const DynamicArray& other) { arraySize = other.arraySize; data = (arraySize > 0) ? new T[arraySize] : nullptr; for (int i = 0; i < arraySize; i++) data[i] = other.data[i]; }
	~DynamicArray() { delete[] data; }
	T& operator[](int index) { if (index < 0 || index >= arraySize) throw GameException("Invalid array position."); return data[index]; }
	int getSize() { return arraySize; }
};
