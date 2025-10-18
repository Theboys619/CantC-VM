#include "vm/environment.h"

Environment::~Environment() {
    for (auto& pair : variables) {
        // Assuming Value has a proper destructor if it holds dynamic memory
        // If Value does not manage its own memory, you may need to handle it here
    }
    for (auto& pair : functions) {
        // Assuming Function has a proper destructor if it holds dynamic memory
        // If Function does not manage its own memory, you may need to handle it here
    }
    for (auto& pair : classes) {
        delete pair.second; // Assuming Environment owns the Class pointers
    }
}

void Environment::setVariable(const std::string& name, Value* value) {
    variables[name] = value;
}

Value* Environment::getVariable(const std::string& name) {
    if (variables.find(name) != variables.end()) {
        return variables[name];
    } else if (parent != nullptr) {
        return parent->getVariable(name);
    }
    return new Value();
}

bool Environment::hasVariable(const std::string& name) {
    if (variables.find(name) != variables.end()) {
        return true;
    } else if (parent != nullptr) {
        return parent->hasVariable(name);
    }
    return false;
}

bool Environment::hasFunction(const std::string& name) {
    if (functions.find(name) != functions.end()) {
        return true;
    } else if (parent != nullptr) {
        return parent->hasFunction(name);
    }
    return false;
}

void Environment::setFunction(const std::string& name, Function* function) {
    functions[name] = function;
}

Function* Environment::getFunction(const std::string& name) {
    if (functions.find(name) != functions.end()) {
        return functions[name];
    } else if (parent != nullptr) {
        return parent->getFunction(name);
    }
    return new Function("", nullptr, 0);
}

Environment* Environment::getParent() {
    return parent;
}