#ifndef __BLOCKCHAIN__
#define __BLOCKCHAIN__

/* inclusion des dépendances */
#include "Sha256/sha256.h"

/* déclarations de constantes symboliques */
//#define MACONSTANTE 1

/* déclaration des types */
//typedef ... MonType;
typedef struct s_block Block;

typedef struct s_blockchain Blockchain;

typedef struct s_user User;
typedef struct s_userbase Userbase;
typedef struct s_transaction Transaction;

typedef struct s_wallet Wallet;
/* déclaration des fonctions */
//int mapremierefonction(int unparametre, char unautreparametre);


Transaction* fTransactionU1VersU2(User* sender, User* receiver, long int montant);
void fDetruireTransaction(Transaction* tx);

void fPrintHash(BYTE hash[32]);

BYTE* fMerkleTree(Transaction* listeTx);

Blockchain* fcreate_blockchain(int difficulty, int initialreward, Block* genesis);

Block* fcreate_genesis();

Userbase* fcreate_userbase(int numberOfUsers, int baseMoney);

User* fget_user(Userbase* userbase, int userId);
void fview_userbase(Userbase* userbase);
void fadd_wallet(Wallet* wallet, int amount);
void fremove_amount_wallet(Wallet* wallet, int amount);

void fadd_amount_wallet(Wallet* wallet, int amount);

void fPayU1toU2(User* sender, User* receiver, long int amount);
int fget_wallet_value(User* user);
char* fget_username(User* user);
#endif
