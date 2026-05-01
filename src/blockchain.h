#ifndef __BLOCKCHAIN__
#define __BLOCKCHAIN__

/* inclusion des dépendances */
#include "Sha256/sha256.h"
#include <stdbool.h>
#include "transaction.h"
#include "user.h"
#include "wallet.h"
#include "time.h"
/* déclaration des types */

typedef struct s_block Block;
typedef struct s_blockchain Blockchain;

/* déclaration des fonctions */
void fDestroyBlockchain(Blockchain* blockchain);
void fPrintHash(BYTE hash[32]);
char* fHashBlock(Block* block);
Blockchain* fCreateBlockchain(int difficulty, int initialreward, Block* genesis);
User* fGetUser(Userbase* userbase, int userId);
bool fMine(Blockchain* blockchain, User* sender, User* receiver, Userbase* userbase, int amount);
char* fGetUsername(User* user);
Wallet* fCreateWallet(User* user, int amount);
void fCalculateHashcode(Block* bloc, char hashRes[SHA256_BLOCK_SIZE * 2 + 1]);
Block* fCreateGenesis(User * coinbase);
bool fMinerBloc(Block * bloc, const Blockchain * blockchain);
void fPayU1toU2(User* sender, User* receiver, long int amount);
int fVerifyBlockChain(Blockchain* bc);
long int fMoneyMass(Userbase *userbase);
bool fHelicopterMoney(Blockchain* blockchain,User * coinbase, Userbase * userbase,long int amount);
void fPrintBlocksOfBlockchain(Blockchain* blockchain);
Block* fGetLatestBlock(Blockchain * blockchain);
char* fGetBlockPrevHash(Block* block);
char* fGetBlockMerkleTree(Block* block);
time_t fGetBlockTimestamp(Block* block);
unsigned int fGetBlockNonce(Block* block);
bool fCreateJson(Blockchain* bc);

#endif
