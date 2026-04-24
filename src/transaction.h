#ifndef __TRANSACTION__
#define __TRANSACTION__

#include "blockchain.h"

typedef struct s_transaction Transaction;
typedef struct s_listTransaction ListTransaction;
typedef struct s_UTXO UTXO;
typedef struct s_global Global;

Global* fInitGlobal();
long int fGetUTXOUser(User* user);
Global* fDestroyGlobal();

ListTransaction* fCreateListTransaction();
void fTransactionU1ToU2(ListTransaction* listTx, User* sender, User* receiver, long int amount);
void fCalculateHashTransaction(Transaction *tx);

void fDetruireTransaction(Transaction* tx);
void fDestroyListTransaction(ListTransaction* listTx);

#endif