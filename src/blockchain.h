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

typedef struct s_utilisateur Utilisateur;

typedef struct s_transaction Transaction;

typedef struct s_wallet Wallet;
/* déclaration des fonctions */
//int mapremierefonction(int unparametre, char unautreparametre);

Transaction* transaction_u1_u2(Utilisateur sender, Utilisateur receiver, long int montant);

void fDetruireTransaction(Transaction* tx);

void fAfficherHash(BYTE hash[32]);

BYTE* fMerkleTree(Transaction* listeTx);

Blockchain* fcreate_blockchain(int difficulty, int initialreward, Block* genesis);

Block* fcreate_genesis();

Utilisateur* fcreate_userbase(int numberOfUsers, int baseMoney);

void fview_userbase(Utilisateur* userbase, int numberOfUsers);

void fadd_wallet(Wallet* wallet, int amount);

void fremove_amount_wallet(Wallet* wallet, int amount);

void fadd_amount_wallet(Wallet* wallet, int amount);

void fPayU1toU2(Utilisateur* sender, Utilisateur* receiver, long int amount);

#endif
