#pragma once

#include <unordered_map>
#include <map>
#include <string>

enum class ActionType {
    Shift,
    Reduce,
    Goto,
    Accept,
    Error
};

struct Action {
    ActionType type = ActionType::Error;
    int dest = -1;
    bool operator==(const Action &other) const {
        if (type == ActionType::Accept || type == ActionType::Error)
            return type == other.type;
        return type == other.type && dest == other.dest;
    }
    bool operator!=(const Action &other) const {
        return !(*this == other);
    }
};

class SlrTable {
private:
    std::map<int, std::unordered_map<std::string, Action>> _transitions;

public:
    bool addTransition(int i, const std::string &a, Action action);
    Action getTransition(int i, const std::string &a) const;
    const std::map<int, std::unordered_map<std::string, Action>> & getTransitions() const;
    void clear();
};
