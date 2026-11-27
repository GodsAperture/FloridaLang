#include "Parser.hpp"
#include "Node.hpp"
#include "StackAllocator.hpp"
#include <cstring>
#include <iostream>

Function* Parser::findClosestFunction(std::vector<Function*> functions, Arguments* input){
    Function* result = nullptr;
    std::vector<Function*> similarFunctions = std::vector<Function*>();

    //Edge case: `input` is a nullptr because there are no arguments.
    if(input == nullptr){
        for(size_t i = 0; i < functions.size(); i++){
            if(functions[i]->allArguments == nullptr){
                return functions[i];
            }
        }

        //No matching function was found, throw an error.
        return nullptr;
    }

    //Filter all the functions for the ones with equal lengths.
    for(size_t i = 0; i < functions.size(); i++){
        if(functions[i]->allArguments->length() == input->length()){
            similarFunctions.push_back(functions[i]);
        }
    }

    //Edge case error, no matching function was found.
    if(similarFunctions.size() == 0){
        return nullptr;
    }
    
    int64_t count = input->matchCount(functions[0]->allArguments);
    result = functions[0];

    //Check for anything that perfectly matches the function.
    //If one isn't found, this will also check for the closest matching one.
    for(size_t i = 0; i < similarFunctions.size(); i++){
        //If it's a perfect match, return it.
        if(similarFunctions[i]->allArguments->equals(input)){
            return similarFunctions[i];
        //Otherwise, just check to see if it's a better match or not.
        } else {
            //If it's a closer match, then use it instead.
            if(input->matchCount(functions[i]->allArguments) > count){
                count = input->matchCount(functions[i]->allArguments);
                result = functions[i];
            }
        }
    }

    //This is the closest matching function that is not a perfect match.
    return result;
}

uint64_t Parser::allocationSize(FloridaType input){
    switch(input){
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

void Parser::parse(){
    Scope* result = scope();
    //The entire program is essentially a scope.
    stack->AST = result;
};

std::string Parser::ToString(){
    return stack->AST->ToString("", "");
}

void Parser::CodePrint(){
    stack->AST->CodePrint("", "");
    std::cout << "\n";
}

bool Parser::hasTokens(){
    return iter < given.size();
}

//Check if `given` has at least `input` tokens available.
bool Parser::hasTokens(int64_t input){
    return iter + input <= given.size();
}

Variable* Parser::findVariable(Scope* input){
    if(iter >= given.size()){
        return nullptr;
    }
    std::string_view name = given[iter].name;
    Scope* theScope = input;
    Initialize* theInitialization = nullptr;

    //Search each parent scope.
    while(theScope != nullptr){
        theInitialization = theScope->allInitializations;
        //Check all variables in a given scope.
        while(theInitialization != nullptr){
            //If the variable in question is found then
            //increment iter and return the variable.
            if(theInitialization->thisVariable->thisToken.name == name){
                iter++;
                return theInitialization->thisVariable;
            }
            theInitialization = theInitialization->next;
        }
        theScope = theScope->parent;
    }

    return nullptr;
}

ThisKeyword* Parser::checkForThis(Scope* input){
    if(check("this")){
        ThisKeyword* result = stack->alloc<ThisKeyword>();
        result->objectType = objectStack[objectStack.size() - 1];
        return result;
    }

    return nullptr;
}

bool Parser::check(std::string inString){
    if(given.size() == iter){
        return false;
    }
    
    if(given[iter].getName() == inString){
        iter++;
        return true;
    }
    return false;
}

bool Parser::checkAND(std::initializer_list<std::string> input){
    std::vector<std::string> theList = input;
    bool result = true;

    for(size_t i = 0; i < theList.size(); i++){
        result = result & check(theList[i]);
    }

    return result;
}

bool Parser::checkType(FloridaType input){
    if(iter >= given.size()){
        return false;
    }
    if(given[iter].type == input){
        iter++;
        return true;
    }

    return false;
}

bool Parser::check(std::initializer_list<std::string> input){
    if(given.size() == iter){
        return false;
    }
    std::vector args = input;
    for(size_t i = 0; i < args.size(); i++){
        if(given[iter].name == args[i]){
            iter++;
            return true;
        }
    }

    return false;
}

inline FloridaType adjustedType(FloridaType input){
    switch(input){
        case FloridaType::ufixed1:
            return FloridaType::ufixed4;
        case FloridaType::ufixed2:
            return FloridaType::ufixed4;
        case FloridaType::fixed1:
            return FloridaType::fixed4;
        case FloridaType::fixed2:
            return FloridaType::fixed4;
        default:
            return input;
    }
}

//This function will determine the return type of math operations.
inline FloridaType returnType(FloridaType left, FloridaType right){
    left = adjustedType(left);
    right = adjustedType(right);

    if(left > right){
        return left;
    } else {
        return right;
    }
}

std::vector<Function*> Parser::findFunctions(){
    std::vector<Function*> result = std::vector<Function*>();
    Scope* currentScope = stack->currentScope;
    Function* currentFunction = nullptr;
    //Check to see if there are any tokens to consume.
    if(iter >= given.size()){
        return result;
    }

    //Find all functions whose name match the token.
    std::string name = std::string(given[iter].name);
    //This is a while loop.
    while(currentScope != nullptr){
        currentFunction = currentScope->functions;
        //If the name matches, it goes into the vector.
        while(currentFunction != nullptr){
            if(currentFunction->name == name){
                result.push_back(currentFunction);
            }
            currentFunction = currentFunction->next;
        }
        currentScope = currentScope->parent;
    }

    if(result.size() > 0){
        iter++;
    }

    return result;

}



//Error related methods.
Error* Parser::MissingSubexpression(){
    Error* result = stack->alloc<Error>();

    result->type = FloridaType::TError;
    result->errorType = PError::PMissingSubexpression;
    result->row = given[iter - 1].row;
    result->column = given[iter - 1].column;
    result->placeHolder = "???";

    unboundErrors.push_back(result);
    errorStack.push_back(result);
    return result;
}

Error* Parser::MissingLParentheses(){
    Error* result = stack->alloc<Error>();

    result->type = FloridaType::TError;
    result->errorType = PError::PMissingLParentheses;
    result->row = given[iter - 1].row;
    result->column = given[iter - 1].column;
    result->placeHolder = "\"(\"";

    unboundErrors.push_back(result);
    errorStack.push_back(result);
    return result;
}

Error* Parser::MissingRParentheses(){
    Error* result = stack->alloc<Error>();

    result->type = FloridaType::TError;
    result->errorType = PError::PMissingRParentheses;
    result->row = given[iter - 1].row;
    result->column = given[iter - 1].column;
    result->placeHolder = "\")\"";

    unboundErrors.push_back(result);
    errorStack.push_back(result);
    return result;
}

Error* Parser::MissingLCurlyBrace(){
    Error* result = stack->alloc<Error>();

    result->type = FloridaType::TError;
    result->errorType = PError::PMissingLCurlyBrace;
    result->row = given[iter - 1].row;
    result->column = given[iter - 1].column;
    result->placeHolder = "\"{\"";

    unboundErrors.push_back(result);
    errorStack.push_back(result);
    return result;
}

Error* Parser::MissingRCurlyBrace(){
    Error* result = stack->alloc<Error>();

    result->type = FloridaType::TError;
    result->errorType = PError::PMissingRCurlyBrace;
    result->row = given[iter - 1].row;
    result->column = given[iter - 1].column;
    result->placeHolder = "\")\"";

    unboundErrors.push_back(result);
    errorStack.push_back(result);
    return result;
}

Error* Parser::MissingLBracket(){
    Error* result = stack->alloc<Error>();

    result->type = FloridaType::TError;
    result->errorType = PError::PMissingLBracket;
    result->row = given[iter - 1].row;
    result->column = given[iter - 1].column;
    result->placeHolder = "\"[\"";

    unboundErrors.push_back(result);
    errorStack.push_back(result);
    return result;
}

Error* Parser::MissingRBracket(){
    Error* result = stack->alloc<Error>();

    result->type = FloridaType::TError;
    result->errorType = PError::PMissingLBracket;
    result->row = given[iter - 1].row;
    result->column = given[iter - 1].column;
    result->placeHolder = "\"]\"";

    unboundErrors.push_back(result);
    errorStack.push_back(result);
    return result;
}

Error* Parser::MissingSemicolon(){
    Error* result = stack->alloc<Error>();

    result->type = FloridaType::TError;
    result->errorType = PError::PMissingSemicolon;
    result->row = given[iter - 1].row;
    result->column = given[iter - 1].column;
    result->placeHolder = "\";\"";

    unboundErrors.push_back(result);
    errorStack.push_back(result);
    return result;
}

Error* Parser::MissingBar(){
    Error* result = stack->alloc<Error>();

    result->type = FloridaType::TError;
    result->errorType = PError::PMissingBar;
    result->row = given[iter - 1].row;
    result->column = given[iter - 1].column;
    result->placeHolder = "\"|\"";

    unboundErrors.push_back(result);
    errorStack.push_back(result);
    return result;
}



//Mathy stuff
UNode Parser::add(){
    UNode left;
    UNode result;

    result = subtract();
    if(result.joker.node == nullptr){
        return result;
    }

    //Continually check for any additions.
    while(check("+")){
        left = result;

        result = stack->alloc<Addition>();
        result.joker.addition->left = left;

        result.joker.addition->right = subtract();
        if(result.joker.addition->right == nullptr){
            result.joker.addition->right = MissingSubexpression();
            return result;
        }

        result.joker.addition->type = returnType(result.joker.addition->left.type, result.joker.addition->right.type);
    }

    return result;
}

UNode Parser::subtract(){
    UNode left;
    UNode result;

    result = multiply();
    if(result.joker.node == nullptr){
        return result;
    }

    //Continually check for any subtractions.
    while(check("-")){
        left = result;

        result = stack->alloc<Subtraction>();
        result.joker.subtraction->left = left;

        result.joker.subtraction->right = multiply();
        if(result.joker.subtraction->right == nullptr){
            result.joker.subtraction->right = MissingSubexpression();
            return result;
        }

        result.joker.subtraction->type = returnType(result.joker.subtraction->left.type, result.joker.subtraction->right.type);
    }

    return result;
}

UNode Parser::multiply(){
    UNode left;
    UNode result;

    result = divide();
    if(result.joker.node == nullptr){
        return result;
    }

    //Continually check for any multiplications.
    while(check("*")){
        left = result;

        result = stack->alloc<Multiplication>();
        result.joker.multiplication->left = left;

        result.joker.multiplication->right = divide();
        if(result.joker.multiplication->right == nullptr){
            result.joker.multiplication->right = MissingSubexpression();
            return result;
        }

        result.joker.multiplication->type = returnType(result.joker.multiplication->left.type, result.joker.multiplication->right.type);
    }

    return result;
}

UNode Parser::divide(){
    UNode left;
    UNode result;

    result = divideSubexpression();
    if(result.joker.node == nullptr){
        return result;  
    }

    //Continually check for any quotients.
    while(check("/")){
        left = result;

        result = stack->alloc<Division>();
        result.joker.division->left = left;

        result.joker.division->right = divideSubexpression();
        if(result.joker.division->right == nullptr){
            result.joker.division->right = MissingSubexpression();
            return result;
        }

        result.joker.division->type = returnType(result.joker.division->left.type, result.joker.division->right.type);
    }

    return result;
}

UNode Parser::divideSubexpression(){
    UNode result;

    result = negative();
    if(result != nullptr){
        return result;
    }

    result = exponent();
    if(result != nullptr){
        return result;
    }

    return result;
}

Negative* Parser::negative(){
    if(check("-")){
        Negative* result = stack->alloc<Negative>();
        result->right = exponent();

        return result;
    }

    return nullptr;
}

UNode Parser::exponent(){
    UNode result;
    UNode left;

    left = exponentLeftSubexpression();
    if(left == nullptr){
        return result;
    }

    if(!check("^")){
        return left;
    }

    result = stack->alloc<Exponent>();
    result.joker.exponent->left = left;

    result.joker.exponent->right = exponentRightSubexpression();
    if(result.joker.exponent->right == nullptr){
        result.joker.exponent->right = MissingSubexpression();
    }

    return result;

}

UNode Parser::exponentLeftSubexpression(){
    UNode result;

    result = parentheses();
    if(result != nullptr){
        return result;
    }

    result = chainAccess();
    if(result != nullptr){
        return result;
    }

    result = literal();
    if(result != nullptr){
        return result;
    }

    return result;
}

UNode Parser::exponentRightSubexpression(){
    UNode result;

    result = negative();
    if(result != nullptr){
        return result;
    }

    result = exponent();
    if(result != nullptr){
        return result;
    }

    return result;
}

Literal* Parser::literal(){
    Literal* result = nullptr;

    //Check for numbers.
    if(checkType(FloridaType::ufixed8)){
        result = stack->alloc<Literal>();
        result->value.ufixed8 = std::stoull(given[iter - 1].getName());
        result->type = FloridaType::ufixed8;

        return result;
    }
    if(checkType(FloridaType::ufixed4)){
        result = stack->alloc<Literal>();
        result->value.ufixed4[0] = std::stoul(given[iter - 1].getName());
        result->type = FloridaType::ufixed4;

        return result;
    }
    if(checkType(FloridaType::ufixed2)){
        result = stack->alloc<Literal>();
        result->value.ufixed2[0] = std::stoul(given[iter - 1].getName());
        result->type = FloridaType::ufixed2;

        return result;
    }
    if(checkType(FloridaType::ufixed1)){
        result = stack->alloc<Literal>();
        result->value.ufixed1[0] = std::stoul(given[iter - 1].getName());
        result->type = FloridaType::ufixed1;

        return result;
    }
    if(checkType(FloridaType::fixed8)){
        result = stack->alloc<Literal>();
        result->value.fixed8 = std::stoll(given[iter - 1].getName());
        result->type = FloridaType::fixed8;

        return result;
    }
    if(checkType(FloridaType::fixed4)){
        result = stack->alloc<Literal>();
        result->value.fixed4[0] = std::stol(given[iter - 1].getName());
        result->type = FloridaType::fixed4;

       return result;
    }
    if(checkType(FloridaType::fixed2)){
        result = stack->alloc<Literal>();
        result->value.fixed2[0] = std::stol(given[iter - 1].getName());
        result->type = FloridaType::fixed2;

        return result;
    }
    if(checkType(FloridaType::fixed1)){
        result = stack->alloc<Literal>();
        result->value.fixed1[0] = std::stol(given[iter - 1].getName());
        result->type = FloridaType::fixed1;

        return result;
    }
    if(checkType(FloridaType::float8)){
        result = stack->alloc<Literal>();
        result->value.float8 = std::stod(given[iter - 1].getName());
        result->type = FloridaType::float8;

        return result;
    }
    if(checkType(FloridaType::float4)){
        result = stack->alloc<Literal>();
        result->value.float4[0] = std::stof(given[iter - 1].getName());
        result->type = FloridaType::float4;

        return result;
    }


    
    //Check for booleans.
    if(checkType(FloridaType::Bool)){
        result = stack->alloc<Literal>();
        if(given[iter - 1].getName() == "true"){
            result->value.boolean[0] = true;
            result->type = FloridaType::Bool;

            return result;
        } else {
            result->value.boolean[0] = false;
            result->type = FloridaType::Bool;
            
            return result;
        }
    }

    return nullptr;
}

AbsoluteValue* Parser::absoluteValue(){
    if(check("|")){
        AbsoluteValue* result;
        UNode subexpression;

        subexpression = returnableExpressions();
        //This is to catch the second bar because |x| looks like
        //the absolute value of x next to another starting absolute value.
        if(subexpression == nullptr){
            iter--;
            return nullptr;
        }
        result = stack->alloc<AbsoluteValue>();
        result->subexpression = subexpression;

        if(!check("|")){
            result->MissingRB = MissingBar();
        }

        return result;
    } 
    return nullptr;
}

Parentheses* Parser::parentheses(){
    Parentheses* result = nullptr;
    if(check("(")){
        result = stack->alloc<Parentheses>();

        result->subexpression = OR();

        if(result->subexpression == nullptr){
            result->subexpression = MissingSubexpression();
        }

        if(check(")")){
            return result;
        } else {
            result->MissingRP = MissingRParentheses();
            return result;
        }
    }

    return nullptr;
}

Parentheses* Parser::parenthesesArguments(){
    Parentheses* result = nullptr;
    if(check("(")){
        result = stack->alloc<Parentheses>();

        result->subexpression = arguments(false);

        if(result->subexpression == nullptr){
            result->subexpression = MissingSubexpression();
        }

        if(check(")")){
            return result;
        } else {
            result->MissingRP = MissingRParentheses();
            return result;
        }
    }

    return nullptr;
}

Brackets* Parser::brackets(){
    Brackets* result = nullptr;
    if(check("[")){
        result = stack->alloc<Brackets>();
        result->subexpression = OR();

        if(!check("]")){
            result->MissingRB = MissingRBracket();
        }

        return result;
    }

    return nullptr;
}

Brackets* Parser::bracketsArguments(){
    Brackets* result = nullptr;
    if(check("[")){
        result = stack->alloc<Brackets>();
        result->subexpression = arguments(false);

        if(!check("]")){
            result->MissingRB = MissingRBracket();
        }

        return result;
    }

    return nullptr;
}



//Helper function for comparisons.
UNode Parser::compare(){
    UNode left;
    UNode right;
    UNode result;
    std::string name = "";

    left = add();
    if(left == nullptr){
        return result;
    }
    
    int64_t namePlacement = iter;
    if(!check({"==", "!=", ">", ">=", "<", "<="})){
        return left;
    }

    right = add();
    if(right == nullptr){
        right = MissingSubexpression();
    }

    if(std::string(given[namePlacement].name) == "=="){
        result = stack->alloc<Equal>();
        result.joker.equal->left = left;
        result.joker.equal->right = right;

        return result;
    }

    if(std::string(given[namePlacement].name) == "!="){
        result = stack->alloc<NotEqual>();
        result.joker.notEqual->left = left;
        result.joker.notEqual->right = right;

        return result;
    }

    if(std::string(given[namePlacement].name) == ">"){
        result = stack->alloc<GreaterThan>();
        result.joker.greaterThan->left = left;
        result.joker.greaterThan->right = right;

        return result;
    }

    if(std::string(given[namePlacement].name) == ">="){
        result = stack->alloc<GreaterThanOr>();
        result.joker.greaterThanOr->left = left;
        result.joker.greaterThanOr->right = right;

        return result;
    }

    if(std::string(given[namePlacement].name) == "<"){
        result = stack->alloc<LessThan>();
        result.joker.lessThan->left = left;
        result.joker.lessThan->right = right;

        return result;
    }

    if(std::string(given[namePlacement].name) == "<="){
        result = stack->alloc<LessThanOr>();
        result.joker.lessThanOr->left = left;
        result.joker.lessThanOr->right = right;

        return result;
    }

    return result;
}



UNode Parser::OR(){
    UNode left;
    UNode right;
    UNode result;

    left = AND();
    if(left == nullptr){
        return result;
    }

    if(!check("OR")){
        return left;
    }
    result = stack->alloc<Or>();

    result.joker.orClass->left = left;
    right = OR();
    if(right == nullptr){
        result.joker.orClass->right = MissingSubexpression();
    } else {
        result.joker.orClass->right = right;
    }

    return result;

}

UNode Parser::AND(){
    UNode left;
    UNode right;
    UNode result;

    left = compare();
    if(left == nullptr){
        return result;
    }

    if(!check("AND")){
        return left;
    }
    result = stack->alloc<And>();

    right = AND();
    if(right == nullptr){
        result.joker.andClass->right = MissingSubexpression();
    } else {
        result.joker.andClass->right = right;
    }

    return result;
}

void Parser::addScope(Scope* input){
    Scope* currentScope = stack->allScopes;
    if(stack->allScopes == nullptr){
        stack->allScopes = input;
        return;
    }

    while(currentScope->allScopes != nullptr){
        currentScope = currentScope->allScopes;
    }

    currentScope->allScopes = input;
}



//Scopes
Scope* Parser::scope(){
    //Create a new scope for the object.
    Scope* newScope = stack->alloc<Scope>();

    //Set the scope value for use later in the VM.
    newScope->whichScope = scopeCount;
    //Increment the scope counter in the parser.
    scopeCount++;

    //Assign the current scope as the parent of the new scope.
    newScope->parent = stack->currentScope;
    //Assign the newest scope to be the current scope.
    stack->currentScope = newScope;
    //If there is no other scope, then make it the global scope.
    if(stack->globalScope == nullptr){
        stack->globalScope = stack->currentScope;
    }

    //Get the body of code and attach it to the scope.
    newScope->body = body();
    //Return to the outerscope.
    stack->currentScope = stack->currentScope->parent;
    //Make sure to assign each variable an appropriate size.
    newScope->byteAssign();
    //Add it to all scopes.
    addScope(newScope);

    return newScope;
}

Body* Parser::body(){
    UNode temp;
    Body* result = nullptr;
    size_t bodyStackStart = unboundErrors.size();

    //Look out for anything familiar such as assignments or if statements.
    temp = commonExpressions();
    if(temp == nullptr){
        return nullptr;
    }

    //Reaching this means that there is a body of code.
    result = stack->alloc<Body>();
    size_t bodyStackEnd = unboundErrors.size();
    result->current = temp;

    //All the errors that need a body but don't have one will now get one.
    for(size_t i = bodyStackStart; i < unboundErrors.size(); i++){
        unboundErrors[i]->body = result;
    }

    //Remove the errors generated during this body call.
    for(size_t i = 0; i < bodyStackEnd - bodyStackStart; i++){
        unboundErrors.pop_back();
    }
    
    //Recursively call to check for another body of code.
    result->next = body();

    return result;
}

//Convenient method
UNode Parser::commonExpressions(){
    UNode result;

    result = call(stack->currentScope);
    if(result.joker.node != nullptr){
        return result;
    }

    result = Return();
    if(result.joker.node != nullptr){
        return result;
    }

    result = function();
    if(result.joker.node != nullptr){
        return result;
    }

    result = object();
    if(result.joker.node != nullptr){
        return result;
    }

    result = assignment();
    if(result.joker.node != nullptr){
        if(result.joker.node->nodeType == NodeType::NTAssignment){
            if(!check(";")){
                MissingSemicolon();
            }
        }
        return result;
    }

    result = initialize();
    if(result.joker.node != nullptr){
        if(result.joker.node->nodeType == NodeType::NTInitialize){
            if(!check(";")){
                MissingSemicolon();
            }
        }
        return result;
    }

    result = IF();
    if(result.joker.node != nullptr){
        return result;
    }

    result = OR();
    if(result.joker.node != nullptr){
        if(!check(";")){
            MissingSemicolon();
        }
        return result;
    }

    result = FOR();
    if(result.joker.node != nullptr){
        return result;
    }
    
    result = WHILE();
    if(result.joker.node != nullptr){
        return result;
    }

    //Reaching this is not problematic.
    return result;
}

//Convenient method
UNode Parser::commonStatements(){
    UNode result;

    //Check for assignments.
    result = assignment();
    if(result.joker.node != nullptr){
        return result;
    }

    //Check for comparison statements.
    result = OR();
    if(result.joker.node != nullptr){
        return result;
    }

    //Reaching this is problematic.
    return result;

}

//if statement
IfClass* Parser::IF(){
    UNode condition;
    IfClass* result = nullptr;

    //Check to see if the syntax matches properly.
    if(check("if")){
        result = stack->alloc<IfClass>();
        uint64_t ifPosition = iter - 1;

        //Check for a left parentheses.
        if(!check("(")){
            result->MissingLP = MissingLParentheses();
        }
        
        //Get the condition of the if statement.
        condition = OR();
        if(condition == nullptr){
            result->condition = MissingSubexpression();
        }
        result->condition = condition;

        //Check for a right parentheses.
        if(!check(")")){
            result->MissingRP = MissingRParentheses();
        }
        //Check for a left curly brace.
        if(!check("{")){
            result->MissingIfLCB = MissingLCurlyBrace();
        }

        //Check for the if body.
        result->ifBody = scope();
        result->ifBody->name = given[ifPosition].name;

        //Check for a right curly brace.
        if(!check("}")){
            result->MissingIfRCB = MissingRCurlyBrace();
        }

        //Check for an else body.
        if(!check("else")){
            return result;
        }
        uint64_t elsePosition = iter - 1;

        if(!check("{")){
            result->MissingElseLCB = MissingLCurlyBrace();
        }

        //Check for the else body.
        result->elseBody = scope();
        result->elseBody->name = given[elsePosition].name;

        if(!check("}")){
           result->MissingElseRCB = MissingRCurlyBrace();
        }

        return result;

    }

    return nullptr;

}

//for loop
ForLoop* Parser::FOR(){
    if(check("for")){
        //If the body is a nullptr, then the user provided no code.
        Scope* thisScope = stack->alloc<Scope>();
        addScope(thisScope);
        ForLoop* result = stack->alloc<ForLoop>();
        result->body = thisScope;
        thisScope->name = given[iter - 2].name;

        //Assign the scopes its unique scope value.
        thisScope->whichScope = scopeCount;
        //Increment the scope counter.
        scopeCount++;

        //Check for a parentheses.
        if(!check("(")){
            MissingLParentheses();
        }

        //Make the current scope the new one.
        thisScope->parent = stack->currentScope;
        stack->currentScope = thisScope;

        //Get an assignment, if any.
        result->assign = initialize();
        if(!check(";")){
            MissingSemicolon();
        }

        //Check for a condition, if any.
        result->condition = compare();
        if(!check(";")){
            MissingSemicolon();
        }

        //Grab the incrementer, if any.
        result->incrementer = assignment();
        if(!check(")")){
            MissingRParentheses();
        }

        //Build the body of code for the loop.
        if(!check("{")){
            MissingLCurlyBrace();
        }
        result->body->body = body();

        //Check for the last brace to end the for loop.
        if(!check("}")){
            MissingRCurlyBrace();
        }

        //Return to the outer scope.
        stack->currentScope = stack->currentScope->parent;

        //Assign each variable a placement in the pack.
        result->body->byteAssign();

        return result;

    }

    return nullptr;
    
}

//while loop
WhileLoop* Parser::WHILE(){
    if(check("while")){
        int64_t namePlacement = iter - 1;
        WhileLoop* result = stack->alloc<WhileLoop>();

        if(!check("(")){
            MissingLParentheses();
        }

        //If this is a nullptr, then it will run perpetually.
        result->condition = OR();
        if(!check(")")){
            MissingLParentheses();
        }

        if(!check("{")){
            MissingLCurlyBrace();
        }

        result->body = scope();
        if(result->body == nullptr){
            //Error, I'm not sure how to handle it.
        }

        if(!check("}")){
            MissingRCurlyBrace();
        }
        
        result->body->name = given[namePlacement].name;

        //Assign each variable a placement in the pack.
        result->body->byteAssign();

        return result;
    }

    return nullptr;
}



//Chain of access
UNode Parser::chainAccess(){
    UNode left;
    UNode right;
    UNode result;

    left = variableVariant(stack->currentScope);
    if(left == nullptr){
        return left;
    }

    //Check for any sort of member access.
    right = memberAccess(stack->currentScope);

    return left;
}

//Variable stuff
Variable* Parser::variable(Scope* input){
    Variable* result = nullptr;

    result = checkForThis(input);
    if(result != nullptr){
        return result;
    }

    result = findVariable(input);
    if(result != nullptr){
        return result;
    }

    //This isn't an error, just that a variable wasn't found.
    return nullptr;
}

//TO DO
UNode Parser::variableVariant(Scope* input){
    Variable* left;
    UNode right;

    //Check for a variable.
    left = findVariable(stack->currentScope);
    if(left == nullptr){
        return right;
    }

    //Check for v(...)
    right = functionArguments();
    if(right != nullptr){
        right.joker.functionCall->name = left;
        return right;
    }

    //Check for v[...]
    right = bracketsArguments();
    if(right != nullptr){
        right.joker.index->name = left;
    }

    right = left;
    return right;
}

MemberVariable* Parser::memberVariable(Scope* input){
    MemberVariable* result = nullptr;
    Variable* theVariable = findVariable(input);
    if(theVariable == nullptr){
        return nullptr;
    }

    //Just copy all of the traits, except for next.
    //next is not needed.
    result = stack->alloc<MemberVariable>();
    result->thisToken = theVariable->thisToken;
    result->owner = theVariable->owner;
    result->stackBytePosition = theVariable->stackBytePosition;
    result->value = theVariable->value;
    result->objectType = theVariable->objectType;

    return result;
}

UNode Parser::memberVariableVariant(Scope* input){
    UNode result;

    result = 
}



Node* Parser::initialize(){
    if(!hasTokens(3)){
        return nullptr;
    }

    //int64_t adverbs = descriptor();
    
    //Check to see if this matches a valid initialization.
    bool bool1 = (given[iter].getType() == FloridaType::Adjective) or stack->currentScope->hasObject(given[iter].name);
    std::string_view typeName = given[iter].name;
    FloridaType theType = typeReturn(given[iter].getName());
    bool bool2 = given[iter + 1].getType() == FloridaType::Identifier;
    Token theToken = given[iter + 1];
    theToken.type = theType;
    bool bool3 = given[iter + 2].getName() == "=";

    //Check for a plain initialization.
    if(bool1 & bool2){
        iter++;
        iter++;
        //This will be stack allocated in scope().
        Variable* newVariable = stack->alloc<Variable>();
        Initialize* result = stack->alloc<Initialize>();
        newVariable->thisToken = theToken;
        newVariable->owner = stack->currentScope;
        newVariable->type = theType;
        
        //The expected stack size will be larger because of the new variable.
        result->thisVariable = newVariable;
        //Add the variable to `allInitializations` and `sortedInitalizations`.
        stack->currentScope->push(result);

        //Check if it is a user defined object. If so, assign its object type.
        if(theType == FloridaType::Null){
            result->thisVariable->objectType = stack->currentScope->getObject(typeName);
        }

        //If there's an assignment operator, then there should be a statement that follows.
        if(bool3){
            
            iter++;
            result->code = commonStatements();
            if(result->code == nullptr){
                result->code = MissingSubexpression();
            }
        }

        return result;
    }

    //This isn't an error, just that an initialization wasn't found.
    return nullptr;
}

//TO FIX
UNode Parser::assignment(){
    UNode left = OR();
    UNode right;
    UNode result;
    if(left.joker.node == nullptr){
        return left;
    }

    //TO FIX: Need to check the type of left and
    //make sure it makes sense.
    
    if(check("=")){
        result = stack->alloc<Assignment>();
        result.joker.assignment->left = left.joker.node;
        right = OR();

        if(right.joker.node == nullptr){
            result.joker.assignment->right = MissingSubexpression();
        } else {
            result.joker.assignment->right = right;
        }

        return result;
    }

    //This could be an object that has a method applied to it.
    //"Object.method();" as an exmaple.
    return left;
}

ObjectClass* Parser::object(){
    if(!hasTokens(3)){
        return nullptr;
    }

    bool bool1 = given[iter].getName() == "object";
    std::string_view name = given[iter + 1].name;
    bool bool2 = given[iter + 2].getName() == "{";

    if(bool1 & bool2){
        iter++;
        iter++;
        iter++;
        ObjectClass* result = stack->alloc<ObjectClass>();
        result->type = FloridaType::Object;
        result->name = name;
        result->code = scope();
        result->code->associatedClass = result;

        if(!check("}")){
            //TO DO, debugging.
        }
        stack->currentScope->push(result);

        Initialize* currentInitialize = result->code->allInitializations;
        //Use this to determine the size of the object in memory.
        if(currentInitialize != nullptr){
            //The tail end of `memoryOrder` will have the variable
            //with the highest `stackBytePosition`. If I addOffset its
            //stackBytePosition to its size in memory, then I know
            //how large this object will be.
            while(currentInitialize->memoryOrder != nullptr){
                currentInitialize = currentInitialize->memoryOrder;
            }

            //Determine the size of the object allocation.
            if(currentInitialize->thisVariable->objectType == nullptr){
                result->memorySize = currentInitialize->thisVariable->stackBytePosition + allocationSize(currentInitialize->thisVariable->type);
            } else {
                result->memorySize = currentInitialize->thisVariable->stackBytePosition + currentInitialize->thisVariable->objectType->memorySize;
            }
        }
        return result;
    }

    return nullptr;

}

UNode Parser::memberAccess(Scope* input){
    Scope* leftScope = nullptr;
    UNode right;
    UNode result;

    //If the input is a nullptr
    //then we assume to start at the local scope.
    //otherwise the variable is in the given scope.

    //Check for an existing variable, member variable,
    //or a function that returns a variable reference.
    //left = getReference(input);

    if(check(".")){
        result = stack->alloc<MemberAccess>();

        right = memberVariable(leftScope);
        if(right != nullptr){
            result.joker.memberAccess->right = right;

            return result;
        }

        right = call(leftScope);
        if(right != nullptr){
            result.joker.memberAccess->right = right;

            return result;
        }

        //TO UPDATE: Include arrays and such
        return result;
    }   

    if(check("->")){
        result = stack->alloc<Dereference>();

        right = memberAccess(leftScope);
        if(right == nullptr){
            result.joker.memberAccess->right = MissingSubexpression();
        }

        return result;
    }

    //This is not an error, the chain is complete.
    return result;
}



//int64_t descriptor(){
//}

//Function stuff
//TO FIX
Function* Parser::function(){
    if(!hasTokens(3)){
        return nullptr;
    }
    //Check if the function has a non-void return statement.
    bool returnable = given[iter].getName() != "void";
    FloridaType returnType = typeReturn(given[iter].getName());
    bool bool1 = (given[iter].getType() == FloridaType::Adjective) or stack->currentScope->hasObject(given[iter].name);
    //Grab the function's name as a string_view.
    std::string_view name = given[iter + 1].name;
    bool bool2 = given[iter + 1].getType() == FloridaType::Identifier;

    if(bool1 & bool2 & (given[iter + 2].name == "(")){
        Function* result = stack->alloc<Function>();
        result->previous = stack->currentFunction;  
        stack->currentFunction = result;
        result->returnable = returnable;
        result->name = name;

        //Include the function for use in the original scope.
        result->next = stack->currentScope->functions;
        stack->currentScope->functions = result;

        //Include the function in the allFunctions chain for the VM.
        result->allFunctions = stack->allFunctions;
        stack->allFunctions = result;

        result->type = returnType;
        Scope* newScope = stack->alloc<Scope>();
        addScope(newScope);
        newScope->associatedFunction = result;
        newScope->name = name;
        
        //Assign the scope its own unqiue value.
        newScope->whichScope = scopeCount;
        //Increment the scope counter.
        scopeCount++;

        //Adjust the current scope to be that of the function.
        newScope->parent = stack->currentScope;
        result->code = newScope;
        stack->currentScope = newScope;
        iter++;
        iter++;
        iter++;

        //Get all argument initializations, if any.
        result->allArguments = initializeArguments();
        if(!check(")")){
            MissingRParentheses();
        }

        if(!check("{")){
            MissingLCurlyBrace();
        }

        //It doesn't matter if this is a nullptr or not.
        result->code->body = body();

        if(!check("}")){
            MissingRCurlyBrace();
        }

        //Return the relevant function scope to the previous function.
        stack->currentFunction = stack->currentFunction->previous;
        //Return the scope to the previous scope.
        stack->currentScope = newScope->parent;

        //Assign each variable a placement in the pack.
        result->code->byteAssign();

        return result;
    }

    return nullptr;

}

Arguments* Parser::initializeArguments(){
    Arguments* result = nullptr;
    Node* subresult = nullptr;

    subresult = initialize();
    if(subresult != nullptr){
        result = stack->alloc<Arguments>();
        result->current = subresult;
        if(check(",")){
            result->next = initializeArguments();
        }

        return result;
    }

    return nullptr;
}

Arguments* Parser::arguments(bool hasComma){
    UNode code;
    Arguments* result = nullptr;
    Arguments* next = nullptr;

    //Check for any sort  of subexpression.
    code = returnableExpressions();
    //If there is no code, then there is no argument.
    if(hasComma){
        result = stack->alloc<Arguments>();
        //If there was a comma before, then it *requires* an argument.
        if(code == nullptr){
            result->current = MissingSubexpression();
        } else {
            result->current = code;
        }
    } else {
        if(code == nullptr){
            return nullptr;
        } else {
            result = stack->alloc<Arguments>();
            result->current = code;
        }
    }

    //If there is a comma, then there is another argument.
    if(check(",")){
        result->next = arguments(true);
    }

    return result;
}

FunctionCall* Parser::functionArguments(){
    FunctionCall* result = nullptr;

    if(check("(")){
        result = stack->alloc<FunctionCall>();
        //This may be 0 or more arguments.
        result->arguments = parenthesesArguments();

        if(!check(")")){
            result->MissingRP = MissingRParentheses();
        }

        return result;
    }

    return nullptr;
}

Index* Parser::index(){
    Index* result = nullptr;
    if(check("[")){
        result = stack->alloc<Index>();
        //This may be 0 or more arguments.
        result->arguments = bracketsArguments();

        if(!check("]")){
            result->MissingRB = MissingRBracket();
        }

        return result;
    }
}

UNode Parser::returnableExpressions(){
    UNode result;

    result = call(stack->currentScope);
    if(result != nullptr){
        return result;
    }

    result = assignment();
    if(result != nullptr){
        if(!check(";")){
            MissingSubexpression();
        }
        return result;
    }

    result = OR();
    if(result != nullptr){
        return result;
    }

    //Reaching this IS a problem.
    return result;
}

ReturnClass* Parser::Return(){
    //Check for the string and then the statement that follows.
    if(check("return")){
        UNode statement = commonStatements();
        ReturnClass* result = stack->alloc<ReturnClass>();
        result->statement = statement;
        int64_t returnCount = 1;

        //currentScope will always be a deeper scope or the same scope as currFunct.
        Scope* currentScope = stack->currentScope;
        Scope* thisScope = stack->currentFunction->code;

        //The current function scope will always be in an outer scope if not the current one.
        while(currentScope != thisScope){
            returnCount++;
            currentScope = currentScope->parent;
        }

        //This is how many scopes to escape upon returning from the function.
        result->returnCount = returnCount;

        if(!check(";")){
            MissingSemicolon();
        }

        //Check if the return type differs from what is on the return line.
        if(statement.joker.node->type != stack->currentFunction->type){
            TypecastClass* thing = stack->alloc<TypecastClass>();
            thing->type = stack->currentFunction->type;
            thing->body = statement;
            result->statement = thing;
        }

        return result;
    }
    //The ~~cake~~ return is a lie.
    return nullptr;

}
