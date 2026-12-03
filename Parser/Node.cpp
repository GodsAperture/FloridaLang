/*If you're wanting to find a particular class, just Ctrl + F and then type // followed by the class name.
an example would be searching for //TypecastClass
*/

#include "Node.hpp"
#include <math.h>
#include <stack>
#include <iostream>

std::string typeString(FloridaType input){
    switch(input){
    //Boolean
        case FloridaType::Bool:
            return "boolean";
    //Fixed point numbers
        case FloridaType::fixed1:
            return "fixed1";
        case FloridaType::fixed2:
            return "fixed2";
        case FloridaType::fixed4:
            return "fixed4";
        case FloridaType::fixed8:
            return "fixed8";
    //Floating point numbers
        case FloridaType::float4:
            return "float4";
        case FloridaType::float8:
            return "float8";
        default:
            return "NULLERROR";
    }

    //This is unreachable, but appeases the compiler.
    return "NULLERROR";
}

FloridaType typeReturn(std::string inString){
    //Void
    if(inString == "void"){
        return FloridaType::TVoid;
    }
    //Boolean
    if(inString == "boolean"){
        return FloridaType::Bool;
    }
    //Ufixed pointer number
    if(inString == "ufixed1"){
        return FloridaType::ufixed1;
    }
    if(inString == "ufixed2"){
        return FloridaType::ufixed2;
    }
    if(inString == "ufixed4"){
        return FloridaType::ufixed4;
    }
    if(inString == "ufixed8"){
        return FloridaType::ufixed8;
    }
    //Fixed point numbers.
    if(inString == "fixed1"){
        return FloridaType::fixed1;
    }
    if(inString == "fixed2"){
        return FloridaType::fixed2; 
    }
    if(inString == "fixed4"){
        return FloridaType::fixed4;
    }
    if(inString == "fixed8"){
        return FloridaType::fixed8;
    }
    //Floating point numbers.
    if(inString == "float4"){
        return FloridaType::float4;
    }
    if(inString == "float8"){
        return FloridaType::float8;
    }
    return FloridaType::Null;
}

inline int64_t sizeReturn(FloridaType input){
    return (input - ufixed1) % 4;
}

int64_t allocationSize(FloridaType input){
        switch(input){
            case FloridaType::Character:
                return 1;
            case FloridaType::Bool:
                return 1;
            case FloridaType::ufixed8:
                return 8;
            case FloridaType::ufixed4:
                return 4;
            case FloridaType::ufixed2:
                return 2;
            case FloridaType::ufixed1:
                return 1;
            case FloridaType::fixed8:
                return 8;
            case FloridaType::fixed4:
                return 4;
            case FloridaType::fixed2:
                return 2;
            case FloridaType::fixed1:
                return 1;
            case FloridaType::float8:
                return 8;
            case FloridaType::float4:
                return 4;
            default:
                return 0;
        }
    }



//TypecastClass
    TypecastClass::TypecastClass(){
        //This is just a placeholder. It will be changed later.
        type = FloridaType::Typecast;
        nodeType = NodeType::NTTypecastClass;
    }

    void TypecastClass::CodePrint(std::string inLeft, std::string inRight){
        body.CodePrint(inLeft, inRight);
    }

    std::string TypecastClass::ToString(std::string inLeft, std::string inRight){   
        return body.ToString(inLeft, inRight);
    }

    Scope* TypecastClass::Linker(Scope* input){
        return body.Linker(input); 
    }

    void TypecastClass::FLVMCodeGen(Instructions* inInstructions){
        types result;
        //Generate the code.
        body.FLVMCodeGen(inInstructions);
        //Push the instruction.
        result.operation[0] = Operation::ITypecast;
        inInstructions->push(result);
        //Push the first type.
        result.type[0] = type;
        inInstructions->push(result);
        //Push the second type.
        result.type[0] = secondType;
        inInstructions->push(result);
    }



//Scope
    Scope::Scope(){
        nodeType = NodeType::NTScope;
    }

    //Determine where a particular variable exists in a given scope.
    //If it is not found, then return -1.
    int64_t Scope::whereVariable(std::string input){
        Initialize* currInit = allInitializations;
        int64_t count = 0;
        int64_t result = -1;
        //If it exists, then we'll find the position.
        while(currInit != nullptr){
            if(currInit->thisVariable->thisToken.getName() == input){
                result = count;
                currInit = currInit->next;
            } else {
                count++;
                currInit = currInit->next;
            }
        }
        //If there is no such member, return -1.
        return result;
    }

    //Given a variable name, find its initialization.
    Initialize* Scope::getInit(std::string input){
        Initialize* currInit = allInitializations;
        //If it exists, then we'll find the position.
        while(currInit != nullptr){
            if(currInit->thisVariable->thisToken.getName() == input){
                return currInit;
            } else {
                currInit = currInit->next;
            }
        }
        //If there is no such member, return -1.
        return nullptr;
    }

    //Determine if a particular function exists in a given scope.
    //If it is found, then return its pointer.
    //Otherwise, return the nullptr.
    Function* Scope::funGet(std::string input){
        Function* currFun = functions;
        //If it exists, then we'll find the function.
        while(currFun != nullptr){
            if(currFun->name == input){
                return currFun;
            }
            currFun = currFun->next;
        }
        //If there is no such member, return the nullptr.
        return nullptr;
    }

    //Determine if a particular object exists in a given scope.
    //If it is found, then return its pointer.
    //Otherwise, return the nullptr.
    ObjectClass* Scope::objGet(std::string input){
        ObjectClass* currObj = allObjects;
        if(currObj != nullptr){
            while(currObj != nullptr){
                if(std::string(currObj->name) == input){
                    return currObj;
                } else {
                    currObj = currObj->next;
                }
            }
        }
        return nullptr;
    }

    //Add the Initialization to the two linked lists that sort
    //them by order found and size in bytes.
    void Scope::push(Initialize* input){
        //Adjust `input` for simplicity.
        int64_t byteSize = allocationSize(input->thisVariable->type);
        int64_t theirSize = 0;
        //If there are no initializations, then just slap the variable onto the list.
        if(allInitializations == nullptr){
            allInitializations = input;
            sortedInitializations = input;
            return;
        }
        Initialize* currentInitialize = allInitializations;
        Initialize* previousInitialize = nullptr;
        //Reach the tail end of the "linked list" of initializations.
        while(currentInitialize->next != nullptr){
            currentInitialize = currentInitialize->next;
        }

        //Append the initialization to the tail end of the "linked list."
        currentInitialize->next = input;

        //Reach the end of the sorted list.
        currentInitialize = sortedInitializations;
        while(currentInitialize->memoryOrder != nullptr){
            currentInitialize = currentInitialize->memoryOrder;
        }
        //If the input is some object, then place it
        //with the other variables whose memory sizes
        //are multiples of the architecture's size (x32, x64, x128, etc.).
        if(input->thisVariable->objectType != nullptr){
            while(currentInitialize->thisVariable->objectType != nullptr){
                currentInitialize = currentInitialize->memoryOrder;
            }

            input->memoryOrder = currentInitialize->memoryOrder;
            currentInitialize->memoryOrder = input;
            return;
        }

        currentInitialize = sortedInitializations;
        //This will place input in a sorted place based on size in the linked list.
        while(currentInitialize != nullptr){
            theirSize = allocationSize(currentInitialize->thisVariable->type);
            if(byteSize <= theirSize){
                previousInitialize = currentInitialize;
                currentInitialize = currentInitialize->memoryOrder;
                continue;
            } else {
                break;
            }
        }

        if(previousInitialize == nullptr){
            input->memoryOrder = sortedInitializations;
            sortedInitializations = input;
        } else {
            previousInitialize->memoryOrder = input;
            input->memoryOrder = currentInitialize;
        }
    }

    void Scope::push(Function* input){
        //If there are no functions, then just slap the function onto the list.
        if(functions == nullptr){
            functions = input;
            return;
        }
        Function* currFun = functions;
        //Reach the tail end of the "linked list" of functions.
        while(currFun->next != nullptr){
            currFun = currFun->next;
        }

        //Append the function to the tail end of the "linked list."
        currFun->next = input;

    }

    void Scope::push(ObjectClass* input){
        //If there are no objects, then this is the first defined class in the scope.
        if(allObjects == nullptr){
            allObjects = input;
            return;
        }
        ObjectClass* currObj = allObjects;
        //Find the last element of the linked list.
        while(currObj->next != nullptr){
            currObj = currObj->next;
        }

        currObj->next = input;
    }

    void Scope::byteAssign(){
        if(allInitializations == nullptr){
            return;
        }
        Initialize* currentInitialization = sortedInitializations;
        int64_t byteSize;
        const int64_t bitmask = 7;
        while(currentInitialization != nullptr){
            //Determine the size of the variable's allocation.
            if(currentInitialization->thisVariable->objectType == nullptr){
                byteSize = allocationSize(currentInitialization->thisVariable->type);
            } else {
                byteSize = currentInitialization->thisVariable->objectType->memorySize;
            }
            //Assign the current size to the variable's position in memory.
            currentInitialization->thisVariable->stackBytePosition = variableSlotSize;
            //Increase the size of the stack for the next variable's placement.
            variableSlotSize += byteSize;
            currentInitialization = currentInitialization->memoryOrder;
        }
        //In case the memory used isn't an exact multiple of 8, pad it.
        variableSlotSize += bitmask & (8 - (bitmask & variableSlotSize));
    }


    
    void Scope::CodePrint(std::string inLeft, std::string inRight){
        if(body != nullptr){
            body->CodePrint(inLeft, ";");
        }
    }

    std::string Scope::ToString(std::string inLeft, std::string inRight){
        if(body != nullptr){
            return body->ToString(inLeft, ";");
        } else {
            return "";
        }
    }

//TO DO: Link all variables, objects, and functions, then byte assign as needed.
    Scope* Scope::Linker(Scope* input){
        return body->Linker(this);
    }

    void Scope::FLVMCodeGen(Instructions* inInstructions){
        types result;

        //The new scope will use the last value to pick the proper scope and adjust its value.
        result.operation[0] = Operation::INewScope;
        inInstructions->push(result);
        //Be sure to addOffset this otherwise I can never adjust the unique scopes.
        result.fixed8 = whichScope;
        inInstructions->push(result);
        //This is so I can preemptively allocate slots for the scope's variables.
        result.fixed8 = variableSlotSize;
        inInstructions->push(result);
        if(body != nullptr){
            body->FLVMCodeGen(inInstructions);
        }
        //Push the delete scope operation onto the stack.
        result.operation[0] = Operation::IDeleteScope;
        inInstructions->push(result);
        //Add which here to be able to adjust the unique Scope here too.
        result.fixed8 = whichScope;
        inInstructions->push(result);
    }



    bool Scope::hasVariable(std::string_view input){
        //Go through all scopes as needed.
        Scope* currentScope = this;
        Initialize* currentInitialize = nullptr;
        while(currentScope != nullptr){
            currentInitialize = currentScope->allInitializations;
            //Check all of the initializations in the scope.
            while(currentInitialize != nullptr){
                if(currentInitialize->thisVariable->thisToken.name == input){
                    return true;
                } else {
                    currentInitialize = currentInitialize->next;
                }
            }
            currentScope = currentScope->parent;
        }

        return false;
    }

    bool Scope::hasObject(std::string_view input){
        //Go through all scopes as needed.
        Scope* currentScope = this;
        ObjectClass* currentObject = nullptr;
        while(currentScope != nullptr){
            currentObject = currentScope->allObjects;
            //Check all of the objects in the scope.
            while(currentObject != nullptr){
                if(currentObject->name == input){
                    return true;
                } else {
                    currentObject = currentObject->next;
                }
            }
            currentScope = currentScope->parent;
        }

        return false;
    }

    bool Scope::hasFunction(std::string_view input){
        //Go through all scopes as needed.
        Scope* currentScope = this;
        Function* currentFunction = nullptr;
        while(currentScope != nullptr){
            currentFunction = currentScope->functions;
            //Check all of the initializations in the scope.
            while(currentFunction != nullptr){
                if(currentFunction->name == input){
                    return true;
                } else {
                    currentFunction = currentFunction->next;
                }
            }
            currentScope = currentScope->parent;
        }

        return false;
    }

    Variable* Scope::getVariable(std::string_view input){
        //Go through all scopes as needed.
        Scope* currentScope = this;
        Initialize* currentInitialize = nullptr;
        while(currentScope != nullptr){
            currentInitialize = currentScope->allInitializations;
            //Check all of the initializations in the scope.
            while(currentInitialize != nullptr){
                if(currentInitialize->thisVariable->thisToken.name == input){
                    return currentInitialize->thisVariable;
                } else {
                    currentInitialize = currentInitialize->next;
                }
            }
            currentScope = currentScope->parent;
        }

        return nullptr;
    }

    Variable* Scope::getVariable(int64_t input){
        Initialize* currentInitialize = allInitializations;
        while(currentInitialize != nullptr){
            if(currentInitialize->thisVariable->stackBytePosition == input){
                return currentInitialize->thisVariable;
            } else {
                currentInitialize = currentInitialize->next;
            }
        }

        return nullptr;
    }

    ObjectClass* Scope::getObject(std::string_view input){
        //Go through all scopes as needed.
        Scope* currentScope = this;
        ObjectClass* currentObject = nullptr;
        while(currentScope != nullptr){
            currentObject = currentScope->allObjects;
            //Check all of the objects in the scope.
            while(currentObject != nullptr){
                if(currentObject->name == input){
                    return currentObject;
                } else {
                    currentObject = currentObject->next;
                }
            }
            currentScope = currentScope->parent;
        }

        return nullptr;
    }

    Function* Scope::getFunction(std::string_view input){
        //Go through all scopes as needed.
        Scope* currentScope = this;
        Function* currentFunction = nullptr;
        while(currentScope != nullptr){
            currentFunction = currentScope->functions;
            //Check all of the initializations in the scope.
            while(currentFunction != nullptr){
                if(currentFunction->name == input){
                    return currentFunction;
                } else {
                    currentFunction = currentFunction->next;
                }
            }
            currentScope = currentScope->parent;
        }

        return nullptr;
    }



//Literal
    Literal::Literal(){
        //The type will be determined after a Literal is created.
        value.object = nullptr;
        nodeType = NodeType::NTLiteral;
    }

    void Literal::CodePrint(std::string inLeft, std::string inRight){
        switch(type){
            case ufixed1:
                std::cout << std::to_string(value.ufixed1[0]);
                break;
            case ufixed2:
                std::cout << std::to_string(value.ufixed2[0]);
                break;
            case ufixed4:
                std::cout << std::to_string(value.ufixed4[0]);
                break;
            case ufixed8:
                std::cout << std::to_string(value.ufixed8);
                break;
            case fixed1:
                std::cout << std::to_string(value.fixed1[0]);
                break;
            case fixed2:
                std::cout << std::to_string(value.fixed2[0]);
                break;
            case fixed4:
                std::cout << std::to_string(value.fixed4[0]);
                break;
            case fixed8:
                std::cout << std::to_string(value.fixed8);
                break;
            case float4:
                std::cout << std::to_string(value.float4[0]);
                break;
            case float8:
                std::cout << std::to_string(value.float8);
                break;
            case Bool:
                if(value.boolean[0]){
                    std::cout << "\x1b[32mtrue\x1b[0m";
                } else {
                    std::cout << "\x1b[31mfalse\x1b[0m";
                }
                break;
            default:
                break;
            //Error
        }
    }

    std::string Literal::ToString(std::string inLeft, std::string inRight){
        switch(type){
            case ufixed1:
                return std::to_string(value.ufixed1[0]);
                break;
            case ufixed2:
                return std::to_string(value.ufixed2[0]);
                break;
            case ufixed4:
                return std::to_string(value.ufixed4[0]);
                break;
            case ufixed8:
                return std::to_string(value.ufixed8);
                break;
            case fixed1:
                return std::to_string(value.fixed1[0]);
                break;
            case fixed2:
                return std::to_string(value.fixed2[0]);
                break;
            case fixed4:
                return std::to_string(value.fixed4[0]);
                break;
            case fixed8:
                return std::to_string(value.fixed8);
                break;
            case float4:
                return std::to_string(value.float4[0]);
                break;
            case float8:
                return std::to_string(value.float8);
                break;
            case Bool:
                if(value.boolean[0]){
                    return "\x1b[32mtrue\x1b[0m";
                } else {
                    return "\x1b[31mfalse\x1b[0m";
                }
                break;
            default:
                return "";
                break;
            //Error
        }
    }

    Scope* Literal::Linker(Scope* input){
        return input;
    }

    void Literal::FLVMCodeGen(Instructions* inInstructions){
        types result;
        //Generate a push instruction.
        result.operation[0] = Operation::IPush;
        inInstructions->push(result);
        //Add the type for debugging purposes.
        result.type[0] = type;
        inInstructions->push(result);
        //The primitive to be pushed.
        result = value;
        inInstructions->push(result);
    }



//Body
    Body::Body(){
        current = nullptr;
        next = nullptr;
        nodeType = NodeType::NTBody;
    }

    void Body::CodePrint(std::string inLeft, std::string inRight){
        current.CodePrint(inLeft, inRight);
        if(next != nullptr){
            std::cout << '\n';
            next->CodePrint(inLeft, inRight);
        }
    }

    std::string Body::ToString(std::string inLeft, std::string inRight){
        if(next != nullptr){
            if(current.nodeType == next->current.nodeType){
                return current.ToString(inLeft, inRight) + "\n" + next->ToString(inLeft, inRight);
            } else {
                return current.ToString(inLeft, inRight) + "\n\n" + next->ToString(inLeft, inRight);
            }
        } else {
            return current.ToString(inLeft, inRight);
        }   
    }

    Scope* Body::Linker(Scope* input){
        if(next != nullptr){
            next->Linker(input);
        }
        return current.Linker(input);
    }

    void Body::FLVMCodeGen(Instructions* inInstructions){
        //Add the current chunk of code if it is not a function.
        if(current.nodeType != NodeType::NTFunction){
            current.FLVMCodeGen(inInstructions);
            //After the line has finished execution, pop it from the stack.
            //inInstructions.push_back(Instruction(Operation::pop));
        }
        //If next isn't a nullptr, then generate code for it too.
        if(next != nullptr){
            next->FLVMCodeGen(inInstructions);
        }
    }



//Chain of access
    ChainOfAccess::ChainOfAccess(){
        nodeType = NodeType::NTChainOfAccess;
    }

    void ChainOfAccess::CodePrint(std::string inLeft, std::string inRight){
        std::cout << ToString(inLeft, inRight);
    }

    std::string ChainOfAccess::ToString(std::string inLeft, std::string inRight){
        return body.ToString(inLeft, inRight);
    }

    Scope* ChainOfAccess::Linker(Scope* input){
        return body.Linker(input);
    }

    void ChainOfAccess::FLVMCodeGen(Instructions* inInstructions){
        types thing;

        //Generate the push instruction.
        thing.operation[0] = Operation::IPush;
        inInstructions->push(thing);
        //Get the scope's number.
        thing.fixed8 = whichScope->whichScope;
        inInstructions->push(thing);
        //Generate the find scope instruction.
        thing.operation[0] = Operation::IFindScope;
        inInstructions->push(thing);
        //Add the two pointers together.
        thing.operation[0] = Operation::IAdd;
        inInstructions->push(thing);
        //Add them as fixed8.
        thing.type[0] = FloridaType::fixed8;
        inInstructions->push(thing);
        inInstructions->push(thing);
        //Push to the instructions twice to clarify both are fixed8.
    }



//Variable
    Variable::Variable(){
        nodeType = NodeType::NTVariable;
    }

    void Variable::CodePrint(std::string inLeft, std::string inRight){
        std::cout << thisToken.getName();
    }

    std::string Variable::ToString(std::string inLeft, std::string inRight){
        return std::string(thisToken.name);
    }

    Scope* Variable::Linker(Scope* input){
        Variable* currentVariable = input->getVariable(thisToken.name);

        if(currentVariable != nullptr){
            owner = currentVariable->owner;
            stackBytePosition = currentVariable->stackBytePosition;
            value = currentVariable->value;
            objectType = currentVariable->objectType;
        } else {
            //Error, unlinkable variable found.
        }
        return input;
    }

    void Variable::FLVMCodeGen(Instructions* inInstructions){
        types result;
        //Check if the variable is an object.
        //If it is, fetch everything.
        if(objectType != nullptr){
            //This will fetch the full object.
            for(uint64_t i = 0; i < objectType->memorySize / 8; i++){
                result.operation[0] = Operation::IFetch8;
                inInstructions->push(result);
                result.fixed8 = stackBytePosition + i * 8;
                inInstructions->push(result);
            }

            return;
        }

        //More math-magic. I can map the `type` to the correct `operation`.
        int64_t bitmask = 7L;
        //Determine which fetch operation is needed.
        result.operation[0] = (Operation) ((bitmask & (type - FloridaType::ufixed1)) + Operation::IAssign1);
        inInstructions->push(result);
        //Get which scope the variable is in.
        result.fixed8 = owner->whichScope;
        inInstructions->push(result);
        //This is where in the stack the variable starts.
        result.fixed8 = stackBytePosition;
        inInstructions->push(result);
    }



//Pointer
    Pointer::Pointer(){
        nodeType = NodeType::NTPointer;
    }

    void Pointer::CodePrint(std::string inLeft, std::string inRight){
        std::cout << thisToken.getName();
    }

    std::string Pointer::ToString(std::string inLeft, std::string inRight){
        return thisToken.getName();
    }

    //TO DO
    Scope* Pointer::Linker(Scope* input){
        return nullptr;
    }

    //TO DO
    void Pointer::FLVMCodeGen(Instructions* inInstructions){
        //TO DO
    }



//This keyword
    ThisKeyword::ThisKeyword(){
        nodeType = NodeType::NTThisKeyword;
    }

    void ThisKeyword::CodePrint(std::string inLeft, std::string inRight){
        std::cout << "this";
    }

    std::string ThisKeyword::ToString(std::string inLeft, std::string inRight){
        return "this";
    }

    Scope* ThisKeyword::Linker(Scope* input){
        owner = input;
        return input;
    }

    //TO DO
    void ThisKeyword::FLVMCodeGen(Instructions* inInstructions){
        //TO DO
    }



//Initialize
    Initialize::Initialize(){
        nodeType = NodeType::NTInitialize;
    };

    void Initialize::CodePrint(std::string inLeft, std::string inRight){
        if(thisVariable->objectType != nullptr){
            if(code != nullptr){
                std::cout <<  inLeft << std::string(thisVariable->objectType->name);
                std::cout << " " << thisVariable->thisToken.getName() << " = ";
                code.CodePrint(inLeft, inRight);
                std::cout << inRight;
                return;
            } else {
                std::cout << inLeft << std::string(thisVariable->objectType->name) << " " << thisVariable->thisToken.getName() << inRight;
            }
        } else {
            if(code != nullptr){
                std::cout << inLeft << typeString(thisVariable->thisToken.type) << " " << thisVariable->thisToken.getName() << " = ";
                code.CodePrint(inLeft, inRight);
                std::cout << inRight;
            } else {
                std::cout << inLeft << typeString(thisVariable->thisToken.type) << " " << thisVariable->thisToken.getName() << inRight;
            }
        }
    }

    std::string Initialize::ToString(std::string inLeft, std::string inRight){
        if(thisVariable->objectType != nullptr){
            if(code != nullptr){
                return  inLeft + std::string(thisVariable->objectType->name) + 
                " " + thisVariable->thisToken.getName() + " = " + 
                code.ToString(inLeft, inRight) + inRight;
            } else {
                return inLeft + std::string(thisVariable->objectType->name) + " " + thisVariable->thisToken.getName() + inRight;
            }
        } else {
            if(code != nullptr){
                return inLeft + typeString(thisVariable->thisToken.type) + " " + thisVariable->thisToken.getName() + " = " +
                code.ToString(inLeft, inRight) + inRight;
            } else {
                return inLeft + typeString(thisVariable->thisToken.type) + " " + thisVariable->thisToken.getName() + inRight;
            }
        }
    }

    Scope* Initialize::Linker(Scope* input){
        if(code != nullptr){
            code.Linker(input);
        }
        return input;
    }

    void Initialize::FLVMCodeGen(Instructions* inInstructions){
        //If there's code, then generate it.
        if(code != nullptr){
            //Generate the code for the right hand side.
            code.FLVMCodeGen(inInstructions);

            //Get the correct byte size.
            types result;
            switch(allocationSize(type)){
                case 1:
                    result.operation[0] = Operation::IAssign1;
                    break;
                case 2:
                    result.operation[0] = Operation::IAssign2;
                    break;
                case 4:
                    result.operation[0] = Operation::IAssign4;
                    break;
                case 8:
                    result.operation[0] = Operation::IAssign8;
                    break;
            }
            inInstructions->push(result);
            //Get which scope this belongs to.
            result.fixed8 = thisVariable->owner->whichScope;
            inInstructions->push(result);
            //Get the stack offset.
            result.fixed8 = thisVariable->stackBytePosition;
            inInstructions->push(result);
        }
    }

    //Append the `input` to the end of the linked list of Initializations.
    void Initialize::append(Initialize* input, void* head){
        Initialize* current = this;
        while(current->next != nullptr){
            current = current->next;
        }
        current->next = input;
    }

    //Append `input` to the end of the `memoryOrder` linked list.
    void Initialize::memoryAppend(Initialize* input, void* head){
        Initialize* current = this;
        while(current->memoryOrder != nullptr){
            current = current->memoryOrder;
        }
        current->memoryOrder = input;
    }



//Assignment =
    Assignment::Assignment(){
        nodeType = NodeType::NTAssignment;
    };

    void Assignment::CodePrint(std::string inLeft, std::string inRight){
        std::cout << inLeft;
        left.CodePrint(inLeft, inRight);
        std::cout << " = ";
        right.CodePrint(inLeft, inRight);
        std::cout << inRight;
    }

    std::string Assignment::ToString(std::string inLeft, std::string inRight){
        return inLeft + left.ToString(inLeft, inRight) + 
        " = " + 
        right.ToString(inLeft, inRight) + inRight;
    }

    Scope* Assignment::Linker(Scope* input){
        right.Linker(input);
        return left.Linker(input);
    }

    //TO FIX
    void Assignment::FLVMCodeGen(Instructions* inInstructions){
        //Evaluate the right hand side before assigning.
        if(right != nullptr){
            right.FLVMCodeGen(inInstructions);
        }
        //Generate the pointer that will be used to assign to.
        left.FLVMCodeGen(inInstructions);
        //Determine which assign size is needed.
        switch(left.type){
            default:
                return;
        }
    }


    
//Add +
    Addition::Addition(){
        nodeType = NodeType::NTAddition;
    }

    void Addition::CodePrint(std::string inLeft, std::string inRight){
        left.CodePrint(inLeft, inRight);
        std::cout << " + ";
        right.CodePrint(inLeft, inRight);
    }

    std::string Addition::ToString(std::string inLeft, std::string inRight){
        return left.ToString(inLeft, inRight) + 
        " + " +
        right.ToString(inLeft, inRight);
    }

    Scope* Addition::Linker(Scope* input){
        right.Linker(input);
        return left.Linker(input);
    }

    void Addition::FLVMCodeGen(Instructions* inInstructions){
        types result;

        //Generate the code for the left hand object.
        left.FLVMCodeGen(inInstructions);
        //Generate the code for the right hand object.
        right.FLVMCodeGen(inInstructions);
        //Push the operation.
        result.operation[0] = Operation::IAdd;
        inInstructions->push(result);
        //Push the left type.
        result.type[0] = left.type;
        inInstructions->push(result);
        //Push the right type.
        result.type[0] = right.type;
        inInstructions->push(result);
    }



//Subtraction -
    Subtraction::Subtraction(){
        nodeType = NodeType::NTSubtraction;
    }

    void Subtraction::CodePrint(std::string inLeft, std::string inRight){
        left.CodePrint(inLeft, inRight);
        std::cout << " - ";
        right.CodePrint(inLeft, inRight);
    }

    std::string Subtraction::ToString(std::string inLeft, std::string inRight){
        return left.ToString(inLeft, inRight) + 
        " - " +
        right.ToString(inLeft, inRight);
    }

    Scope* Subtraction::Linker(Scope* input){
        right.Linker(input);
        return left.Linker(input);
    }

    void Subtraction::FLVMCodeGen(Instructions* inInstructions){
        types result;

        //Generate the code for the left hand object.
        left.FLVMCodeGen(inInstructions);
        //Generate the code for the right hand object.
        right.FLVMCodeGen(inInstructions);
        //Push the operation.
        result.operation[0] = Operation::ISubtract;
        inInstructions->push(result);
        //Push the left type.
        result.type[0] = left.type;
        inInstructions->push(result);
        //Push the right type.
        result.type[0] = right.type;
        inInstructions->push(result);
    }



//Multiply *
    Multiplication::Multiplication(){
        nodeType = NodeType::NTMultiplication;
    }

    void Multiplication::CodePrint(std::string inLeft, std::string inRight){
        left.CodePrint(inLeft, inRight);
        std::cout << " * ";
        right.CodePrint(inLeft, inRight);
    }

    std::string Multiplication::ToString(std::string inLeft, std::string inRight){
        return left.ToString(inLeft, inRight) + 
        " * " + 
        right.ToString(inLeft, inRight);
    }

    Scope* Multiplication::Linker(Scope* input){
        right.Linker(input);
        return left.Linker(input);
    }

    void Multiplication::FLVMCodeGen(Instructions* inInstructions){
        types result;
        
        //Generate the code for the left hand object.
        left.FLVMCodeGen(inInstructions);
        //Generate the code for the right hand object.
        right.FLVMCodeGen(inInstructions);
        //Push the operation.
        result.operation[0] = Operation::IMultiply;
        inInstructions->push(result);
        //Push the left type.
        result.type[0] = left.type;
        inInstructions->push(result);
        //Push the right type.
        result.type[0] = right.type;
        inInstructions->push(result);
    }



//Division /
    Division::Division(){
        nodeType = NodeType::NTDivision;
    };

    void Division::CodePrint(std::string inLeft, std::string inRight){
        left.CodePrint(inLeft, inRight);
        std::cout << " / ";
        right.CodePrint(inLeft, inRight);
    }

    std::string Division::ToString(std::string inLeft, std::string inRight){
        return left.ToString(inLeft, inRight) +
        " / " +
        right.ToString(inLeft, inRight);
    }

    Scope* Division::Linker(Scope* input){
        right.Linker(input);
        return left.Linker(input);
    }

    void Division::FLVMCodeGen(Instructions* inInstructions){
        types result;

        //Generate the code for the left hand object.
        left.FLVMCodeGen(inInstructions);
        //Generate the code for the right hand object.
        right.FLVMCodeGen(inInstructions);
        //Push the operation.
        result.operation[0] = Operation::IDivide;
        inInstructions->push(result);
        //Push the left type.
        result.type[0] = left.type;
        inInstructions->push(result);
        //Push the right type.
        result.type[0] = right.type;
        inInstructions->push(result);
    }



//Absolute Value ||
    AbsoluteValue::AbsoluteValue(){
        nodeType = NodeType::NTAbsoluteValue;
    }

    void AbsoluteValue::CodePrint(std::string inLeft, std::string inRight){
        std::cout << ToString(inLeft, inRight);
    }

    std::string AbsoluteValue::ToString(std::string inLeft, std::string inRight){
        return "|" + subexpression.ToString(inLeft, inRight) + "|";
    }

    Scope* AbsoluteValue::Linker(Scope* input){
        return subexpression.Linker(input);
    }

    //TO DO
    void AbsoluteValue::FLVMCodeGen(Instructions* Instructions){

    }



//Parentheses ()
    Parentheses::Parentheses(){
       nodeType = NodeType::NTParentheses;
    }

    void Parentheses::CodePrint(std::string inLeft, std::string inRight){
        std::cout << "(";
        subexpression.CodePrint(inLeft, inRight);
        std::cout << ")";
    }

    std::string Parentheses::ToString(std::string inLeft, std::string inRight){
        return "(" + subexpression.ToString(inLeft, inRight) + ")";
    }

    Scope* Parentheses::Linker(Scope* input){
        return subexpression.Linker(input);
    }

    void Parentheses::FLVMCodeGen(Instructions* inInstructions){
        //Generate the code for the subexpression.
        subexpression.FLVMCodeGen(inInstructions);
    }



//Brackets []
    Brackets::Brackets(){
        nodeType = NodeType::NTBrackets;
    }

    void Brackets::CodePrint(std::string inLeft, std::string inRight){
        std::cout << ToString(inLeft, inRight);
    }

    std::string Brackets::ToString(std::string inLeft, std::string inRight){
        return "[" + subexpression.ToString(inLeft, inRight) + "]";
    }

    Scope* Brackets::Linker(Scope* input){
        return subexpression.Linker(input);
    }

    //TO DO
    void Brackets::FLVMCodeGen(Instructions* inInstructions){

    }



//Negative -
    Negative::Negative(){
        nodeType = NodeType::NTNegative;
    }

    void Negative::CodePrint(std::string inLeft, std::string inRight){
        std::cout << "-";
        right.CodePrint(inLeft, inRight);
    }

    std::string Negative::ToString(std::string inLeft, std::string inRight){
        return "-" + right.ToString(inLeft, inRight);
    }

    Scope* Negative::Linker(Scope* input){
        return right.Linker(input);
    }

    void Negative::FLVMCodeGen(Instructions* inInstructions){
        types result;

        right.FLVMCodeGen(inInstructions);
        //Push back the instruction for -
        result.operation[0] = Operation::INegate;
        inInstructions->push(result);
    }



//Exponent ^
    Exponent::Exponent(){
        nodeType = NodeType::NTExponent;
    }

    void Exponent::CodePrint(std::string inLeft, std::string inRight){
        std::cout << ToString(inLeft, inRight);
    }

    std::string Exponent::ToString(std::string inLeft, std::string inRight){
        return left.ToString(inLeft, inRight) + "^" + right.ToString(inLeft, inRight);
    }

    Scope* Exponent::Linker(Scope* input){
        right.Linker(input);
        return left.Linker(input);
    }

    //TO DO
    void Exponent::FLVMCodeGen(Instructions* inInstructions){
        
    }



//Equal ==
    Equal::Equal(){
        nodeType = NodeType::NTEqual;
    }

    void Equal::CodePrint(std::string inLeft, std::string inRight){
        left.CodePrint(inLeft, inRight);
        std::cout << " == ";
        right.CodePrint(inLeft, inRight);
    }

    std::string Equal::ToString(std::string inLeft, std::string inRight){
        return left.ToString(inLeft, inRight) + " == " + right.ToString(inLeft, inRight);
    }

    Scope* Equal::Linker(Scope* input){
        right.Linker(input);
        return left.Linker(input);
    }

    void Equal::FLVMCodeGen(Instructions* inInstructions){
        types result;
        left.FLVMCodeGen(inInstructions);
        right.FLVMCodeGen(inInstructions);
        //Push back the instruction for ==
        result.operation[0] = Operation::IEquals;
        inInstructions->push(result);
    }



//Not equal !=
    NotEqual::NotEqual(){
        nodeType = NodeType::NTNotEqual;
    }

    void NotEqual::CodePrint(std::string inLeft, std::string inRight){
        left.CodePrint(inLeft, inRight);
        std::cout << " != ";
        right.CodePrint(inLeft, inRight);
    }

    std::string NotEqual::ToString(std::string inLeft, std::string inRight){
        return left.ToString(inLeft, inRight) + " != " + right.ToString(inLeft, inRight);
    }

    Scope* NotEqual::Linker(Scope* input){
            right.Linker(input);
            return left.Linker(input);
        }

    void NotEqual::FLVMCodeGen(Instructions* inInstructions){
        types result;
        left.FLVMCodeGen(inInstructions);
        right.FLVMCodeGen(inInstructions);
        //Push back the instruction for !=
        result.operation[0] = Operation::INEquals;
        inInstructions->push(result);
    }



//Greater than >
    GreaterThan::GreaterThan(){
        nodeType = NodeType::NTGreaterThan;
    }

    void GreaterThan::CodePrint(std::string inLeft, std::string inRight){
        left.CodePrint(inLeft, inRight);
        std::cout << " > ";
        right.CodePrint(inLeft, inRight);
    }

    std::string GreaterThan::ToString(std::string inLeft, std::string inRight){
        return left.ToString(inLeft, inRight) + " > " + right.ToString(inLeft, inRight);
    }

    Scope* GreaterThan::Linker(Scope* input){
        right.Linker(input);
        return left.Linker(input);
    }

    void GreaterThan::FLVMCodeGen(Instructions* inInstructions){
        types result;
        left.FLVMCodeGen(inInstructions);
        right.FLVMCodeGen(inInstructions);
        //Push back the instruction for >
        result.operation[0] = Operation::IGreater;
        inInstructions->push(result);
    }



//Greater than or equal to >=
    GreaterThanOr::GreaterThanOr(){
        nodeType = NodeType::NTGreaterThanOr;
    }

    void GreaterThanOr::CodePrint(std::string inLeft, std::string inRight){
        left.CodePrint(inLeft, inRight);
        std::cout << " >= ";
        right.CodePrint(inLeft, inRight);
    }

    std::string GreaterThanOr::ToString(std::string inLeft, std::string inRight){
        return left.ToString(inLeft, inRight) + " >= " + right.ToString(inLeft, inRight);
    }

    Scope* GreaterThanOr::Linker(Scope* input){
        right.Linker(input);
        return left.Linker(input);
    }

    void GreaterThanOr::FLVMCodeGen(Instructions* inInstructions){
        types result;   
        left.FLVMCodeGen(inInstructions);
        right.FLVMCodeGen(inInstructions);
        //Push back the instruction for >=
        result.operation[0] = Operation::IGreaterOr;
        inInstructions->push(result);
    }



//Less than <
    LessThan::LessThan(){
        nodeType = NodeType::NTLessThan;
    }

    void LessThan::CodePrint(std::string inLeft, std::string inRight){
        left.CodePrint(inLeft, inRight);
        std::cout << " < ";
        right.CodePrint(inLeft, inRight);
    }

    std::string LessThan::ToString(std::string inLeft, std::string inRight){
        return left.ToString(inLeft, inRight) + " < " + right.ToString(inLeft, inRight);
    }

    Scope* LessThan::Linker(Scope* input){
        right.Linker(input);
        return left.Linker(input);
    }

    void LessThan::FLVMCodeGen(Instructions* inInstructions){
        types result;
        left.FLVMCodeGen(inInstructions);
        right.FLVMCodeGen(inInstructions);
        //Push back the instruction for <
        result.operation[0] = Operation::ILesser;
        inInstructions->push(result);
    }



//Less than or equal to <=
    LessThanOr::LessThanOr(){
        nodeType = NodeType::NTLessThanOr;
    }

    void LessThanOr::CodePrint(std::string inLeft, std::string inRight){
        left.CodePrint(inLeft, inRight);
        std::cout << " <= ";
        right.CodePrint(inLeft, inRight);
    }

    std::string LessThanOr::ToString(std::string inLeft, std::string inRight){
        return left.ToString(inLeft, inRight) + " <= " + right.ToString(inLeft, inRight);
    }

    Scope* LessThanOr::Linker(Scope* input){
        right.Linker(input);
        return left.Linker(input);
    }

    void LessThanOr::FLVMCodeGen(Instructions* inInstructions){
        types result;
        left.FLVMCodeGen(inInstructions);
        right.FLVMCodeGen(inInstructions);
        //Push back the instruction for <=
        result.operation[0] = Operation::ILesserOr;
        inInstructions->push(result);
    }



//Or OR
    Or::Or(){
        nodeType = NodeType::NTOr;
    };

    void Or::CodePrint(std::string inLeft, std::string inRight){
        left.CodePrint(inLeft, inRight);
        std::cout << " OR ";
        right.CodePrint(inLeft, inRight);
    }

    std::string Or::ToString(std::string inLeft, std::string inRight){
        return left.ToString(inLeft, inRight) + " OR " + right.ToString(inLeft, inRight);
    }

    Scope* Or::Linker(Scope* input){
        right.Linker(input);
        return left.Linker(input);
    }
    
    void Or::FLVMCodeGen(Instructions* inInstructions){
        types result;
        left.FLVMCodeGen(inInstructions);
        right.FLVMCodeGen(inInstructions);
        //Push back the instruction for OR
        result.operation[0] = Operation::IOr;
        inInstructions->push(result);
    }



//And AND
    And::And(){
        nodeType = NodeType::NTAnd;
    }

    void And::CodePrint(std::string inLeft, std::string inRight){
        left.CodePrint(inLeft, inRight);
        std::cout << " AND ";
        right.CodePrint(inLeft, inRight);
    }

    std::string And::ToString(std::string inLeft, std::string inRight){
        return left.ToString(inLeft, inRight) + " AND " + right.ToString(inLeft, inRight);
    }

    Scope* And::Linker(Scope* input){
        right.Linker(input);
        return left.Linker(input);
    }

    void And::FLVMCodeGen(Instructions* inInstructions){
        types result;
        left.FLVMCodeGen(inInstructions);
        right.FLVMCodeGen(inInstructions);
        //Push back the instruction for AND
        result.operation[0] = Operation::IAnd;
        inInstructions->push(result);
    }



//Not !
    Not::Not(){
        nodeType = NodeType::NTNot;
    }

    void Not::CodePrint(std::string inLeft, std::string inRight){
        std::cout << "!";
        right.CodePrint(inLeft, inRight);
    }

    std::string Not::ToString(std::string inLeft, std::string inRight){
        return "!" + right.ToString(inLeft, inRight);
    }

    Scope* Not::Linker(Scope* input){
        return right.Linker(input);
    }

    void Not::FLVMCodeGen(Instructions* inInstructions){
        types result;
        right.FLVMCodeGen(inInstructions);
        //Push back the operation for !
        result.operation[0] = Operation::INot;
        inInstructions->push(result);
    }



//if
    IfClass::IfClass(){
        nodeType = NodeType::NTIfClass;
    };

    void IfClass::CodePrint(std::string inLeft, std::string inRight){
        if(elseBody == nullptr){
            std::cout << inLeft << "if(";
            condition.CodePrint(inLeft, inRight);
            std::cout << "){\n";
                ifBody->CodePrint("  " + inLeft, ";");
            std::cout << "\n" << inLeft << "}\n";
        } else {
            std::cout << inLeft + "if(";
            condition.CodePrint(inLeft, ";");
            std::cout << "){\n";
                ifBody->CodePrint("  " + inLeft, inRight);
            std::cout << "\n" << inLeft << "} else {\n";
                elseBody->CodePrint("  " + inLeft, ";");
            std::cout << "\n" << inLeft << "}\n";
        }
    }

    std::string IfClass::ToString(std::string inLeft, std::string inRight){
        if(elseBody == nullptr){
            return inLeft + "if(" + 
            condition.ToString(inLeft, inRight) +
            "){\n" + 
                ifBody->ToString("  " + inLeft, ";") +
            "\n" + inLeft + "}\n";
        } else {
            return inLeft + "if(" +
            condition.ToString(inLeft, ";") +
            "){\n" +
                ifBody->ToString("  " + inLeft, inRight) +
            "\n" + inLeft + "} else {\n" + 
                elseBody->ToString("  " + inLeft, ";") +
            "\n" + inLeft + "}\n";
        }
    }

    Scope* IfClass::Linker(Scope* input){
        condition.Linker(input);
        ifBody->Linker(input);
        elseBody->Linker(input);
        return nullptr;
    }

    //TO FIX
    void IfClass::FLVMCodeGen(Instructions* inInstructions){
        //If there are no bodies then generate no instructions.
        if((ifBody == nullptr) & (elseBody == nullptr)){
            return;
        }

        types result;
        //If there is not an else statement, generate code for just an if statement.
        //otherwise, generate both bodies and cjumps as needed.
        if(elseBody == nullptr){
            //Generate the instructions for the if condition.
            condition.FLVMCodeGen(inInstructions);

            //Add the conditional jump instruction.
            result.operation[0] = Operation::ICJump;
            inInstructions->push(result);

            //Mark where the conditional jump instruction will be.
            int64_t cjumpPosition = inInstructions->instructionCount;

            //Push a conditional jump size. This will be edited later.
            result.fixed8 = cjumpPosition;
            inInstructions->push(result);

            //Add the body of code, if any.
            if(ifBody != nullptr){
                ifBody->FLVMCodeGen(inInstructions);
            }

            //Adjust the conditional jump destination.
            inInstructions->instructionSet[cjumpPosition].fixed8 = inInstructions->instructionCount - cjumpPosition;
        } else {
            //Generate the instructions for the if condition.
            condition.FLVMCodeGen(inInstructions);

            //Add the conditional jump instruction.
            result.operation[0] = Operation::ICJump;
            inInstructions->push(result);

            //Mark where the conditional jump instruction will be.
            int64_t cjumpPosition = inInstructions->instructionCount;

            //Push a cjump instruction. This will be edited later.
            result.fixed8 = cjumpPosition;
            inInstructions->push(result);
            ifBody->FLVMCodeGen(inInstructions);

            //Push an unconditional jump to skip over the else statement.
            //This will only be reached if the first branch is taken.
            result.operation[0] = Operation::IJump;
            inInstructions->push(result);

            //Get the size of the instructions set after the if body is made.
            int64_t endIfSize = inInstructions->instructionCount;

            //Adjust the conditional jump destination.
            inInstructions->instructionSet[cjumpPosition].fixed8 = endIfSize - cjumpPosition;
            
            //Generate the bytecode for the else statement.
            elseBody->FLVMCodeGen(inInstructions);

            //Adjust the unconditional jump destination.
            inInstructions->instructionSet[endIfSize].fixed8 = inInstructions->instructionCount;
        }

    }



//for
    ForLoop::ForLoop(){
        nodeType = NodeType::NTForLoop;
    };

    void ForLoop::CodePrint(std::string inLeft, std::string inRight){
        std::cout << inLeft << "for(";
        if(assign != nullptr){
            assign.CodePrint("", "");
            std::cout << "; ";
        } else {
            std::cout << ";";
        }

        if(condition != nullptr){
            condition.CodePrint("", "");
            std::cout << "; ";
        } else {
            std::cout << ";";
        }

        if(incrementer != nullptr){
            incrementer.CodePrint("", "");
        }
        std::cout << "){\n";
        body->CodePrint("  " + inLeft, inRight);
        std::cout << "\n" << inLeft << "}\n";
    }

    std::string ForLoop::ToString(std::string inLeft, std::string inRight){
        std::string temp = "";
        std::cout << inLeft << "for(";
        if(assign != nullptr){
            temp += assign.ToString("", "") + ";";
        } else {
            temp += ";";
        }

        if(condition != nullptr){
            temp += condition.ToString("", "") + ";";
        } else {
            temp += ";";
        }

        if(incrementer != nullptr){
            temp += incrementer.ToString("", "");
        }
        return inLeft + "for(" + temp + "){\n" +
        body->ToString("  " + inLeft, inRight) +
        "\n" + inLeft + "}\n";
    }

    Scope* ForLoop::Linker(Scope* input){
        if(assign != nullptr){
            assign.Linker(body);
        }
        if(condition != nullptr){
            condition.Linker(body);
        }
        if(incrementer != nullptr){
            incrementer.Linker(body);
        }
        body->Linker(body);
        return nullptr;
    }

    void ForLoop::FLVMCodeGen(Instructions* inInstructions){
        types result;
        //The initial value of a for loop.
        if(assign != nullptr){
            assign.FLVMCodeGen(inInstructions);
        }

        //Start the scope, because we don't want to continually assign/initialize.
        result.operation[0] = Operation::INewScope;
        inInstructions->push(result);
        //Determine which scope this is for.
        result.fixed8 = body->whichScope;
        inInstructions->push(result);
        //Get the variable slot size.
        result.fixed8 = body->variableSlotSize;
        inInstructions->push(result);

        //This will be where the end of the loop will unconditionally jump to.
        int64_t jumpTo = inInstructions->instructionCount;
        result.fixed8 = jumpTo;
        inInstructions->push(result);
        
        //The condition for a for loop to terminate.
        //If none is provided, then it will perpetually loop.
        if(condition != nullptr){
            condition.FLVMCodeGen(inInstructions);
        } else {
            result.boolean[0] = false;
            inInstructions->push(result);
        }

        //Pushing the conditional jump that can break the loop.
        int64_t cjumpPosition = inInstructions->instructionCount;
        result.fixed8 = cjumpPosition;
        inInstructions->push(result);

        //Add the body of instructions.
        if(body != nullptr){
            body->body->FLVMCodeGen(inInstructions);
        }

        //Add another line of code for changes at the end of the loop.
        if(incrementer != nullptr){
            incrementer.FLVMCodeGen(inInstructions);
        }

        //Place the unconditional jump instruction at the end.
        result.fixed8 = inInstructions->instructionCount;
        inInstructions->push(result);

        //Adjust the position of the conditional jump to be outside of the loop.
        inInstructions->instructionSet[cjumpPosition].fixed8 = inInstructions->instructionCount - cjumpPosition;

        //End the existing scope.
        result.operation[0] = Operation::IDeleteScope;
        inInstructions->push(result);
        //Determine which scope this is for.
        result.fixed8 = body->whichScope;
        inInstructions->push(result);
    }



//while
    WhileLoop::WhileLoop(){
        nodeType = NodeType::NTWhileLoop;
    };

    void WhileLoop::CodePrint(std::string inLeft, std::string inRight){
        std::cout << inLeft << "while(";
        if(condition != nullptr){
            condition.CodePrint(inLeft, inRight);
        }
        std::cout << "){\n";
        if(body != nullptr){
            body->CodePrint("  " + inLeft, inRight);
        }
        std::cout << "\n" << inLeft << "}\n";
    }

    std::string WhileLoop::ToString(std::string inLeft, std::string inRight){
        std::string SCondition = "";
        std::string SBody = "";

        if(condition != nullptr){
            SCondition = condition.ToString(inLeft, inRight);
        }

        if(body != nullptr){
            SBody = body->ToString("  " + inLeft, inRight);
        }
        return inLeft + "while(" + SCondition + "){\n" +
        inLeft + SBody + "\n" +
        inLeft + "}\n";
    }

    Scope* WhileLoop::Linker(Scope* input){
        if(condition != nullptr){
            condition.Linker(body);
        }
        body->Linker(body);
        return nullptr;
    }

    void WhileLoop::FLVMCodeGen(Instructions* inInstructions){
        types result;
        //Generate the push instruction.
        result.operation[0] = Operation::IPush;
        inInstructions->push(result);
        //Put the primitive next to it.
        result.fixed8 = body->whichScope;
        inInstructions->push(result);

        //Start of the scope, granted while loops don't really need scopes.
        //This is just for consistency and ease of use.
        //It just makes work easier for me.
        result.operation[0] = Operation::INewScope;
        inInstructions->push(result);
        //Don't forget which scope.
        result.fixed8 = body->whichScope;
        inInstructions->push(result);
        //Add the variable slot size.
        result.fixed8 = body->variableSlotSize;
        inInstructions->push(result);

        //Where the unconditional jump will always land.
        size_t start = inInstructions->instructionCount;
        //Generate the code for the condition, if any.
        if(condition != nullptr){
            condition.FLVMCodeGen(inInstructions);
        }
        //The location of the conditional jump statement.
        size_t here = inInstructions->instructionCount;    
        //Lay down the conditional jump.
        result.operation[0] = Operation::ICJump;
        inInstructions->push(result);
        //Generate the code for the body.
        body->body->FLVMCodeGen(inInstructions);
        //Place an unconditional jump to restart the loop.
        result.operation[0] = Operation::IJump;
        inInstructions->push(result);
        //The location to jump to.
        result.fixed8 = start;
        inInstructions->push(result);
        //Adjust where the unconditional jump will land.
        inInstructions->instructionSet[here].fixed8 = inInstructions->instructionCount - here;

        //End the scope.
        result.operation[0] = Operation::IDeleteScope;
        inInstructions->push(result);
        //Which scope is being deleted.
        result.fixed8 = body->whichScope;
        inInstructions->push(result);
    }



//Function
    Function::Function(){
        nodeType = NodeType::NTFunction;
    };

    void Function::CodePrint(std::string inLeft, std::string inRight){
        std::cout << inLeft + typeString(type) + " " + std::string(name) + "(";
        allArguments->CodePrint(inLeft, inRight);
        std::cout << "){\n";
        code->CodePrint("  " + inLeft, ";");
        std::cout << "\n" << inLeft + "}\n";
    }

    std::string Function::ToString(std::string inLeft, std::string inRight){
        std::string result = inLeft;
        result += typeString(type);
        result += " " + std::string(name) + "(";
        if(allArguments != nullptr){
            result += allArguments->ToString(inLeft, inRight);
        }
        result += "){\n";
        result += code->ToString("  " + inLeft, ";");
        result += "\n" + inLeft + "}";

        return result;
    }

    Scope* Function::Linker(Scope* input){
        if(allArguments != nullptr){
            allArguments->Linker(code);
        }
        code->Linker(code);
        return nullptr;
    }

    void Function::FLVMCodeGen(Instructions* inInstructions){
        //Change where this function starts in the program.
        if(!alreadyGenerated){
            position = inInstructions->currentInstruction;
            //If there's any code, then genereate the instructions for it.
            if(code != nullptr){
                code->body->FLVMCodeGen(inInstructions);
            }
            //If there are more functions, then define them too.
            if(allFunctions != nullptr){
                allFunctions->FLVMCodeGen(inInstructions);
            }
        }
    }



//Arguments
    Arguments::Arguments(){
        nodeType = NodeType::NTArguments;
    }

    void Arguments::CodePrint(std::string inLeft, std::string inRight){
        if(next != nullptr){
            current.CodePrint("", "");
            std::cout << ", ";
            next->CodePrint("", "");
        } else {
            return current.CodePrint("", "");
        }
    }

    std::string Arguments::ToString(std::string inLeft, std::string inRight){
        if(next != nullptr){
            return current.ToString("", "") + "," + next->ToString("", "");
        } else {
            return current.ToString("", "");
        }
    }

    Scope* Arguments::Linker(Scope* input){
        current.Linker(input);
        if(next != nullptr){
            next->Linker(input);
        }
        return nullptr;
    }

    void Arguments::FLVMCodeGen(Instructions* inInstructions){
        Arguments* currArgs = this;
        currArgs->current.FLVMCodeGen(inInstructions);
        if(currArgs->next != nullptr){
            currArgs->next->FLVMCodeGen(inInstructions);
        }
    }

    int64_t Arguments::length(){
        if(current != nullptr){
            if(next != nullptr){
                return 1 + next->length();
            } else{
                return 1;
            }
        } else {
            return 0;
        }
    }

    bool Arguments::equals(Arguments* input){
        if(current.type == input->current.type){
            if(next != nullptr){
                return next->equals(input->next);
            } else {
                return true;
            }
        }
        return false;
    }

    int64_t Arguments::matchCount(Arguments* input){
        //Check to see if there is a next argument.
        if((next != nullptr) and (input->next != nullptr)){
            //Check to see if they are the same type or not.
            if(current.type == input->current.type){
                return 1 + next->matchCount(input->next);
            } else {
                return next->matchCount(input->next);
            }
        //Otherwise just check to see if the current arguments' type match.
        } else {
            //Check to see if they are the same type or not.
            if(current.type == input->current.type){
                return 1;
            } else {
                return 0;
            }
        }
    }

    bool Arguments::hasErrors(){
        //Check to see if `current` is an error.
        if(dynamic_cast<Error*>(current.joker.node) == nullptr){
            //If there is no next, return true.
            if(next != nullptr){
                //Check to see if `next` contains an error.
                if(dynamic_cast<Arguments*>(next) != nullptr){
                    return dynamic_cast<Arguments*>(next)->hasErrors();
                } else {
                    return false;
                }
            } else {
                return true;
            }
        }
        return false;
    }



//Function calls
    FunctionCall::FunctionCall(){
        nodeType = NodeType::NTFunctionCall;
    }

    void FunctionCall::CodePrint(std::string inLeft, std::string inRight){
        std::cout << ToString(inLeft, inRight);
    }

    std::string FunctionCall::ToString(std::string inLeft, std::string inRight){
        return std::string(name.ToString(inLeft, inRight)) + arguments->ToString(inLeft, inRight);
    }

    Scope* FunctionCall::Linker(Scope* input){
        arguments->Linker(input);
        return nullptr;
    }

    void FunctionCall::FLVMCodeGen(Instructions* inInstructions){
        types result;
        //Create a new scope
        result.operation[0] = Operation::INewScope;
        inInstructions->push(result);
        //Push which scope this is.
        result.fixed8 = function->code->whichScope;
        inInstructions->push(result);
        //Push how many slots are needed by this scope.
        result.fixed8 = function->code->variableSlotSize;
        inInstructions->push(result);

        //Generate the arguments, if any.
        if(arguments != nullptr){
            arguments->FLVMCodeGen(inInstructions);
        }

        //Push the call operation.
        result.operation[0] = Operation::ICall;
        inInstructions->push(result);
        //This is where in the instruction set the function exists.
        result.fixed8 = function->position;
        inInstructions->push(result);
    }



//Index
    Index::Index(){
        nodeType = NodeType::NTIndex;
    }

    void Index::CodePrint(std::string inLeft, std::string inRight){
        std::cout << ToString(inLeft, inRight);
    }

    std::string Index::ToString(std::string inLeft, std::string inRight){
        return name.ToString(inLeft, inRight) + arguments->ToString(inLeft, inRight);
    }

    Scope* Index::Linker(Scope* input){
        name.Linker(input);
        return arguments->Linker(input);
        return nullptr;
    }

    //TO DO
    void Index::FLVMCodeGen(Instructions* inInstructions){

    }



//Return statements
    ReturnClass::ReturnClass(){
        nodeType = NodeType::NTReturnClass;
    }

    void ReturnClass::CodePrint(std::string inLeft, std::string inRight){
        std::cout << inLeft << "return ";
        statement.CodePrint(inLeft, inRight);
        std::cout << inRight;
    }

    std::string ReturnClass::ToString(std::string inLeft, std::string inRight){
        return inLeft + "return " + statement.ToString(inLeft, inRight) + inRight;
    }

    Scope* ReturnClass::Linker(Scope* input){
        statement.Linker(input);
        return nullptr;
    }

    void ReturnClass::FLVMCodeGen(Instructions* inInstructions){
        types result;
        //If there is code then generate it.
        if(statement.nodeType != NodeType::NTNull){
            statement.FLVMCodeGen(inInstructions);
        }
        //Generate the return instruction and how many scopes to exit.
        result.operation[0] = Operation::IReturn;
        //This determines how many scopes to exit.
        result.fixed8 = returnCount;
        inInstructions->push(result);
    }



//Objects
    ObjectClass::ObjectClass(){
        type = FloridaType::Object;
        nodeType = NodeType::NTObjectClass;
    }

    void ObjectClass::CodePrint(std::string inLeft, std::string inRight){
        if(code != nullptr){
            std::cout << "object " << std::string(name) << "{\n";
            code->body->CodePrint("  " + inLeft, inRight);
            std::cout << "\n" << inLeft << "}\n";
        } else {
            std::cout << "object " << std::string(name) << "{}\n";
        }
    }

    std::string ObjectClass::ToString(std::string inLeft, std::string inRight){
        if(code != nullptr){
            return "object " + std::string(name) + "{\n" + code->body->ToString("  " + inLeft, inRight) + "\n" + inLeft + "}\n";
        } else {
            return "object " + std::string(name) + "{}\n";
        }
    }

    Scope* ObjectClass::Linker(Scope* input){
        code->Linker(code);
        return nullptr;
    }

    void ObjectClass::FLVMCodeGen(Instructions* inInstructions){
        //TO DO
    }



//MemberAccess
    MemberAccess::MemberAccess(){
        nodeType = NodeType::NTMemberAccess;
    }

    void MemberAccess::CodePrint(std::string inLeft, std::string inRight){
        left.CodePrint(inLeft, inRight);
        std::cout << ".";
        right.CodePrint(inLeft, inRight);
    }

    std::string MemberAccess::ToString(std::string inLeft, std::string inRight){
        return left.ToString(inLeft, inRight) + "." + right.ToString(inLeft, inRight);
    }

    Scope* MemberAccess::Linker(Scope* input){
        Scope* newScope = left.Linker(input);
        return right.Linker(newScope);
    }

    //TO FIX
    void MemberAccess::FLVMCodeGen(Instructions* inInstructions){
        types result;
        //Push the push operation to the stack.
        result.operation[0] = Operation::IPush;
        inInstructions->push(result);
        //Push the type for debugging purposes.
        result.type[0] = FloridaType::fixed8;
        inInstructions->push(result);
        //Push the offset size to the stack.
        //result.fixed8 = left.stackBytePosition;
        inInstructions->push(result);
        //Generating the code for the right.
        right.FLVMCodeGen(inInstructions);
        //Pushing an add instruction so I can add up the offsets.
        result.operation[0] = Operation::IAdd;
        inInstructions->push(result);
        //Push the approppriate types for the VM.
        //Push it twice because both number will be fixed8.
        result.type[0] = FloridaType::fixed8;
        inInstructions->push(result);
        inInstructions->push(result);
    }



//Dereference
    Dereference::Dereference(){
        nodeType = NodeType::NTDereference;
    }

    void Dereference::CodePrint(std::string inLeft, std::string inRight){
        left.CodePrint(inLeft, inRight);
        std::cout << "->";
        right.CodePrint(inLeft, inRight);
    }

    std::string Dereference::ToString(std::string inLeft, std::string inRight){
        return left.ToString(inLeft, inRight) + "->" + right.ToString(inLeft, inRight);
    }

    //TO DO
    Scope* Dereference::Linker(Scope* input){
        Scope* newScope = left.Linker(input);
        return right.Linker(newScope);
    }

    //TO FIX
    void Dereference::FLVMCodeGen(Instructions* inInstructions){
        //Do nothing for now
    }



//Error messages
    Error::Error(){
        nodeType = NodeType::NTError;
    }

    void Error::CodePrint(std::string inLeft, std::string inRight){
        switch(errorType){
            case PError::PMissingSubexpression:
                std::cout << "???";
                return;
            case PError::PMissingLParentheses:
                std::cout << "\"(\"";
                body.CodePrint("", "");
                return;
            case PError::PMissingRParentheses:
                std::cout << "\"(\"";
                body.CodePrint("", "");
                std::cout << "\")\"";
                return;
            case PError::PMissingLCurlyBrace:
                std::cout << "\"{\"";
                body.CodePrint("", "");
                return;
            case PError::PMissingRCurlyBrace:
                body.CodePrint("", "");
                std::cout << "\"}\"\n";
                return;
            case PError::PMissingLBracket:
                std::cout << "\"[\"";
                body.CodePrint("", "");
                return;
            case PError::PMissingRBracket:
                body.CodePrint("", "");
                std::cout << "\"]\"";
                return;
            case PError::PMissingSemicolon:
                body.CodePrint("", "");
                std::cout << "\";\"";
                return;
            case PError::PMissingBar:
                body.CodePrint("", "");
                std::cout << "\"|\"";
        }
    }

    std::string Error::ToString(std::string inLeft, std::string inRight){
        switch(errorType){
            case PError::PMissingSubexpression:
                return "???";
            case PError::PMissingLParentheses:
                return "\"(\"" + body.ToString("", "") + ")";
            case PError::PMissingRParentheses:
                return "(" + body.ToString("", "") + "\")\"";
            case PError::PMissingLCurlyBrace:
                return "\"{\"" + body.ToString("", "");
            case PError::PMissingRCurlyBrace:
                return body.ToString("", "") + "\"}\"";
            case PError::PMissingLBracket:
                return "\"[\"" + body.ToString("", "");
            case PError::PMissingRBracket:
                return body.ToString("", "") + "\"]\"\n";
            case PError::PMissingSemicolon:
                return body.ToString("", "") + "\";\"";
            case PError::PMissingBar:
                return body.ToString("", "") + "\"|\"";
        }

        return "";
    }

    std::string Error::ErrorPrint(){
        switch(errorType){
            case PError::PMissingSubexpression:
                return "[R: " + std::to_string(row) + ", C: " + std::to_string(column) + "]\n\tMissing subexpression: " + body.ToString("", "") + "\n";
            case PError::PMissingLParentheses:
                return "[R: " + std::to_string(row) + ", C: " + std::to_string(column) + "]\n\tMissing left parentheses: " + "\"(\"" + body.ToString("", "") + "\n";
            case PError::PMissingRParentheses:
                return "[R: " + std::to_string(row) + ", C: " + std::to_string(column) + "]\n\tMissing right parentheses: " + "(" + body.ToString("", "")+ "\")\"\n";
            case PError::PMissingLCurlyBrace:
                return "[R: " + std::to_string(row) + ", C: " + std::to_string(column) + "]\n\tMissing left curly brace: " + "\"{\"" + body.ToString("", "") + "\n";
            case PError::PMissingRCurlyBrace:
                return "[R: " + std::to_string(row) + ", C: " + std::to_string(column) + "]\n\tMissing right curly brace: " + body.ToString("", "") + "\"}\"\n";
            case PError::PMissingLBracket:
                return "[R: " + std::to_string(row) + ", C: " + std::to_string(column) + "]\n\tMissing left bracket: " + "\"[\"" + body.ToString("", "") + "\n";
            case PError::PMissingRBracket:
                return "[R: " + std::to_string(row) + ", C: " + std::to_string(column) + "]\n\tMissing right bracket: " + body.ToString("", "") + "\"]\"\n";
            case PError::PMissingSemicolon:
                return "[R: " + std::to_string(row) + ", C: " + std::to_string(column) + "]\n\tMissing semicolon: " + body.ToString("", "") + "\";\"\n";
            case PError::PMissingBar:
                return "[R: " + std::to_string(row) + ", C: " + std::to_string(column) + "]\n\tMissing bar: " + body.ToString("", "") + "\"|\"\n";
        }

        return "";
    }

    Scope* Error::Linker(Scope* input){
        return nullptr;
    }

    //TO DO
    void Error::FLVMCodeGen(Instructions* inInstructions){
        //Do nothing
        //I may or may not generate a "bad instruction" for this
        //just so the user can have partial print outs of IR code.
    }



    UNode::UNode(){
        joker.node = nullptr;
        nodeType = NodeType::NTNull;
    }

    UNode::UNode(const UNode& input){
        type = input.type;
        joker = input.joker;
        nodeType = input.nodeType;
    }

    void UNode::CodePrint(std::string inLeft, std::string inRight){
        std::cout << ToString(inLeft, inRight);
    }

    //TO DO
    std::string UNode::ToString(std::string inLeft, std::string inRight){
        if(nodeType != NodeType::NTNull){
            return joker.node->ToString(inLeft, inRight);
        }
        //This is a problem.

        return "[ERROR: NTNullEncountered]";
    }

    Scope* UNode::Linker(Scope* input){
        if(joker.node != nullptr){
            return joker.node->Linker(input);
        }

        return nullptr;
    }

    //TO DO
    void UNode::FLVMCodeGen(Instructions* inInstructions){

    }