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
    char* nom;
    unsigned int montant;
} Utilisateur;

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
