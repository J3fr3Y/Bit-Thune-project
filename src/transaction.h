#ifndef __TRANSACTION__
#define __TRANSACTION__

#include "blockchain.h"

typedef struct s_transaction Transaction;
typedef struct s_listTransaction ListTransaction;
typedef struct s_UTXO UTXO;
typedef struct s_global Global;

//Global
Global* fInitGlobal();
long int fGetUTXOUser(User* user);
long int fGetAmountUTXO(UTXO* out);
User* fGetOwnerUTXO(UTXO* out);
Global* fDestroyGlobal();

//List fonctions
ListTransaction* fCreateListTransaction();
int fTransactionU1ToU2(ListTransaction* listTx, User* sender, User* receiver, long int amount);
void fCalculateHashTransaction(Transaction *tx);
BYTE* fListTxToListBYTE(ListTransaction* listTx);

//Getter
User* fGetSender(Transaction* tx);
Transaction* fGetTxInList(ListTransaction* listTx, int index);
int fGetListSize(ListTransaction* listTx);
int fIsMaximumReach(ListTransaction* listTx);

//Free
void fDestroyTransaction(Transaction** tx);
void fDestroyListTransaction(ListTransaction* listTx);

#endif