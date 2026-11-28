#include "heist.h"
#include <iostream>
#include <cstdlib>
#include <ctime>
using namespace std;

int main()
{
    srand((unsigned int)time(0));
    try
    {
        GameEngine::getInstance().run();
    }
    catch (GameException error)
    {
        cout << error.what() << endl;
    }
    return 0;
}