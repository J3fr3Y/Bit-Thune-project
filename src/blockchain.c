#include "blockchain.h"
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include "Sha256/sha256.h"

typedef struct s_block{
    SHA256_CTX hash;
    SHA256_CTX prevHash;
    time_t timestamp;
    unsigned int nonce;
    struct Block * next;
    //list de transactions
    //merkle root
} Block;

typedef struct s_blockchain{
    Block * genesis;
    size_t size;
    unsigned int difficulte;
    long int recompenseInit;
} Blockchain;


typedef struct s_utilisateur{
    //int publicKey;
    //int privateKey;
    char nom[7]; //absolute garbage, no idea about string handling needs fix prob
    Wallet* wallet;
} Utilisateur;

typedef struct s_wallet{
    Utilisateur* user;
    unsigned int amount;
} Wallet;

typedef struct s_transaction{
    Utilisateur sender;
    Utilisateur receiver;
    long int montant;
    int idKey;
} Transaction;

/*Entrée : un utilisateur sender, un utilisateur receiver et un montant
Fonction : alloue de la mémoire pour créer une transaction et l'initialiser
Retour : la transaction créée*/
Transaction* transaction_u1_u2(Utilisateur sender, Utilisateur receiver, long int montant) {
	Transaction* tx = malloc(sizeof(Transaction));
	tx->sender = sender;
	tx->receiver = receiver;
	tx->montant = montant;
	tx->idKey = 0; //TODO
	return tx;
}

/*Entrée : une transaction
Fonction : free la transaction
Sortie : rien*/
void detruire_transaction(Transaction* tx) {
	free(tx);
}

/**
 * Creates a wallet linked to the specified user and with a specified amount of BT
 * @param[in] user, amount
 * @param[out] wallet
 */
Wallet* fcreate_wallet(Utilisateur* user, int amount){
    Wallet* wallet = malloc(sizeof(Wallet));
    if (wallet == NULL){
        perror("Error malloc wallet");
        exit(EXIT_FAILURE);
    }
    wallet->user = user;
    wallet->amount = amount;
    return wallet;
}
/**
 * Frees the wallet
 */
void fdestroy_wallet(Wallet* wallet){
    free(wallet);
}

// useless? function to be discussed
void fset_amount_wallet(Wallet* wallet, int amount){
    wallet->amount = amount;
}

void fadd_amount_wallet(Wallet* wallet, int amount){
    wallet->amount += amount;
}

/**
 * Allocates the genesis block, initialize it then returns it.
 */
Block* fcreate_genesis(){
    Block* genesis = malloc(sizeof(Block));
    if (genesis == NULL){
        perror("Error malloc blockhain");
        exit(EXIT_FAILURE);
    }
    genesis->timestamp = time(NULL);
    genesis->hash; // todo with sha256 func
    genesis->prevHash; // NULL equivalent ?
    genesis->nonce = 0; // default value of nonce
    return genesis;
}


/**
 * Allocates the blockchain block, intialize it and returns it.
 */
Blockchain* fcreate_blockchain(int difficulty, int initialreward, Block* genesis){
    Blockchain* blockchain = malloc(sizeof(Blockchain));
    if (blockchain == NULL){
        perror("Error malloc blockchain");
        exit(EXIT_FAILURE);
    }
    blockchain->difficulte = difficulty;
    blockchain->recompenseInit = initialreward;
    blockchain->genesis = genesis;
    return blockchain;
}

/**
 * Allocates an array of users, intialize it and returns it.
 */
Utilisateur* fcreate_userbase(int numberOfUsers, int baseMoney){
    Utilisateur* userbase = malloc(sizeof(Utilisateur)*numberOfUsers);
    if (userbase == NULL){
        perror("Error malloc userbase");
        exit(EXIT_FAILURE);
    }
    for (int i = 0; i < numberOfUsers; i++){
        char* username;
        sprintf(username, "%s%d", "user", i);
        strcpy(userbase[i].nom, username);
        userbase[i].wallet = fcreate_wallet(&userbase[i], baseMoney);
    }
    return userbase;
}

/**
 * Prints the username and amount of the wallet of each users in the provided userbased
 */
void fview_userbase(Utilisateur* userbase, int numberOfUsers){
    for (int i = 0; i < numberOfUsers; i++){
        printf("User : %s, %d BT\n", userbase[i].nom, userbase[i].wallet->amount);
    }
}

/*Entrée : une transaction
Fonction : convertie la transaction en char* et la hash
Sortie : le hash de la transaction
En plus : affiche le hash pour bien comprendre*/
SHA256_CTX hasher_tx(Transaction transaction) {
	BYTE hash[32];
	SHA256_CTX ctx;

	char* strTx;
	strcat(strTx, transaction.sender.nom);
	strcat(strTx, " envoie ");
	char* montant = "" + transaction.montant;
	strcat(strTx, montant);
	strcat(strTx, " Thune a ");
	strcat(strTx, transaction.receiver.nom);

	sha256_init(&ctx);
	sha256_update(&ctx, (BYTE*)strTx, strlen(strTx));
	sha256_final(&ctx, hash);
	printf("Hash : ");
	for (int i = 0; i < SHA256_BLOCK_SIZE; i++) {
        printf("%02x", hash[i]);
    }
	printf("\n");
	return ctx;
}
