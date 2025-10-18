#pragma once

#include "common.h"
#include "values/value.h"
#include "values/functions.h"
#include "values/object.h"

class Value;
class Function;
class Object;
class Class {
public:
    std::unordered_map<std::string, Value*> staticFields;
    std::unordered_map<std::string, Function*> staticMethods;

    std::unordered_map<std::string, Value*> instanceFields;
    std::unordered_map<std::string, Function*> instanceMethods;

    Class(const std::string& name, Class* superClass = nullptr);

    std::string getName();
    Class* getSuperClass();

    Object* createInstance();

    void addStaticField(const std::string& name, Value* value);
    void addStaticMethod(const std::string& name, Function* function);

    void addInstanceField(const std::string& name, Value* value);
    void addInstanceMethod(const std::string& name, Function* function);

private:
    std::string name;
    std::string superclassName;
    Class* superClass;

    friend class VM;
};