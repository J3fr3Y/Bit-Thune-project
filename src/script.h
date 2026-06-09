#ifndef __SCRIPT__
#define __SCRIPT__


// enum EscriptOpCodes;
// enum EscriptDataTypes;
typedef struct scriptData_struc ScriptData;
typedef struct scriptStackElement_struct ScriptStackElement;
typedef struct scriptStack_struct ScriptStack;

typedef struct s_opList OpList;
OpList* fCreateListOp();
ScriptStack* fScriptStackCreate();
ScriptStackElement* fGetStackTop(ScriptStack* stack);
void fAddOperation(OpList* opList, int code, char* value);
void fDestroyStack(ScriptStack* stack);
void fApplyOperationList(ScriptStack* stack, OpList* opList);
ScriptStackElement* fCopyElementStack(ScriptStackElement* elt);
void fPrintStackState(ScriptStack* stack);
void fDestroyOpList(OpList* opList);
char* fGetValueStack(ScriptStackElement* elt);
int fGetTypeStack(ScriptStackElement* elt);
#endif
