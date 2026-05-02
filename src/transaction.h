#ifndef __TRANSACTION__
#define __TRANSACTION__

#include "Sha256/sha256_utils.h"
#include "user.h"
#include "time.h"
typedef struct s_transaction Transaction;
typedef struct s_listTransaction ListTransaction;
typedef struct s_UTXO UTXO;
typedef struct s_global Global;
typedef struct s_node NodeTx;

//Global
Global* fInitGlobal(Global* g);
long int fGetUTXOUser(User* user);
long int fGetAmountUTXO(UTXO* out);
User* fGetOwnerUTXO(UTXO* out);
Global* fDestroyGlobal(Global* globale);
void fUseGlobal(Global* g);
//List fonctions
ListTransaction* fCreateListTransaction();
Transaction* fCreateTransaction();
int fTransactionU1ToU2(ListTransaction* listTx, User* sender, User* receiver, long int amount);
void fCalculateHashTransaction(Transaction *tx);
BYTE* fListTxToListBYTE(ListTransaction* listTx);
void fAddTransactionToList(ListTransaction* listTx, User* sender, User* receiver, long int amount);
//Getter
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

//Free
void fDestroyTransaction(Transaction* tx);
void fDestroyListTransaction(ListTransaction* listTx);

#endif
