#pragma once
#include "Sails.h"
namespace tide::sail {
struct Inlet {
    Color channel,shallows,depth,roof,sparks;
    int coast;
};
const Inlet& inlet(int id);
void harbourWorks(Mesh& m,const Inlet& env,int id);
}
