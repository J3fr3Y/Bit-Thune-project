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
Block* fCreateBlock();
void fDestroyBlockchain(Blockchain* blockchain);
void fPrintHash(BYTE hash[32]);
char* fHashBlock(Block* block);
Blockchain* fCreateBlockchain(int difficulty, int initialreward, Block* genesis);
User* fGetUser(Userbase* userbase, int userId);
char* fGetUsername(User* user);
void fCalculateHashcode(Block* bloc, char hashRes[SHA256_BLOCK_SIZE * 2 + 1]);
Block* fCreateGenesis(User * coinbase, Buffer* buffer);
bool fMinerBloc(Block * bloc, const Blockchain * blockchain);
void fPayU1toU2(User* sender, User* receiver, long int amount);
int fVerifyBlockChain(Blockchain* bc);
bool fMine(Blockchain* blockchain, Userbase* userbase, int amount, Buffer* buffer, User* coinbase);
void fPrintBlocksOfBlockchain(Blockchain* blockchain);
Block* fGetLatestBlock(Blockchain * blockchain);
char* fGetBlockPrevHash(Block* block);
char* fGetBlockMerkleTree(Block* block);
time_t fGetBlockTimestamp(Block* block);
unsigned int fGetBlockNonce(Block* block);
bool fCreateJson(Blockchain* bc);
void fAddToBlockchain(Blockchain* blockchain, Block* block);
unsigned int fGetSizeBlockchain(Blockchain* bc);

#endif
