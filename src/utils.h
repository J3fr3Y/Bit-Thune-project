#ifndef __UTILS__
#define __UTILS__
#include "user.h"
#include "transaction.h"


char* fMerkleTree(ListTransaction* listeTx);
User* fPickMiner(Userbase* userbase);
time_t fGetTimeStamp();

#endif
