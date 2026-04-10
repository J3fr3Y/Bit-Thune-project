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
    Block * next;
    Transaction * listeTx;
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
    Utilisateur* sender;
    Utilisateur* receiver;
    long int montant;
    int idKey;
} Transaction;

/*Entrée : un utilisateur sender, un utilisateur receiver et un montant
Fonction : alloue de la mémoire pour créer une transaction et l'initialiser
Retour : la transaction créée*/
Transaction* fTransactionU1VersU2(Utilisateur* sender, Utilisateur* receiver, long int amount) {
	Transaction* tx = malloc(sizeof(Transaction));
	tx->sender = sender;
	tx->receiver = receiver;
	tx->montant = amount;
	tx->idKey = 0; //TODO
	fPayU1toU2(sender, receiver, amount);
	return tx;
}

/**
 * Remove amount from the sender and add amount to the receiver.
 * @param[in] sender, receiver, amount */
void fPayU1toU2(Utilisateur* sender, Utilisateur* receiver, long int amount){
    fremove_amount_wallet(sender->wallet, amount);
    fadd_amount_wallet(receiver->wallet, amount);
}

/*Entrée : une transaction
Fonction : free la transaction
Sortie : rien*/
void fDetruireTransaction(Transaction* tx) {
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

void fremove_amount_wallet(Wallet* wallet, int amount){
    wallet->amount -= amount;
}

// is it really useful to check ?
int fcheck_amount(Wallet* wallet, int amount){
    return wallet->amount >= amount;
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
static void fHashTransaction(Transaction transaction, BYTE hash[32]) {
    SHA256_CTX ctx;
    char strTx[256];

    snprintf(strTx, sizeof(strTx), "%s envoie %ld BitThunes a %s", transaction.sender.nom, transaction.montant, transaction.receiver.nom);
    sha256_init(&ctx);
    sha256_update(&ctx, (BYTE*)strTx, strlen(strTx));
    sha256_final(&ctx, hash);
}

/*Entrée : transaction 1 hashée, transaction 2 hashée, là où on stocke le résultat
Fonction : combine les 2 hashs pour le stocker dans le résultat
Sortie : rien mais le résultat de la combinaison est stockée*/
static void fCombiner2Hash(BYTE h1[32], BYTE h2[32], BYTE res[64]) {
    BYTE combiner[64];
    SHA256_CTX ctx;
    memcpy(combiner, h1, 32);
    memcpy(combiner+32, h2, 32);
    sha256_init(&ctx);
    sha256_update(&ctx, combiner, 64);
    sha256_final(&ctx, res); //On met tout dans res
}

/*Entrée : un hash
Fonction : affiche le hash dans la console
Sortie : rien*/
void fAfficherHash(BYTE hash[32]) {
    for (int i = 0; i < 32; i++) {
        printf("%02x", hash[i]);
    }
    printf("\n");
}

/*Entrée : une liste d'un type générique
Fonction : calcule la taille d'une liste
Sortie : taille de la liste*/
static int fTailleListe(void* liste[]) {
    int i=0;
    for (; liste[i] != NULL; i++) {}
    return i+1;
}

/*Entrée : une liste de transaction
Fonction : crée une liste de transactions hashées
Sortie : liste de transactions hashées*/
static BYTE* fListTxToListBYTE(Transaction* listeTx) {
    int t = fTailleListe((void*)listeTx);
    BYTE liste[t]; //probleme : liste locale
    BYTE h[32];
    for (int i=0; i<t; i++) {
        liste[i] = h; // probleme copie le même hash pour tout le monde + h local
    }
    for (int j=0; j<t; j++) {
        fHashTransaction(listeTx[j], &liste[j]);
    }
    return liste; //liste locale : détruite à la fin de l'exécution de la liste TODO A FIX
}

/*Entrée : une liste de Transaction
Fonction : construit le merkle tree de la liste de Transaction
Sortie : le merkle tree*/
BYTE* fMerkleTree(Transaction* listeTx) {
    BYTE* liste = fListTxToListBYTE(listeTx);
    BYTE* merkle = malloc(sizeof(BYTE)*64);
    int t = fTailleListe((void*)liste);
    while (t != 2) { //Tant que la liste a plus de 2 éléments
        int i=0;
        for (; i<t-1; i+=2) { //On la parcours pour concaténer des éléments 2 à 2
            fCombiner2Hash(&liste[i], &liste[i+1], &liste[i]); // TODO supprimer l'élément i+1 pour réduire la liste
            int j=i;
            while (j<t-1) {
                liste[j] = liste[j+1];
                j++;
            }
            free(&liste[j+1]);
            liste[j+1] = NULL; //incompatible : peut-être trouver une valeur de BYTE qui servirait de null et mettre en const
        }
        if ((i+1) < t) { //Cas d'une liste impair
            fCombiner2Hash(&liste[i], &liste[i], &liste[i]);
        }
        t = fTailleListe((void*)liste);
    }
    fCombiner2Hash(&liste[0], &liste[1], merkle);
    return merkle;
}
