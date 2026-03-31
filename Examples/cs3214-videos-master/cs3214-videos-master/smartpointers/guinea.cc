/* A demo of how C++ shared_ptr implements reference counting. */
#include "guinea.h"

#include <bits/stdc++.h>
using namespace std;

int
main()
{
    cout << "main called" << endl;
    auto browny = make_shared<SmartGuineaPig>("Browny");
    auto blacky = make_shared<SmartGuineaPig>("Blackie");
    browny->setFriend(blacky);
    blacky->setFriend(browny);
    browny->loseFriend();

    cout << "main returns" << endl;
}
