/* A demo of how C++ shared_ptr implements reference counting. */
#include "guinea.h"

#include <bits/stdc++.h>
using namespace std;

static void 
aFunctionThatTakesAGuineaPig(SmartGuineaPigPointer piggie)
{
    cout << "use count " << piggie.use_count() << endl;
    cout << "received " << piggie->getName() << endl;
}

SmartGuineaPigPointer globalPiggie;
static void 
aFunctionThatStoresAGuineaPig(SmartGuineaPigPointer piggie)
{
    cout << piggie->getName() << " is stored " << endl;
    cout << "use count before " << piggie.use_count() << endl;
    globalPiggie = piggie;
    cout << "use count after " << piggie.use_count() << endl;
}

int
main()
{
    cout << "global piggie use count " << globalPiggie.use_count() << endl;
    {
        auto browny = make_shared<SmartGuineaPig>("Browny");
        cout << "use count 1 " << browny.use_count() << endl;
        auto browny_alias = browny;
        cout << "use count after making alias " << browny.use_count() << endl;
        aFunctionThatStoresAGuineaPig(browny);
        cout << "end of Browny's scope" << endl;
    }
    cout << "global piggie use count " << globalPiggie.use_count() << endl;

    {
        auto blackie = make_shared<SmartGuineaPig>("Blackie");
        aFunctionThatTakesAGuineaPig(blackie);
        cout << "end of Blackie's scope and " << endl;
    }

    for (int i = 0; i < 3; i++) {
        auto whitey = make_shared<SmartGuineaPig>("Whitey");
        cout << "ending the loop ";
    }

    for (int i = 0; i < 3; i++) {
        auto whitey = make_shared<SmartGuineaPig>("Whitey");
        cout << "nulling Whitey and "; 
        whitey = nullptr;
        cout << "before the loop ends" << endl;
    }
    cout << "main returns and "; 
}
