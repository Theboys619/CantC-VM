#pragma once

#include "vm/instructions.h"
#include "vm/environment.h"
#include "opts.h"

#define STACK_MAX 1024
#define CONSANT_MAX 1024

class Stack {
private:
    Value* stack[STACK_MAX];
    Value** stackPointer;

public:
    Stack();

    void push(Value* value);
    Value* pop();
    Value* peek();

    bool isEmpty() const;

    size_t size() const;

    friend class VM;
};

class VM {
public:
    VM(Options opt);
    ~VM();

    Options options;

    Environment* globalScope;
    Environment* currentScope;

    Value* constantPool[CONSANT_MAX];

    bool zeroFlag;

    std::vector<Value*> callStack;
    Stack stack;
    uint8_t* instructionPointer;

    uint8_t* instructions;


    int argc;
    char** argv;

    void beginScope();
    void endScope();

    void execute();
    void parse();
    void load(uint8_t* bytecode, int arg = 0, char** argv = nullptr);
    void load(int arg = 0, char** argv = nullptr);
};