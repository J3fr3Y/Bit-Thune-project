#ifndef __TRANSACTION__
#define __TRANSACTION__

#include "Sha256/sha256_utils.h"
#include "user.h"
#include "time.h"
#include "script.h"
#include <stdbool.h>
typedef struct s_transaction Transaction;
typedef struct s_listTransaction ListTransaction;
typedef struct s_UTXO UTXO;
typedef struct s_global Global;
typedef struct s_node NodeTx;
typedef struct s_bufferTx Buffer;
#define TX 0
#define CHANGE 1
#define DUP 10
#define EQ 11
#define HASH 12
#define VER 13
#define SIG 14
#define PUBKEY 15
#define HPUBKEY 16

//Buffer
Buffer* fCreateBuffer(void);
void fDestroyBuffer(Buffer* buffer);
bool fIsBufferEmpty(Buffer* buffer);
//Global
Global* fInitGlobal(Global* g);
long int fGetUTXOUser(User* user);
long int fGetAmountUTXO(UTXO* out);
User* fGetOwnerUTXO(UTXO* out);
Global* fDestroyGlobal(Global* globale);
void fUseGlobal(Global* g);
Global * fDestroyTempGlobalList(Global * global);
//List fonctions
Transaction* fCreateTransaction(void);
ListTransaction* fCreateListTransaction(Buffer* buffer);
int fTransactionU1ToU2(Buffer* buffer, User* sender, User* receiver, long int amount);
int fRandomTx(Userbase * userbase, Buffer * buffer,int maxAmountRandom);
void fCalculateHashTransaction(Transaction *tx);
char* fListTxToListChar(ListTransaction* listTx);
long int fMoneyMass(void);
Global* fCreateGlobal(void);
Global* fGetUserUTXOList(User* user);
int fGetGlobalSize(Global* global);
//Getter
int fGetNbInput(Transaction* tx);
int fGetNbOutput(Transaction* tx);
UTXO* fGetUTXOInputIndex(Transaction* tx, int index);
UTXO* fGetUTXOOutputIndex(Transaction* tx, int index);
User* fGetOwnerUTXO(UTXO* utxo);
ScriptStack* fGetStackUTXO(UTXO* out);
void fSetStackUTXO(UTXO* utxo, ScriptStack* stack);
Transaction* fGetTxSource(UTXO* utxo);
long int fGetAmountUTXO(UTXO* utxo);
User* fGetSender(Transaction* tx);
Transaction* fGetTxInList(ListTransaction* listTx, int index);
int fGetListSize(ListTransaction* listTx);
int fIsMaximumReach(ListTransaction* listTx);
Transaction* fGetTxInList(ListTransaction* listTx, int index);
long int fGetTxAmount(Transaction* tx);
char* fGetHashTx(Transaction* tx);
int fGetListTransactionSize(const ListTransaction * listTx);
time_t* fGetTxTimestamp(Transaction* tx);
User* fGetTxSender(Transaction* tx);
User* fGetTxReceiver(Transaction* tx);
void fPrintUTXO(UTXO* utxo);
UTXO* fGetUTXOFromSpecificGlobal(Global* global, int index);

//signatures
bool fSignTransaction(Transaction *tx);


//Free
void fDestroyTransaction(Transaction* tx);
void fDestroyListTransaction(ListTransaction* listTx);

//Script

void fLockUTXO(UTXO* utxo);
int fTryUnlockUTXO(UTXO* utxo, char* address);
bool fIsScriptedUTXO(UTXO* utxo);


void fDemoWalletByAddress(char* address, Userbase* userbase);
#endif
