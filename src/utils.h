#ifndef __UTILS__
#define __UTILS__
#include "user.h"
#include "transaction.h"
#include "blockchain.h"

char* fMerkleTree(ListTransaction* listeTx);
User* fPickMiner(Userbase* userbase);
time_t fGetTimeStamp(void);
bool fHelicopterMoney(Blockchain* blockchain,User * coinbase, Userbase * userbase,long int amount, Buffer* buffer);
#endif
