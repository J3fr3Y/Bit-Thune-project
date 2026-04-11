#include "blockchain.h"
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdbool.h>
#include "Sha256/sha256.h"
#include "Sha256/sha256_utils.h"

typedef struct s_block{
    char* hash;
    BYTE* prevHash;
    BYTE* merkleRoot;
    time_t timestamp;
    unsigned int nonce;
    Block * next;
    Transaction * txList;
} Block;

typedef struct s_blockchain{
    Block * genesis;
    size_t size;
    unsigned int difficulty;
    long int initialReward;
} Blockchain;

typedef struct s_user{
    //int publicKey;
    //int privateKey;
    char nom[7]; //absolute garbage, no idea about string handling needs fix prob
    Wallet* wallet;
} User;

typedef struct s_userbase {
    User* users;
    int numberOfUsers;
} Userbase;

typedef struct s_wallet{
    User* user;
    unsigned int amount;
} Wallet;

typedef struct s_transaction{
    User* sender;
    User* receiver;
    long int montant;
    int idKey;
    BYTE* hash;
} Transaction;

/*Entrée : un User sender, un User receiver et un montant
Fonction : alloue de la mémoire pour créer une transaction et l'initialiser
Retour : la transaction créée*/
Transaction* fTransactionU1VersU2(User* sender, User* receiver, long int amount) {
	Transaction* tx = malloc(sizeof(Transaction));
	if (tx != NULL){
    	tx->sender = sender;
    	tx->receiver = receiver;
    	tx->montant = amount;
    	tx->idKey = 0; //TODO
    	fPayU1toU2(sender, receiver, amount);
	}
	return tx;
}

/**
 * Remove amount from the sender and add amount to the receiver.
 * @param[in] sender, receiver, amount */
void fPayU1toU2(User* sender, User* receiver, long int amount){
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
Wallet* fcreate_wallet(User* user, int amount){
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

int fget_wallet_value(User* user){
    if (user == NULL){
        perror("Error user null");
        exit(EXIT_FAILURE);
    }
    return user->wallet->amount;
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
        perror("Error malloc blockchain");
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
    blockchain->difficulty = difficulty;
    blockchain->initialReward = initialreward;
    blockchain->genesis = genesis;
    return blockchain;
}

/**
 * Allocates an array of users, intialize it and returns it.
 */
Userbase* fcreate_userbase(int numberOfUsers, int baseMoney){
    Userbase* userbase = malloc(sizeof(Userbase));
    User* users = malloc(sizeof(User)*numberOfUsers);
    userbase->users = users;
    userbase->numberOfUsers = numberOfUsers;
    if (userbase == NULL){
        perror("Error malloc userbase");
        exit(EXIT_FAILURE);
    }
    for (int i = 0; i < numberOfUsers; i++){
        char* username = malloc(sizeof(char)*7);
        sprintf(username, "%s%d", "user", i);
        strcpy(userbase->users[i].nom, username);
        userbase->users[i].wallet = fcreate_wallet(&userbase->users[i], baseMoney);
    }
    return userbase;
}

User* fget_user(Userbase* userbase, int userId){
    // if (userId < (userbase->numberOfUsers)-1 && userId < 0){
    //     perror("Error userId");
    //     exit(EXIT_FAILURE);
    // }
    printf("tamer\n");
    return &userbase->users[userId];
}

char* fget_username(User* user){
    return user->nom;
}

/**
 * Prints the username and amount of the wallet of each users in the provided userbased
 */
void fview_userbase(Userbase* userbase){
    for (int i = 0; i < userbase->numberOfUsers; i++){
        printf("User : %s, %d BT\n", userbase->users[i].nom, userbase->users[i].wallet->amount);
    }
}

/*Entrée : une transaction
Fonction : convertie la transaction en char* et la hash
Sortie : le hash de la transaction
En plus : affiche le hash pour bien comprendre*/
static void fHashTransaction(Transaction transaction, BYTE hash[32]) {
    SHA256_CTX ctx;
    char strTx[256];

    snprintf(strTx, sizeof(strTx), "%s envoie %ld BitThunes a %s", transaction.sender->nom, transaction.montant, transaction.receiver->nom);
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
void fPrintHash(BYTE hash[32]) {
    for (int i = 0; i < 32; i++) {
        printf("%02x", hash[i]);
    }
    printf("\n");
}

/*Entrée : une liste d'un type générique
Fonction : calcule la taille d'une liste
Sortie : taille de la liste*/
static int fListSize(void* liste[]) {
    int i=0;
    for (; liste[i] != NULL; i++) {}
    return i+1;
}

/** Fonction pour choisir un mineur.
 * Le mineur est tiré au hasard parmi la liste des Users.
 * \param Users Liste des Users
 * \param nbUsers Nombre d'Users
 * \return Le mineur choisi ou NULL si il y a une erreur
*/
User* fPickMiner(User* users[], int nbUsers){
    if (users == NULL || nbUsers <= 0) {
        return NULL;
    }
    int indexMineur = rand() % nbUsers;
    User * miner = users[indexMineur];
    return miner;
}


/** Fonction qui verifie le critère "difficulté" du bloc
 * \param bloc Bloc de la blockchain
 * \param blockchain Diffuculté de la blockchain
 * \return Indique si le bloc respecte bien le critère de "difficulté"
 */

 bool fVerifyDifficulty(const Block * block, const Blockchain *blockchain){
    if (block == NULL || blockchain == NULL) {
        return false;
    }
    //on verifie si le hash du bloc commence par '0' * difficultes
    for (int i = 0; i < blockchain->difficulty; i++) {
        if (block->hash[i] != '0') {
            return false;
        }
    }
    return true;
 }

 /** Fonction pour calculer le hashcode du block
  * \param bloc Bloc dont on veut calculer son hashcode
  * \param hashRes hashcode resultant
 */
void fCalculateHashcode(const Block * bloc, char hashRes[SHA256_BLOCK_SIZE * 2 + 1]){
    //buffer pour stocker les donnees du bloc
    char donneesBloc[1024];

    if (bloc == NULL || hashRes == NULL) {
        return;
    }

    snprintf(donneesBloc,sizeof(donneesBloc),"%s|%s|%ld|%u",
    bloc->prevHash,
    bloc->merkleRoot,
    (long) bloc->timestamp,
    bloc->nonce);

    sha256ofString((BYTE *) donneesBloc, hashRes);
}


/** Fonction qui fait le minage d'un bloc
 * \param bloc Bloc de la Blockchain a miner
 * \return Indique si le minage du bloc a été réalisé
*/

bool fMinerBloc(Block * bloc, const Blockchain * blockchain){
    if(bloc == NULL || blockchain == NULL){
        return false;
    }

    //on initialise la nonce du bloc a 0
    bloc->nonce = 0;

    if (bloc->timestamp == 0) {
        bloc->timestamp = time(NULL);
    }

    //premier calcul de la nonce
    fCalculateHashcode(bloc,bloc->hash);

    while(!fVerifyDifficulty(bloc,blockchain)){
        bloc->nonce++;
        //on recalcule le hash du bloc
        fCalculateHashcode(bloc,bloc->hash);
    }
    return true;
}
/** Fonction qui choisit un User au hasard parmis les Users
 * et puis il fait le minage de ce bloc
 * \param bloc bloc à miner
 * \param Users tableau Users
 * \param nbUsers nb Users
 * \param blockchain blockchain
 * \return Le mineur choisi, ou NULL en cas d'erreu
 */

User * fMinageComplet(Block * bloc, User * Users[], int nbUsers, Blockchain * blockchain){
    User* mineur = fPickMiner(Users,nbUsers);

    if (mineur == NULL) {
        return NULL;
    }

    if (!fMinerBloc(bloc,blockchain)) {
        return NULL;
    }

    return mineur;
}
