#include "SlrTable.h"

bool SlrTable::addTransition(int i, const std::string &a, Action action) {
    auto &line = _transitions[i];
    auto [it, isNew] = line.emplace(a, action);
    if (!isNew && it->second != action)
        return false;
    return true;
}

Action SlrTable::getTransition(int i, const std::string& a) const{
    auto itLine = _transitions.find(i);
    if (itLine == _transitions.end())
        return Action{ActionType::Error};

    auto it = itLine->second.find(a);
    if (it == itLine->second.end())
        return Action{ActionType::Error};

    return it->second;
}

void SlrTable::clear() {
    _transitions.clear();
}

