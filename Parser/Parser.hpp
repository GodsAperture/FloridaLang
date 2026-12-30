#ifndef Parser_h__
#define Parser_h__

#include "StackAllocator.hpp"
#include "Node.hpp"
#include <vector>
#include "../Lexer/Token.hpp"
#include <cinttypes>
#include <iostream>
#include <math.h>

class Parser{
public:
//Iterator points to current token

    class Start{
    public:
        void* startNode = nullptr;
        int64_t startIter = 0;

        Start(){
        }

        Start(void* inStart, int64_t inIter){
            startNode = inStart;
            startIter = inIter;
        }

        Start& operator=(Start input){
            startNode = input.startNode;
            startIter = input.startIter;

            return *this;
        }

    };

    //The iterator points to the current token.
    uint64_t iter = 0;
    //The given vector of tokens to be parsed into a program.
    std::vector<Token> given;
    //The vector that contains all errors.
    std::vector<Error*> errorStack = std::vector<Error*>();
    //This will be a stack of errors missing a body.
    std::vector<Error*> unboundErrors = std::vector<Error*>();
    //This will be a stack of the currently active classes.
    std::vector<ObjectClass*> objectStack = std::vector<ObjectClass*>();
    //The StackAllocator keeps my program slightly tidier.
    StackAllocator* stack = nullptr;
    //scopeCount will be used for the VM to keep track of uniqueScopes.
    int64_t scopeCount = 0;

    bool check(std::string inString);
    bool checkAND(std::initializer_list<std::string> input);
    bool checkType(FloridaType input);
    bool check(std::initializer_list<std::string> input);

//Program related functions.

    //Parse the tokens to generate a program.
    void parse();
    //Link the variables and classes together.
    void link();
    //Generate the code.
    void FLVMCodeGen();
    //Print out the tree for debugging purposes.
    std::string ToString();
    //Print out the tree in a different way.
    void CodePrint();

//Variables and related operations

    //Check for a chain of accesses.
    ChainOfAccess* chainOfAccess();
    //Check for a variable.
    Variable* variable();
    //Check for any variants of a variable.
    //Functions, array index, etc.
    //v[...], v(...)
    UNode variableVariant(UNode left);
    //Check for the `This` keyword.
    ThisKeyword* checkForThis();
    //Check for an initialization with or without assignment.
    Node* initialize();
    //Check for an assignment.
    UNode assignment();
    //Check for a class declaration.
    ObjectClass* object();
    //Determine the size of an object.
    uint64_t allocationSize(FloridaType input);
    //Convenient method for getting a member access.
    UNode memberAccess(UNode left);

//Tree related functions.

    Scope* scope();
    //Generate full bodies of some scope.
    Body* body();
    //Helper function for common expresssions.
    //Assignments, functions, objects with methods, etc.
    UNode commonExpressions();
    //Small subexpressions.
    UNode commonStatements();
    bool hasTokens();
    bool hasTokens(int64_t input);

//Mathematical expressions.
//Technically, all mathematical expressions are subexpressions of boolean expressions.
    UNode add();
    UNode subtract();
    UNode multiply();
    UNode divide();
    UNode divideSubexpression();

    Negative* negative();
    //For when it is expected to have (1) but not ().
    Parentheses* parenthesesOR();
    //For when it is possible to have any number of arguments.
    Parentheses* parenthesesArguments();
    //May be repuprosed.
    Brackets* bracketsOR();
    AbsoluteValue* absoluteValue();
    UNode exponent();
    UNode exponentLeftSubexpression();
    UNode exponentRightSubexpression();

    Literal* literal();
    

//Booleans
    //Helper function for comparisons
    UNode compare();
    
    //Boolean algebra
    UNode OR();
    UNode AND();

    //if statement
    IfClass* IF();

    //loops
    ForLoop* FOR();
    WhileLoop* WHILE();

    //Functions and methods.
    //All functions are methods.
    //All methods are functions.
    Function* function();
    Arguments* arguments(bool hasComma);
    FunctionCall* functionArguments();
    Index* indexArguments();
    Brackets* bracketsArguments();
    //Generate a linked list of initializations.
    Arguments* initializeArguments();
    void functionAppend(Function* input);
    void addScope(Scope* input);
    ReturnClass* Return();
    //Generate a vector of all functions of a particular name.
    std::vector<Function*> findFunctions();
    //Given the vector of functions and the arguments,
    //find the best fitting function, if any.
    //The nullptr indicates none may fit.
    Function* findClosestFunction(std::vector<Function*> functions, Arguments* input);

    //Error related methods
    Error* MissingSubexpression();
    Error* MissingLParentheses();
    Error* MissingRParentheses();
    Error* MissingLCurlyBrace();
    Error* MissingRCurlyBrace();
    Error* MissingLBracket();
    Error* MissingRBracket();
    Error* MissingSemicolon();
    Error* MissingBar();

    //Error handler
    void errorReport(){
        if(errorStack.size() != 0){
            std::cout << "Errors have been found. Here is a list of them:\n";
        }
        for(size_t i = 0; i < errorStack.size(); i++){
            std::cout << "[" << i + 1 << "]" << errorStack[i]->ErrorPrint();    
        }
    }

    Parser(std::vector<Token> inTokens, long size){
        stack = new StackAllocator(size);
        //This is the Global scope.
        stack->currentScope = nullptr;
        given = inTokens;
        errorStack = std::vector<Error*>();
    }

    //For the love of God, don't forget this.
    //Delete and free shit you don't need.
    //Stay in good habit of this.
    ~Parser(){
        //Do nothing lmao.
    }

    Start currInfo(){
        Start result;
        result.startIter = iter;
        result.startNode = stack->current;
        return result;
    }

    void reset(Start input){
        stack->current = input.startNode;
        iter = input.startIter;
    }
    
};
#endif