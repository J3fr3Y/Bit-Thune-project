#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "Sha256/sha256.h"

typedef struct s_block{
    SHA256_CTX hash;
    SHA256_CTX prevHash;
    time_t timestamp;
    unsigned int nonce;
    Block * next;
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
    int publicKey;
    int privateKey;
    unsigned int montant;
} Utilisateur;

typedef struct s_transaction{
    Utilisateur sender;
    Utilisateur receiver;
    long int montant;
    int idKey;
} Transaction;

