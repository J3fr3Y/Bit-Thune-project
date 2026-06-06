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
void fAddOperation(OpList* opList, enum EscriptOpCodes code);
void fDestroyStack(ScriptStack* stack);
void fApplyOperationList(ScriptStack* stack, OpList* opList);
ScriptStackElement* fCopyElementList(ScriptStackElement* elt);
void fDestroyOpList(OpList* opList);
#endif
