#pragma once

#include "common.h"
#include "values/value.h"
#include "values/object.h"
#include "values/functions.h"
#include "vm/classes.h"

class Environment {
public:
    Environment(Environment* parent = nullptr) : parent(parent) {}

    void setVariable(const std::string& name, Value* value);
    Value* getVariable(const std::string& name);
    bool hasVariable(const std::string& name);

    bool hasFunction(const std::string& name);
    void setFunction(const std::string& name, Function* function);
    Function* getFunction(const std::string& name);

    Environment* getParent();

    ~Environment();

private:
    std::unordered_map<std::string, Value*> variables;
    std::unordered_map<std::string, Function*> functions;
    std::unordered_map<std::string, Class*> classes;
    
    Environment* parent;

    friend class VM;
};