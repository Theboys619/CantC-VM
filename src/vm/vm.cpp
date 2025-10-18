#include "vm/vm.h"

int32_t reverseBytes(int32_t value) {
    return ((value >> 24) & 0x000000FF) |
           ((value >> 8)  & 0x0000FF00) |
           ((value << 8)  & 0x00FF0000) |
           ((value << 24) & 0xFF000000);
}

uint32_t reverseBytes(uint32_t value) {
    return ((value >> 24) & 0x000000FF) |
           ((value >> 8)  & 0x0000FF00) |
           ((value << 8)  & 0x00FF0000) |
           ((value << 24) & 0xFF000000);
}

uint64_t reverseBytes(uint64_t value) {
    return ((value >> 56) & 0x00000000000000FF) |
           ((value >> 40) & 0x000000000000FF00) |
           ((value >> 24) & 0x0000000000FF0000) |
           ((value >> 8)  & 0x00000000FF000000) |
           ((value << 8)  & 0x000000FF00000000) |
           ((value << 24) & 0x0000FF0000000000) |
           ((value << 40) & 0x00FF000000000000) |
           ((value << 56) & 0xFF00000000000000);
}

int64_t reverseBytes(int64_t value) {
    return ((value >> 56) & 0x00000000000000FF) |
           ((value >> 40) & 0x000000000000FF00) |
           ((value >> 24) & 0x0000000000FF0000) |
           ((value >> 8)  & 0x00000000FF000000) |
           ((value << 8)  & 0x000000FF00000000) |
           ((value << 24) & 0x0000FF0000000000) |
           ((value << 40) & 0x00FF000000000000) |
           ((value << 56) & 0xFF00000000000000);
}

Stack::Stack() {
    stackPointer = stack;
}

void Stack::push(Value* value) {
    if (stackPointer - stack >= STACK_MAX) {
        throw std::runtime_error("Stack overflow");
    }
    *stackPointer++ = value;
}

Value* Stack::pop() {
    if (stackPointer == stack) {
        throw std::runtime_error("Stack underflow");
    }
    return *--stackPointer;
}

Value* Stack::peek() {
    if (stackPointer == stack) {
        throw std::runtime_error("Stack is empty");
    }
    return *(stackPointer - 1);
}

bool Stack::isEmpty() const {
    return stackPointer == stack;
}

size_t Stack::size() const {
    return stackPointer - stack;
}

VM::VM(Options opts) {
    // Constructor implementation
    options = opts;
}

VM::~VM() {
    // Destructor implementation
    options.inputFiles.clear();
}

void VM::beginScope() {
    currentScope = new Environment(currentScope);
}

void VM::endScope() {
    Environment* oldScope = currentScope;
    currentScope = currentScope->getParent();
    delete oldScope;
}

Value* array_pop(std::vector<Value*> args) {
    Value* obj = args[0];
    int32_t length = obj->asObject()->getField("length")->asInt();
    if (length == 0) {
        return new Value(); // Return NONE if array is empty
    }
    Value* value = obj->asObject()->getField(std::to_string(length - 1));
    obj->asObject()->setField("length", new Value(length - 1));
    return value;
}

void VM::load(int arg, char** argv) {
    std::ifstream file(options.inputFiles[0], std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open bytecode file: " + options.inputFiles[0]);
    }
    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);
    uint8_t* bytecode = new uint8_t[size];
    if (!file.read(reinterpret_cast<char*>(bytecode), size)) {
        delete[] bytecode;
        throw std::runtime_error("Failed to read bytecode file: " + options.inputFiles[0]);
    }
    load(bytecode, arg, argv);
}

void VM::load(uint8_t* bytecode, int arg, char** argv) {
    this->argc = arg;
    this->argv = argv;

    instructions = bytecode;
    instructionPointer = instructions;

    globalScope = new Environment();
    currentScope = globalScope;
    zeroFlag = false;

    stack = Stack();

    Class* array = globalScope->classes["Array"] = new Class("Array");
    array->addInstanceField("length", new Value((int32_t)0));
    array->addInstanceMethod("push", new Function("push", [](std::vector<Value*> args) {
        Value* obj = args[0];
        obj->asObject()->setField("length", new Value(obj->asObject()->getField("length")->asInt() + 1));
        obj->asObject()->setField(std::to_string(obj->asObject()->getField("length")->asInt() - 1), args[1]);
        return args[1];
    }));
    array->addInstanceMethod("pop", new Function("pop", array_pop));

    globalScope->setFunction("print", new Function("print", [](std::vector<Value*> args) {
        for (size_t i = args.size(); i > 0; i--) {
            Value* arg = args[i - 1];
            switch (arg->getType()) {
            case Value::Type::INT:
                std::cout << arg->asInt();
                break;
            case Value::Type::DOUBLE:
                std::cout << arg->asDouble();
                break;
            case Value::Type::BOOL:
                std::cout << (arg->asBool() ? "true" : "false");
                break;
            case Value::Type::STRING:
                std::cout << arg->asString();
                break;
            case Value::Type::OBJECT:
                std::cout << "[Object]";
                break;
            case Value::Type::POINTER:
                std::cout << "[Pointer]";
                break;
            case Value::Type::FUNCTION:
                std::cout << "[Function " << arg->asFunction()->getName() << "]";
                break;
            case Value::Type::NONE:
                std::cout << "null";
                break;
            }
            std::cout << " ";
        }
        std::cout << std::endl;
        return new Value();
    }));

    parse();
    execute();

    delete[] instructions;
    endScope();
}

void VM::parse() {
    Header header = *reinterpret_cast<Header*>(instructionPointer);
    instructionPointer += sizeof(Header);

    if (options.debug || options.verbose) {
        std::cout << "Magic: " << std::hex 
                << (char)header.magic[0] << (char)header.magic[1] 
                << (char)header.magic[2] << (char)header.magic[3] << std::dec << std::endl;
        std::cout << "Version: " << (int)header.version.major << "." << (int)header.version.minor << std::endl;
    }
    bool finished = false;
    Class* currentClass = nullptr;

    for (;;) {
        if (finished) break;
        SectionType section = static_cast<SectionType>(*instructionPointer++);

        switch (section)
        {
        case SectionType::CONSTANT_POOL: {
            uint32_t poolSize = reverseBytes(*reinterpret_cast<uint32_t*>(instructionPointer));
            instructionPointer += sizeof(uint32_t);

            if (options.debug || options.verbose) {
                std::cout << "Constant Pool Size: " << poolSize << std::endl; // Debugging line
            }

            for (uint32_t i = 0; i < poolSize; ++i) {
                uint8_t constType = *instructionPointer++;
                switch (constType) {
                case 0x01: { // Integer
                    int32_t intValue = reverseBytes(*reinterpret_cast<int32_t*>(instructionPointer));
                    instructionPointer += sizeof(int32_t);

                    if (options.debug) {
                        std::cout << "Integer value: " << intValue << std::endl; // Debugging line
                    }

                    constantPool[i] = new Value(intValue);
                    break;
                }
                case 0x02: { // Double
                    double doubleValue = (double)reverseBytes((uint64_t)*reinterpret_cast<double*>(instructionPointer));
                    instructionPointer += sizeof(double);
                    
                    constantPool[i] = new Value(doubleValue);
                    break;
                }
                case 0x03: { // Boolean
                    bool boolValue = *reinterpret_cast<bool*>(instructionPointer);
                    instructionPointer += sizeof(bool);

                    constantPool[i] = new Value(boolValue);
                    break;
                }
                case 0x04: { // String
                    uint32_t strLength = reverseBytes(*reinterpret_cast<uint32_t*>(instructionPointer));
                    instructionPointer += sizeof(uint32_t);

                    // std::cout << "String length: " << strLength << std::endl; // Debugging line

                    std::string stringValue = "";
                    for (uint32_t j = 0; j < strLength; ++j) {
                        stringValue += static_cast<char>(*instructionPointer++);
                    }

                    if (options.debug) {
                        std::cout << "String value: " << stringValue << std::endl; // Debugging line
                    }

                    constantPool[i] = new Value(stringValue);
                    break;
                }
                default: {
                    std::cerr << "Unknown constant type: " << (int)constType << std::endl;
                    throw std::runtime_error("Unknown constant type");
                }
                }
            }
            break;
        }
        case SectionType::CLASS: {
            AccessFlag accessFlags = static_cast<AccessFlag>(reverseBytes(*reinterpret_cast<uint32_t*>(instructionPointer)));
            instructionPointer += sizeof(uint32_t);

            uint8_t nameLength = *instructionPointer++;
            std::string className(reinterpret_cast<char*>(instructionPointer), nameLength);
            instructionPointer += nameLength;

            uint8_t superClassLength = *instructionPointer++;
            std::string superClassName(reinterpret_cast<char*>(instructionPointer), superClassLength);
            instructionPointer += superClassLength;

            currentClass = new Class(className);
            currentClass->superclassName = superClassName;
            globalScope->classes[className] = currentClass;

            if (options.debug) {
                std::cout << "Defined class: '" << className << "' extends '" << (superClassName.empty() ? "none" : superClassName) << "'" << std::endl;
            }
            break;
        }
        case SectionType::PROPERTY: {
            if (!currentClass) {
                throw std::runtime_error("Property defined outside of class");
            }

            AccessFlag accessFlags = static_cast<AccessFlag>(reverseBytes(*reinterpret_cast<uint32_t*>(instructionPointer)));
            instructionPointer += sizeof(uint32_t);

            uint8_t nameLength = *instructionPointer++;
            std::string propName(reinterpret_cast<char*>(instructionPointer), nameLength);
            instructionPointer += nameLength;

            if (options.debug) {
                std::cout << "Property name: " << propName << std::endl; // Debugging line
            }

            if (accessFlags == AccessFlag::STATIC) {
                // For simplicity, static properties are initialized to NONE type
                currentClass->addStaticField(propName, new Value());
                break;
            }

            // For simplicity, properties are initialized to NONE type
            currentClass->addInstanceField(propName, new Value());
            break;
        }
        case SectionType::METHOD: {
            if (!currentClass) {
                throw std::runtime_error("Method defined outside of class");
            }

            AccessFlag accessFlags = static_cast<AccessFlag>(*reinterpret_cast<uint32_t*>(instructionPointer));
            instructionPointer += sizeof(uint32_t);

            uint8_t nameLength = *instructionPointer++;
            std::string methodName(reinterpret_cast<char*>(instructionPointer), nameLength);
            instructionPointer += nameLength;

            uint8_t paramCount = *instructionPointer++;
            std::vector<std::string> parameters;
            for (uint8_t i = 0; i < paramCount; ++i) {
                uint8_t paramNameLength = *instructionPointer++;
                std::string paramName(reinterpret_cast<char*>(instructionPointer), paramNameLength);
                instructionPointer += paramNameLength;
                parameters.push_back(paramName);
                if (options.debug) {
                    std::cout << "Parameter: " << paramName << std::endl; // Debugging line
                }
            }

            if (options.debug) {
                std::cout << "Total parameters: " << (int)paramCount << std::endl; // Debugging line
            }

            uint64_t codeLength = reverseBytes(*reinterpret_cast<uint64_t*>(instructionPointer));
            instructionPointer += sizeof(uint64_t);

            uint8_t* methodStart = instructionPointer;
            instructionPointer += codeLength;

            if (options.debug) {
                std::cout << "Method name: " << methodName << std::endl; // Debugging line
                std::cout << "Method code starts at: " << (void*)methodStart << std::endl; // Debugging line
                std::cout << "Method code length: " << codeLength << std::endl; // Debugging line
            }

            Function* method = new Function(methodName, methodStart, codeLength);
            method->parameters = parameters;
            if (accessFlags == AccessFlag::STATIC) {
                currentClass->addStaticMethod(methodName, method);
                currentClass->addStaticField(methodName, new Value(method));
            } else {
                currentClass->addInstanceMethod(methodName, method);
                currentClass->addInstanceField(methodName, new Value(method));
            }
            break;
        }
        case SectionType::FUNCTION: {
            AccessFlag accessFlags = static_cast<AccessFlag>(*reinterpret_cast<uint32_t*>(instructionPointer));
            instructionPointer += sizeof(uint32_t);

            uint8_t nameLength = *instructionPointer++;
            std::string funcName(reinterpret_cast<char*>(instructionPointer), nameLength);
            instructionPointer += nameLength;

            if (options.debug) {
                std::cout << "Function name: " << funcName << std::endl; // Debugging line
            }

            uint8_t paramCount = *instructionPointer++;
            std::vector<std::string> parameters;
            for (uint8_t i = 0; i < paramCount; ++i) {
                uint8_t paramNameLength = *instructionPointer++;
                std::string paramName(reinterpret_cast<char*>(instructionPointer), paramNameLength);
                instructionPointer += paramNameLength;
                parameters.push_back(paramName);
                if (options.debug) {
                    std::cout << "Parameter: " << paramName << std::endl; // Debugging line
                }
            }

            if (options.debug) {
                std::cout << "Total parameters: " << (int)paramCount << std::endl; // Debugging line
            }

            uint64_t codeLength = reverseBytes(*reinterpret_cast<uint64_t*>(instructionPointer));
            instructionPointer += sizeof(uint64_t);

            uint8_t* funcStart = instructionPointer;
            instructionPointer += codeLength;

            if (options.debug) {
                std::cout << "Function code starts at: " << (void*)funcStart << std::endl; // Debugging line
                std::cout << "Function code length: " << codeLength << std::endl; // Debugging line
            }

            Function* function = new Function(funcName, funcStart, codeLength);
            function->parameters = parameters;
            currentScope->setFunction(funcName, function);
            break;
        }
        case SectionType::END: {
            finished = true;
            break;
        }
        
        default: {
            std::cerr << "Unknown section type: " << (int)section << std::endl;
            throw std::runtime_error("Unknown section type");
        }
        }
    }

    if (options.verbose || options.debug) {
        std::cout << "Finished parsing sections.\n" << std::endl; // Debugging line
    }
}

void VM::execute() {
    Function* mainFunc = currentScope->getFunction("main");
    if (mainFunc->getStart() == nullptr) {
        throw std::runtime_error("No 'main' function found");
    }
    instructionPointer = mainFunc->getStart();
    Object* array = globalScope->classes["Array"]->createInstance();
    currentScope->setVariable("argc", new Value((int32_t)argc));
    currentScope->setVariable("argv", new Value(array));
    if (options.verbose) {
        std::cout << "Starting execution of 'main' function." << std::endl;
    }

    for (int32_t i = argc - 1; i >= 0; --i) {
        array->setField(std::to_string(i), new Value(argv[i]));
    }
    array->setField("length", new Value((int32_t)argc));

    for (;;) {
        if (options.debug) {
            std::cout << "IP: " << (void*)instructionPointer << std::endl; // Debugging line
        }
        Instruction instr = static_cast<Instruction>(*instructionPointer++);
        switch (instr) {
        case Instruction::NOP: {
            break;
        }
        case Instruction::NEW: {
            Value* classNameVal = stack.pop();
            std::string className = classNameVal->asString();
            Object* obj = globalScope->classes[className]->createInstance();
            stack.push(new Value(obj));

            if (options.debug) {
                std::cout << "Created new instance of class: " << className << std::endl; // Debugging line
            }
            break;
        }
        case Instruction::LOAD_CONST: {
            uint32_t constIndex = reverseBytes(*reinterpret_cast<uint32_t*>(instructionPointer));
            instructionPointer += sizeof(uint32_t);

            if (options.debug) {
                std::cout << "Loading constant at index: " << constIndex << std::endl; // Debugging line
            }

            if (constIndex >= CONSANT_MAX) {
                throw std::runtime_error("Constant index out of bounds");
            }
            stack.push(constantPool[constIndex]);
            break;
        }
        case Instruction::ADD: {
            Value* b = stack.pop();
            Value* a = stack.pop();
            if (a->getType() == Value::Type::INT && b->getType() == Value::Type::INT) {
                stack.push(new Value(a->asInt() + b->asInt()));
            } else if (a->getType() == Value::Type::DOUBLE && b->getType() == Value::Type::DOUBLE) {
                stack.push(new Value(a->asDouble() + b->asDouble()));
            } else {
                throw std::runtime_error("Type error in ADD operation");
            }
            break;
        }
        case Instruction::SUB: {
            Value* b = stack.pop();
            Value* a = stack.pop();
            if (a->getType() == Value::Type::INT && b->getType() == Value::Type::INT) {
                stack.push(new Value(a->asInt() - b->asInt()));
            } else if (a->getType() == Value::Type::DOUBLE && b->getType() == Value::Type::DOUBLE) {
                stack.push(new Value(a->asDouble() - b->asDouble()));
            } else {
                throw std::runtime_error("Type error in SUB operation");
            }
            break;
        }
        case Instruction::MUL: {
            Value* b = stack.pop();
            Value* a = stack.pop();
            if (a->getType() == Value::Type::INT && b->getType() == Value::Type::INT) {
                stack.push(new Value(a->asInt() * b->asInt()));
            } else if (a->getType() == Value::Type::DOUBLE && b->getType() == Value::Type::DOUBLE) {
                stack.push(new Value(a->asDouble() * b->asDouble()));
            } else {
                throw std::runtime_error("Type error in MUL operation");
            }
            break;
        }
        case Instruction::DIV: {
            Value* b = stack.pop();
            Value* a = stack.pop();
            if (a->getType() == Value::Type::INT && b->getType() == Value::Type::INT) {
                if (b->asInt() == 0) {
                    throw std::runtime_error("Division by zero");
                }
                stack.push(new Value(a->asInt() / b->asInt()));
            } else if (a->getType() == Value::Type::DOUBLE && b->getType() == Value::Type::DOUBLE) {
                if (b->asDouble() == 0.0) {
                    throw std::runtime_error("Division by zero");
                }
                stack.push(new Value(a->asDouble() / b->asDouble()));
            } else {
                throw std::runtime_error("Type error in DIV operation");
            }
            break;
        }
        case Instruction::STORE_VAR: {
            uint8_t nameLength = *instructionPointer++;
            std::string varName(reinterpret_cast<char*>(instructionPointer), nameLength);
            instructionPointer += nameLength;

            Value* value = stack.pop();
            currentScope->setVariable(varName, value);
            if (options.debug) {
                std::cout << "Stored variable '" << varName << "'" << std::endl; // Debugging line
            }
            break;
        }
        case Instruction::LOAD_VAR: {
            uint8_t nameLength = *instructionPointer++;
            std::string varName(reinterpret_cast<char*>(instructionPointer), nameLength);
            instructionPointer += nameLength;

            if (!currentScope->hasVariable(varName)) {
                throw std::runtime_error("Undefined variable: " + varName);
            }
            Value* value = currentScope->getVariable(varName);
            stack.push(value);
            if (options.debug) {
                std::cout << "Loaded variable '" << varName << "'" << std::endl; // Debugging line
            }
            break;
        }
        case Instruction::POP: {
            stack.pop();
            break;
        }
        case Instruction::JMP: {
            int32_t offset = reverseBytes(*reinterpret_cast<int32_t*>(instructionPointer));
            instructionPointer += sizeof(int32_t);
            instructionPointer += offset;
            if (options.debug) {
                std::cout << "Jumping to offset: " << offset << std::endl; // Debugging line
            }
            break;
        }
        case Instruction::JZ: {
            int32_t offset = reverseBytes(*reinterpret_cast<int32_t*>(instructionPointer));
            instructionPointer += sizeof(int32_t);
            Value* cond = stack.pop();
            if (cond->getType() != Value::Type::BOOL) {
                throw std::runtime_error("Condition for JZ is not a boolean");
            }
            if (!cond->asBool()) {
                instructionPointer += offset;
            }
            if (options.debug) {
                std::cout << "Offset for JZ: " << offset << std::endl; // Debugging line
                std::cout << "JZ condition is " << (cond->asBool() ? "true" : "false") << ", jumping: " << (!cond->asBool() ? "yes" : "no") << std::endl; // Debugging line
            }
            break;
        }
        case Instruction::JNZ: {
            int32_t offset = reverseBytes(*reinterpret_cast<int32_t*>(instructionPointer));
            instructionPointer += sizeof(int32_t);
            Value* cond = stack.pop();
            if (cond->getType() != Value::Type::BOOL) {
                throw std::runtime_error("Condition for JNZ is not a boolean");
            }
            if (cond->asBool()) {
                instructionPointer += offset;
            }
            break;
        }
        case Instruction::SWAP: {
            Value* a = stack.pop();
            Value* b = stack.pop();
            stack.push(a);
            stack.push(b);
            break;
        }
        case Instruction::DUP: {
            Value* a = stack.pop();
            stack.push(a);
            stack.push(a);
            break;
        }
        case Instruction::CALL: {
            // uint8_t nameLength = *instructionPointer++;
            // std::string funcName(reinterpret_cast<char*>(instructionPointer), nameLength);
            // instructionPointer += nameLength;
            Value* funcNameVal = stack.pop();
            if (funcNameVal->getType() != Value::Type::STRING) {
                throw std::runtime_error("Function name must be a string");
            }
            std::string funcName = funcNameVal->asString();
            Function* func = currentScope->getFunction(funcName);

            if (options.debug) {
                std::cout << "Calling function: " << funcName << std::endl; // Debugging line
            }

            if (func->isNativeFunction()) {
                Value* argCount = stack.pop();
                if (argCount->getType() != Value::Type::INT) {
                    throw std::runtime_error("Argument count must be an integer");
                }
                int32_t argc = argCount->asInt();
                std::vector<Value*> args;
                for (int32_t i = 0; i < argc; ++i) {
                    args.push_back(stack.pop());
                }
                Value* result = func->callNative(args);
                stack.push(result);
                break;
            }

            if (func->getStart() == nullptr) {
                throw std::runtime_error("Undefined function: " + funcName);
            }

            Value* argCount = stack.pop();
            if (argCount->getType() != Value::Type::INT) {
                throw std::runtime_error("Argument count must be an integer");
            }
            int32_t argc = argCount->asInt();
            beginScope();
            for (int32_t i = argc - 1; i >= 0; --i) {
                Value* argValue = stack.pop();
                if (i < func->parameters.size()) {
                    std::string paramName = func->parameters[i];
                    currentScope->setVariable(paramName, argValue);
                }
            }
            
            // Save current state
            callStack.push_back(new Value(instructionPointer));
            instructionPointer = func->getStart();
            break;
        }
        case Instruction::CALL_METHOD: {
            Value* method = stack.pop();

            if (method->getType() != Value::Type::FUNCTION) {
                throw std::runtime_error("CALL_METHOD expects a function on the stack");
            }

            Value* objVal = stack.pop();
            if (objVal->getType() != Value::Type::OBJECT) {
                throw std::runtime_error("CALL_METHOD on non-object");
            }

            Function* func = method->asFunction();
            std::string methodName = func->getName();

            if (func->getStart() == nullptr && !func->isNativeFunction()) {
                throw std::runtime_error("Method has no implementation: " + methodName);
            }

            Value* argCount = stack.pop();
            if (argCount->getType() != Value::Type::INT) {
                throw std::runtime_error("Argument count must be an integer");
            }
            int32_t argc = argCount->asInt();
            beginScope();
            currentScope->setVariable("this", objVal);

            if (options.debug) {
                std::cout << "Calling method: " << methodName << " on object" << std::endl; // Debugging line
            }

            if (func->isNativeFunction()) {
                std::vector<Value*> args;
                args.push_back(objVal); // 'this' reference
                for (int32_t i = argc - 1; i >= 0; --i) {
                    args.push_back(stack.pop());
                }
                Value* result = func->callNative(args);
                stack.push(result);
                break;
            }

            for (int32_t i = argc - 1; i >= 0; --i) {
                Value* argValue = stack.pop();
                if (i < func->parameters.size()) {
                    std::string paramName = func->parameters[i];
                    currentScope->setVariable(paramName, argValue);
                }
            }

            // Save current state
            callStack.push_back(new Value(instructionPointer));
            instructionPointer = func->getStart();
            break;
        }
        case Instruction::RET: {
            Value* retAddr = *(callStack.end() - 1);
            callStack.pop_back();

            if (retAddr->getType() != Value::Type::POINTER) {
                throw std::runtime_error("Return address is not a pointer");
            }
            if (options.debug) {
                std::cout << "Returning to address: " << (void*)retAddr->asPointer() << std::endl; // Debugging line
            }
            instructionPointer = retAddr->asPointer();
            endScope();
            break;
        }
        case Instruction::NOT: {
            Value* a = stack.pop();
            if (a->getType() != Value::Type::BOOL) {
                throw std::runtime_error("Type error in NOT operation");
            }
            stack.push(new Value(!a->asBool()));
            break;
        }
        case Instruction::AND: {
            Value* b = stack.pop();
            Value* a = stack.pop();
            if (a->getType() != Value::Type::BOOL || b->getType() != Value::Type::BOOL) {
                throw std::runtime_error("Type error in AND operation");
            }
            stack.push(new Value(a->asBool() && b->asBool()));
            break;
        }
        case Instruction::OR: {
            Value* b = stack.pop();
            Value* a = stack.pop();
            if (a->getType() != Value::Type::BOOL || b->getType() != Value::Type::BOOL) {
                throw std::runtime_error("Type error in OR operation");
            }
            stack.push(new Value(a->asBool() || b->asBool()));
            break;
        }
        case Instruction::LT: {
            Value* b = stack.pop();
            Value* a = stack.pop();
            if (a->getType() == Value::Type::INT && b->getType() == Value::Type::INT) {
                stack.push(new Value(a->asInt() < b->asInt()));
            } else if (a->getType() == Value::Type::DOUBLE && b->getType() == Value::Type::DOUBLE) {
                stack.push(new Value(a->asDouble() < b->asDouble()));
            } else {
                throw std::runtime_error("Type error in LT operation");
            }
            break;
        }
        case Instruction::GT: {
            Value* b = stack.pop();
            Value* a = stack.pop();
            if (a->getType() == Value::Type::INT && b->getType() == Value::Type::INT) {
                stack.push(new Value(a->asInt() > b->asInt()));
            } else if (a->getType() == Value::Type::DOUBLE && b->getType() == Value::Type::DOUBLE) {
                stack.push(new Value(a->asDouble() > b->asDouble()));
            } else {
                throw std::runtime_error("Type error in GT operation");
            }
            break;
        }
        case Instruction::EQ: {
            Value* b = stack.pop();
            Value* a = stack.pop();
            if (a->getType() != b->getType()) {
                stack.push(new Value(false));
                break;
            }
            switch (a->getType()) {
            case Value::Type::INT:
                stack.push(new Value(a->asInt() == b->asInt()));
                break;
            case Value::Type::DOUBLE:
                stack.push(new Value(a->asDouble() == b->asDouble()));
                break;
            case Value::Type::BOOL:
                stack.push(new Value(a->asBool() == b->asBool()));
                break;
            case Value::Type::STRING:
                stack.push(new Value(a->asString() == b->asString()));
                break;
            default:
                throw std::runtime_error("Unsupported type in EQ operation");
            }
            break;
        }
        case Instruction::NEQ: {
            Value* b = stack.pop();
            Value* a = stack.pop();
            if (a->getType() != b->getType()) {
                stack.push(new Value(true));
                break;
            }
            switch (a->getType()) {
            case Value::Type::INT:
                stack.push(new Value(a->asInt() != b->asInt()));
                break;
            case Value::Type::DOUBLE:
                stack.push(new Value(a->asDouble() != b->asDouble()));
                break;
            case Value::Type::BOOL:
                stack.push(new Value(a->asBool() != b->asBool()));
                break;
            case Value::Type::STRING:
                stack.push(new Value(a->asString() != b->asString()));
                break;
            default:
                throw std::runtime_error("Unsupported type in NEQ operation");
            }
            break;
        }
        case Instruction::LTE: {
            Value* b = stack.pop();
            Value* a = stack.pop();
            if (a->getType() == Value::Type::INT && b->getType() == Value::Type::INT) {
                stack.push(new Value(a->asInt() <= b->asInt()));
            } else if (a->getType() == Value::Type::DOUBLE && b->getType() == Value::Type::DOUBLE) {
                stack.push(new Value(a->asDouble() <= b->asDouble()));
            } else {
                throw std::runtime_error("Type error in LTE operation");
            }
            
            if (options.debug) {
                std::cout << "LTE operation result: " << (stack.peek()->asBool() ? "true" : "false") << std::endl; // Debugging line
            }

            break;
        }
        case Instruction::GTE: {
            Value* b = stack.pop();
            Value* a = stack.pop();
            if (a->getType() == Value::Type::INT && b->getType() == Value::Type::INT) {
                stack.push(new Value(a->asInt() >= b->asInt()));
            } else if (a->getType() == Value::Type::DOUBLE && b->getType() == Value::Type::DOUBLE) {
                stack.push(new Value(a->asDouble() >= b->asDouble()));
            } else {
                throw std::runtime_error("Type error in GTE operation");
            }
            break;
        }
        case Instruction::LOAD_FIELD: {
            Value* fieldNameVal = stack.pop();
            Value* objVal = stack.pop();
            if (objVal->getType() != Value::Type::OBJECT || fieldNameVal->getType() != Value::Type::STRING) {
                throw std::runtime_error("Type error in LOAD_FIELD operation");
            }
            auto obj = objVal->asObject();
            auto fieldName = fieldNameVal->asString();
            if (options.debug) {
                std::cout << "Loading field '" << fieldName << "' from object." << std::endl; // Debugging line
            }
            if (!obj->hasField(fieldName)) {
                throw std::runtime_error("Field not found in LOAD_FIELD operation");
            }
            stack.push(obj->getField(fieldName));
            break;
        }
        case Instruction::STORE_FIELD: {
            Value* fieldNameVal = stack.pop();
            Value* objVal = stack.pop();
            Value* value = stack.pop();
            if (options.debug) {
                std::cout << "Value Type: " << (int)value->getType() << ", Field Name Type: " << (int)fieldNameVal->getType() << ", Object Type: " << (int)objVal->getType() << std::endl;
            }
            if (objVal->getType() != Value::Type::OBJECT || fieldNameVal->getType() != Value::Type::STRING) {
                throw std::runtime_error("Type error in STORE_FIELD operation");
            }
            auto obj = objVal->asObject();
            auto fieldName = fieldNameVal->asString();
            obj->setField(fieldName, value);

            if (options.debug) {
                std::cout << "Stored field '" << fieldName << "' in object with type " << (int)value->getType() << "." << std::endl; // Debugging line
            }

            break;
        }

        case Instruction::HALT: {
            if (options.debug) {
                std::cout << "Execution halted." << std::endl; // Debugging line
            }
            return;
        }
        default: {
            if (options.debug) {
                std::cerr << "Unknown instruction: " << (int)instr << std::endl;
            }
            throw std::runtime_error("Unknown instruction");
        }
        }
    }
}