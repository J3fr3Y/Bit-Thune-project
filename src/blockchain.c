#include "blockchain.h"
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include "Sha256/sha256.h"
#include "Sha256/sha256_utils.h"
#define HASH_HEX_SIZE (SHA256_BLOCK_SIZE * 2 + 1)
#define USER_NAME_SIZE 16
//typedef struct s_block Block;

typedef struct s_block {
    char hash[HASH_HEX_SIZE];
    char prevHash[HASH_HEX_SIZE];
    char merkleTree[HASH_HEX_SIZE];
    time_t timestamp;
    unsigned int nonce;
    Block * next;
    ListTransaction * txList;
} Block;

typedef struct s_blockchain{
    Block* genesis;
    size_t size;
    unsigned int difficulty;
    long int initialReward;
} Blockchain;

typedef struct s_user{
    //int publicKey;
    //int privateKey;
    char nom[USER_NAME_SIZE];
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
    long int amount;
    int idKey;
    time_t timestamp;
    char hash[HASH_HEX_SIZE];
} Transaction;

typedef struct s_listTransaction{
    Transaction* tx;
    int size;
} ListTransaction;

ListTransaction* fCreateListTransaction() {
    ListTransaction* listTx = malloc(sizeof(ListTransaction));
    if(listTx == NULL){
        perror("Eror malloc listTx");
        exit(EXIT_FAILURE);
    }
    listTx->size = 0;
    listTx->tx = NULL;
    return listTx;
}

/**
 * Fonction to create the coinbase(Special user)
 * 
 * \return Coinbase user created
 */
User * fCreateCoinbase(){
    User * coinbase = malloc(sizeof(User));
    if(coinbase == NULL){
        perror("Error malloc coinbase");
        exit(EXIT_FAILURE);
    }
    snprintf(coinbase->nom,USER_NAME_SIZE,"%s","coinbase");
    coinbase->wallet = fcreateWallet(coinbase,0);

    return coinbase;
}

/*Parameters : hashed transaction 1, hashed transaction 2, result of combine
Fonction : combine the 2 hashs to stock it in the result
Return : nothing*/
static void fCombine2Hash(BYTE h1[32], BYTE h2[32], BYTE res[64]) {
    BYTE combiner[64];
    SHA256_CTX ctx;
    memcpy(combiner, h1, 32);
    memcpy(combiner+32, h2, 32);
    sha256_init(&ctx);
    sha256_update(&ctx, combiner, 64);
    sha256_final(&ctx, res); //On met tout dans res
}

/*Parameters : transaction's list
Fonction : free the transaction's list
Return : nothing*/
void fDestroyListTransaction(ListTransaction* listTx) {
    if (listTx == NULL) {
        return;
    }
    free(listTx->tx);
    free(listTx);
}

/** Fonction to transform a binary hash SHA256 to a HEX strin
 *\param hashBin 32 bytes binary hash
 *\param hashHex Hex Strin of size HASH_HEX_SIZE
 */

 void fBinaryHashtoHex(const BYTE hashBin[SHA256_BLOCK_SIZE], char hashHex[HASH_HEX_SIZE]){
    if(hashBin == NULL || hashHex == NULL){
        return;
    }

    for(int i = 0; i < SHA256_BLOCK_SIZE; i++){
        sprintf(&hashHex[i * 2],"%02x",hashBin[i]);
    }

    hashHex[HASH_HEX_SIZE - 1] = '\0';
 }

/*Entrée : transaction list, User sender, User receiver and amount
Fonction : allocates memory and adds the transaction to the transaction list in input
Return : nothing */
void fTransactionU1ToU2(ListTransaction* listTx, User* sender, User* receiver, long int amount) {
	Transaction* tx = malloc(sizeof(Transaction));
	if (fGetWalletValue(sender) < amount) {
        printf("Impossible transaction : not enough BT.\n");
        return;
    }
    listTx->tx = realloc(listTx->tx, (listTx->size + 1) * sizeof(Transaction));
    listTx->tx[listTx->size].sender = sender;
    listTx->tx[listTx->size].receiver = receiver;
    listTx->tx[listTx->size].amount = amount;
    listTx->size++;
    fPayU1toU2(sender, receiver, amount);
}

/**
 * Remove amount from the sender and add amount to the receiver.
 * @param[in] sender, receiver, amount */
void fPayU1toU2(User* sender, User* receiver, long int amount){
    fRemoveAmountWallet(sender->wallet, amount);
    fAddAmountWallet(receiver->wallet, amount);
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
Wallet* fcreateWallet(User* user, int amount){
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
void fDestroyWallet(Wallet* wallet){
    free(wallet);
}

// useless? function to be discussed
void fSetAmountWallet(Wallet* wallet, int amount){
    wallet->amount = amount;
}

void fAddAmountWallet(Wallet* wallet, int amount){
    wallet->amount += amount;
}

/** 
 * Function that returns the last block added to the blockchain
 * \param blockchain
 * \return Latest block of the blockchain
 */

Block* fGetLatestBlock(Blockchain * blockchain){
    Block* block = blockchain->genesis;

    if(blockchain == NULL || block == NULL){
        return NULL;
    }
    while (block->next != NULL){
        block = block->next;
    }
    return block;
}
/** Fonction that creates and initializes it and new block 
 * \returns New empty block
*/
Block* fCreateBlock(){
    Block * block = malloc(sizeof(Block));
    if (block == NULL){
        perror("Error malloc block");
        exit(EXIT_FAILURE);
    }

    block->hash[0] = '\0';
    block->prevHash[0] = '\0';
    block->merkleTree[0] = '\0';
    block->timestamp = 0;
    block->nonce = 0;
    block->next = NULL;
    block->txList = NULL;
    return block;
}
/** Adds a transaction to the list of transactions
 * \param listTx
 * \param sender
 * \param receiver
 * \param amount
 * 
 */
void fAddTransactionToList(ListTransaction *listTx, User * sender, User * receiver, long int amount){
    if(listTx == NULL || sender == NULL || receiver == NULL){
        return;
    }

    Transaction * newTx = realloc(listTx->tx, (listTx->size + 1) * sizeof(Transaction));
    if(newTx == NULL){
        perror("Error realloc listTx");
        exit(EXIT_FAILURE);
    }

    listTx->tx = newTx;

    listTx->tx[listTx->size].sender = sender;
    listTx->tx[listTx->size].receiver = receiver;
    listTx->tx[listTx->size].amount = amount;
    listTx->tx[listTx->size].idKey = 0;
    listTx->tx[listTx->size].timestamp = time(NULL);
    listTx->tx[listTx->size].hash[0] = '\0';

    fCalculateHashTransaction(&listTx->tx[listTx->size]);

    listTx->size++;


}

/** 
 * Transaction from coinbase to each user
 * \param blockchain
 * \param coinbase
 * \param users list of users
 * \param amount money given to each user
 * \return Boolean to check if Helicopter money worked as expected
*/

bool fHelicopterMoney(Blockchain* blockchain,User * coinbase, Userbase * userbase,long int amount){
    if(blockchain == NULL || coinbase == NULL || userbase == NULL){
        return false;
    }
    
    User * users[userbase->numberOfUsers];
    for(int i = 0; i < userbase->numberOfUsers; i++){
        users[i] = &userbase->users[i];
    }

    for (int i = 0; i < userbase->numberOfUsers; i++){
        User * receiver = &userbase->users[i];
        User * miner = fPickMiner(users,userbase->numberOfUsers);
        Block *latestBlock = fGetLatestBlock(blockchain);
        Block *newBlock = fCreateBlock();
        BYTE * merkleBin = NULL;
        
        if(miner == NULL || latestBlock == NULL){
            return false;
        }

        newBlock->txList= fCreateListTransaction();
        newBlock->timestamp = time(NULL);
        newBlock->nonce = 0;
        newBlock->next = NULL;
        strcpy(newBlock->prevHash,latestBlock->hash);

        //coinbase gives money to receiver
        fAddTransactionToList(newBlock->txList,coinbase,receiver,amount);
        
        merkleBin = fMerkleTree(newBlock->txList);
        if(merkleBin == NULL){
            return false;
        }

        fBinaryHashtoHex(merkleBin,newBlock->merkleTree);
        free(merkleBin);

        //Mine the new bloc
        if(!fMinerBloc(newBlock,blockchain)){
            return false;
        }

        //add new block to the blockchain
        latestBlock->next = newBlock;
        blockchain->size++;

        //update of wallets
        //every users receives the inital money
        fAddAmountWallet(receiver->wallet,amount);
        //reward for the miner
        fAddAmountWallet(miner->wallet,blockchain->initialReward);
        printf("Helicopter money : %s reçoit %d BT | miner = %s | reward = %ld BT\n",
               receiver->nom,
               amount,
               miner->nom,
               blockchain->initialReward);

    }
    return true;

}

/** 
 * Fonction to calculate the moneraty mass
 * \param userbase
 * \returns Monetary mass
 */
long int fMoneyMass(Userbase *userbase){
    if(userbase == NULL){
        return 0;
    }

    long int total = 0;
    for(int i = 0; i < userbase->numberOfUsers; i++){
        total += userbase->users[i].wallet->amount;
    }

    return total;
}
/** Function that initializes and empty transaction
 */
Transaction* fCreateTransaction(){
    Transaction* transaction = malloc(sizeof(Transaction));
    if (transaction == NULL){
        perror("Error transaction null");
        exit(EXIT_FAILURE);
    }

    transaction->sender = NULL;
    transaction->receiver = NULL;
    transaction->amount = 0;
    transaction->idKey = 0;
    transaction->timestamp = 0;
    transaction->hash[0] = '\0';
    return transaction;
}

/** 
 * Calculate de hash code of a transaction
 * \param transaction 
 * \return Hashcode of the given transaction
 */
void fCalculateHashTransaction(Transaction *tx) {
    char strTx[512];

    if (tx == NULL) {
        return;
    }

    snprintf(strTx, sizeof(strTx), "%s|%s|%ld|%ld|%d",
             tx->sender->nom,
             tx->receiver->nom,
             tx->amount,
             (long) tx->timestamp,
             tx->idKey);
    sha256ofString((BYTE *) strTx, tx->hash);
}

void fRemoveAmountWallet(Wallet* wallet, int amount){
    wallet->amount -= amount;
}

int fGetWalletValue(User* user){
    if (user == NULL){
        perror("Error user null");
        exit(EXIT_FAILURE);
    }
    return user->wallet->amount;
}

/**
 * Allocates the genesis block, initialize it then returns it.
 * \returns The Genesis block
 */
Block* fCreateGenesis(User * coinbase) {
    Block* genesis = fCreateBlock();
    genesis->timestamp = time(NULL);
    genesis->nonce = 0;
    
    /* prevHash of genesis is 0 
    Since prevHash is an array of 64 HEX values,
    we have to initialize it to 64 * '0'
    */
    for(int i = 0; i < HASH_HEX_SIZE - 1; i++){
        genesis->prevHash[i] = '0';
    }
    genesis->prevHash[HASH_HEX_SIZE - 1] = '\0';

    ListTransaction * newList = fCreateListTransaction();
    newList->size = 1;
    newList->tx = fCreateTransaction();
  
    newList->tx[0].sender = coinbase;
    newList->tx[0].receiver = coinbase;
    newList->tx[0].amount = 0;
    newList->tx[0].idKey = 0;
    newList->tx[0].timestamp = time(NULL);
    newList->tx[0].hash[0]= '\0';
    fCalculateHashTransaction(&newList->tx[0]);

    genesis->txList = newList;

    BYTE * merkleBin = fMerkleTree(newList);
    if(merkleBin == NULL){
        perror("Error merkle tree root");
        exit(EXIT_FAILURE);
    }

    //Conversion of the merkle tree root from Binary to Hex
    fBinaryHashtoHex(merkleBin,genesis->merkleTree);

    //free the memory allocated for the binary merkle root
    free(merkleBin);

    fCalculateHashcode(genesis,genesis->hash);

    return genesis;
}

/**
 * Allocates the blockchain block, intialize it and returns it.
 * \param difficulty
 * \param initialreward Reward to be given initially to each user
 * \param genesis
 * \returns The blockchain
 */
Blockchain* fCreateBlockchain(int difficulty, int initialreward, Block* genesis){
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
Userbase* fCreateUserbase(int numberOfUsers, int baseMoney){
    if(numberOfUsers <= 0){
        fprintf(stderr,"Number of users must be greater than 0\n");
        exit(EXIT_FAILURE);
    }
    Userbase* userbase = malloc(sizeof(Userbase));
    if (userbase == NULL){
        perror("Error malloc userbase");
        exit(EXIT_FAILURE);
    }
    User* users = malloc(sizeof(User)*numberOfUsers);
    if (users == NULL){
        perror("Error malloc users");
        exit(EXIT_FAILURE);
    }
    userbase->users = users;
    userbase->numberOfUsers = numberOfUsers;
    
    for (int i = 0; i < numberOfUsers; i++){
        snprintf(users[i].nom,USER_NAME_SIZE,"user%d",i);
        userbase->users[i].wallet = fcreateWallet(&userbase->users[i], baseMoney);
    }
    return userbase;
}

User* fGetUser(Userbase* userbase, int userId){
    if (userId < (userbase->numberOfUsers)-1 && userId < 0){
        perror("Error userId");
        exit(EXIT_FAILURE);
    }
    return &userbase->users[userId];
}

char* fGetUsername(User* user){
    return user->nom;
}

/**
 * Prints the username and amount of the wallet of each users in the provided userbased
 */
void fViewUserbase(Userbase* userbase){
    for (int i = 0; i < userbase->numberOfUsers; i++){
        printf("User : %s, %d BT\n", userbase->users[i].nom, userbase->users[i].wallet->amount);
    }
}

/*Parameters : a BYTE list
Fonction : calcul the size of the list
Return : size of the list*/
static int fSizeListeBYTE(BYTE* liste) {
    int i = 0;
    while(liste[i] != 0) {
        i++;
    }
    return i;
}
/*Parameters : a transaction, the hash for the transaction
Fonction : transform the transaction into char* then hash it
Return : nothing*/
static void fHashTransaction(Transaction transaction, BYTE hash[32]) {
    SHA256_CTX ctx;
    char strTx[256];
    snprintf(strTx, sizeof(strTx), "%s send %ld BT to %s", transaction.sender->nom, transaction.amount, transaction.receiver->nom);
    sha256_init(&ctx);
    sha256_update(&ctx, (BYTE*)strTx, strlen(strTx));
    sha256_final(&ctx, hash);
}

/*Parameters : a list of transactions
Fonction : create a list of hashed transactions
Return : list of hashed transactions*/
static BYTE* fListTxToListBYTE(ListTransaction* listTx) {
    BYTE* liste = malloc(listTx->size * 32 * sizeof(BYTE));
    for(int i = 0; i < listTx->size; i++) {
        fHashTransaction(listTx->tx[i], &liste[i * 32]);
    }
    return liste;
}

/*Parameters : a list of transactions
Fonction : build the merkle tree of the list
Sortie : the merkle tree*/
BYTE* fMerkleTree(ListTransaction* listeTx) {
    BYTE* liste = fListTxToListBYTE(listeTx);
    int t = fSizeListeBYTE(liste);
    while(t > 1) {
        int newT = (t+1)/2;
        BYTE* newListe = malloc(newT*32);
        for(int i = 0; i < t; i += 2) {
            BYTE* h1 = &liste[i*32];
            BYTE* h2;
            if (i+1 < t) {
                h2 = &liste[(i+1)*32];
            } else {
                h2 = h1;
            }
            fCombine2Hash(h1, h2, &newListe[(i/2)*32]);
        }
        free(liste);
        liste = newListe;
        t = newT;
    }
    return liste;
}

BYTE* fHashBlock(Block* block) {
    SHA256_CTX ctx;
    char strBlock[256];
    snprintf(strBlock, sizeof(strBlock), "%s%d%s%s%s", block->next, block->nonce, block->prevHash, block->timestamp, block->merkleTree);
    sha256_init(&ctx);
    sha256_update(&ctx, (BYTE*)strBlock, strlen(strBlock));
    sha256_final(&ctx, block->hash);
    return block->hash;
}

int fVerifyBlockChain(Blockchain* bc) {
    if (bc->size == 0) {
        return 0;
    }
    BYTE hNull;
    if (bc->genesis->prevHash == hNull) { //If the genesis has a previous
        return 1;
    }
    Block* cur = bc->genesis->next;
    Block* prev = bc->genesis;
    int size = 1; //1 for the genesis
    while (cur != NULL) { //Verifying of the right build of the blockchain
        if (cur->prevHash != prev->hash) { //If the prevHash isn't the hash oh the prev
            return 1;
        }
        for (int i=0; i<bc->difficulty; i++) {
            if (cur->hash[i] != 0) { //If the difficulty does not match with the hash
                return 1;
            }
        }
        if (cur->timestamp < prev->timestamp) { //If the current block is younger than the previous
            return 1;
        }
        if (cur->hash != fHashBlock(cur)) { //If the block has his right hash
            return 1;
        }
        if (fMerkleTree(cur->txList) != cur->merkleTree) { //If the just built merkle tree is different
            return 1;
        }
        prev = cur;
        cur = cur->next;
        size++;
    }
    if (size != bc->size) { //If the size of the blockchain is wrong
        return 1;
    }
    printf("That blockchain is perfect !\n");
    return 0;
}



/*Parameters : an hash
Fonction : show the hash in the terminal
Return : nothing*/
void fPrintHash(BYTE hash[32]) {
    for (int i = 0; i < 32; i++) {
        printf("%02x", hash[i]);
    }
    printf("\n");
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
    bloc->merkleTree,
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
