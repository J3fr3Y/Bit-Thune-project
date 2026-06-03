#ifndef __SCRIPT.h__
#define SCRIPT.H

extern enum EscriptOpCodes;
extern enum EscriptDataTypes;
typedef struct scriptData_struc ScriptData;
typedef struct scriptStackElement_struct ScriptStackElement;
typedef struct scriptStack_struct ScriptStack;

ScriptStack* fScriptStackCreate();

void fLockUTXO(UTXO* utxo);
void fUnlockUTXO(UTXO* utxo);

#endif