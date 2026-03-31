#include <memory>
#include <string>
#include <iostream>

class SmartGuineaPig;
using SmartGuineaPigPointer = std::shared_ptr<SmartGuineaPig>;

class SmartGuineaPig {
    std::string name;
    SmartGuineaPigPointer freund;
public:
    SmartGuineaPig(std::string name) : name{name} { }
    SmartGuineaPig(const char *name) : SmartGuineaPig{std::string{name}} { }

    const std::string & getName() { 
        return name; 
    }
    void setFriend(SmartGuineaPigPointer freund) { 
        this->freund = freund; 
    }
    void loseFriend() {
        this->freund.reset();
    }

    ~SmartGuineaPig() {
        std::cout << name << " is freed\n";
    }
};
