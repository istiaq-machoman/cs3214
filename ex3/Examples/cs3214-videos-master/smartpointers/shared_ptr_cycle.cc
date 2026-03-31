/* A demo of how C++ shared_ptr implements reference counting. */
#include "guinea.h"

#include <bits/stdc++.h>
using namespace std;

int
main()
{
    auto browny = make_shared<SmartGuineaPig>("Browny");
    auto blackie = make_shared<SmartGuineaPig>("Blackie");

    browny->setFriend(blackie);
    blackie->setFriend(browny);
    browny->loseFriend();
}
