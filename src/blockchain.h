#ifndef __BLOCKCHAIN__
#define __BLOCKCHAIN__

/* inclusion des dépendances */
#include "Sha256/sha256.h"
#include <stdbool.h>

/* déclarations de constantes symboliques */
//#define MACONSTANTE 1

/* déclaration des types */

typedef struct s_block Block;

typedef struct s_blockchain Blockchain;

typedef struct s_user User;
typedef struct s_userbase Userbase;
typedef struct s_transaction Transaction;
typedef struct s_listTransaction ListTransaction;
typedef struct s_wallet Wallet;

/* déclaration des fonctions */



void fDetruireTransaction(Transaction* tx);
void fPrintHash(BYTE hash[32]);
char* fHashBlock(Block* block);
ListTransaction* fCreateListTransaction();
User * fCreateCoinbase();
char* fMerkleTree(ListTransaction* listeTx);
Blockchain* fCreateBlockchain(int difficulty, int initialreward, Block* genesis);
Userbase* fCreateUserbase(int numberOfUsers, int baseMoney);
void fViewUserbase(Userbase* userbase);
User* fGetUser(Userbase* userbase, int userId);
User* fPickMiner(Userbase* userbase);
void fview_userbase(Userbase* userbase);
void fAddAmountWallet(Wallet* wallet, int amount);
bool fMine(Blockchain* blockchain, User* sender, User* receiver, Userbase* userbase, int amount);
char* fGetUsername(User* user);
Wallet* fCreateWallet(User* user, int amount);
void fCalculateHashTransaction(Transaction *tx);
void fCalculateHashcode(const Block * bloc, char hashRes[SHA256_BLOCK_SIZE * 2 + 1]);
Block* fCreateGenesis(User * coinbase);
int fGetWalletValue(User* user);
void fAddAmountWallet(Wallet *wallet, int amount);
void fRemoveAmountWallet(Wallet* wallet, int amount);
int fget_wallet_value(User* user);
Transaction* fCreateTransaction();
bool fMinerBloc(Block * bloc, const Blockchain * blockchain);
void fPayU1toU2(User* sender, User* receiver, long int amount);
int fVerifyBlockChain(Blockchain* bc);
long int fMoneyMass(Userbase *userbase);
bool fHelicopterMoney(Blockchain* blockchain,User * coinbase, Userbase * userbase,long int amount);
void fPrintBlocksOfBlockchain(Blockchain* blockchain);
bool fCreateJson(Blockchain* bc);
Block* fGetLatestBlock(Blockchain * blockchain);
void fTransactionU1ToU2(ListTransaction* listTx, User* sender, User* receiver, long int amount, Blockchain* blockchain, Userbase* userbase);
#endif
