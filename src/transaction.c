#include "transaction.h"
#include "blockchain.h"
#include "utils.h"
#include "wallet.h"
#include "user.h"
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include "Sha256/sha256.h"
#include "Sha256/sha256_utils.h"

#define HASH_HEX_SIZE (SHA256_BLOCK_SIZE * 2 + 1)
#define FEES_TX 1 //Frais de transaction (universel)
#define MAX_CAPACITY 10 //Buffer max de transaction

typedef struct s_UTXO UTXO;

typedef struct s_transaction{
    User* sender;
    User* receiver;
    long int amount;
    //int idKey;
    time_t* timestamp;
    char hash[HASH_HEX_SIZE];
	UTXO** input;
	UTXO* output;
} Transaction;

typedef struct s_listTransaction{
    Transaction** tx;
    int size;
	int capacity;
} ListTransaction;

typedef struct s_UTXO{
	User* owner;
	Transaction* txSource;
	long int amount;
} UTXO;

typedef struct s_global{
	UTXO** listUTXO;
	int size;
} Global;

Global* global;

/**
 * Fonction to initialise the global UTXO list
 * \return global
 */
Global* fInitGlobal() {
	Global* global = malloc(sizeof(Global));
	if(global == NULL){
        perror("Error malloc global");
        exit(EXIT_FAILURE);
    }
	global->listUTXO = NULL;
	global->size = 0;
	return global;
}

/**
 * Fonction to add an UTXO to the global list
 * \param output an Unspend Transaction Output
 * \return global
 */
static Global* fAddUTXOGlobal(UTXO* output) {
	global = realloc(global, (global->size + 1) * sizeof(UTXO) + sizeof(global->size));
	global->listUTXO[global->size] = output;
	return global;
}

/**
 * Fonction to get the amount of BT of a user
 * \param user
 * \return an amount of BT the user has
 */
long int fGetUTXOUser(User* user) {
	int sum = 0;
	for (int i=0; i<global->size; i++) {
		if (global->listUTXO[i]->owner == user) {
			sum += global->listUTXO[i]->amount;
		}
	}
	return sum;
}

/**
 * Fonction to get the amount of an UTXO
 * \param UTXO
 * \return amount
 */
long int fGetAmountUTXO(UTXO* out) {
	return out->amount;
}

int fGetTxAmount(Transaction *tx){
    return tx->amount;
}

/**
 * Fonction to ge the owner of an UTXO
 * \param UTXO
 * \return owner
 */
User* fGetOwnerUTXO(UTXO* out) {
	return out->owner;
}

/**
 * Fonction to free the global UTXO list
 * \return NULL for the global list
 */
Global* fDestroyGlobal() {
	free(&global->listUTXO);
	free(global);
	return NULL;
}

/**
 * Fonction to remove an UTXO from the global list
 * \param user who we remove
 * \param amount
 * \return global
 */
static Global* fRemoveUTXOGlobal(User* user, long int amount, Global* doTx) {
	if (fGetUTXOUser(user) < amount) {
		printf("%s hasn't enough BT.\n", fGetUsername(user));
		return global;
	}

	int userAmount = 0;
	int i = 0;
	while (i < global->size || userAmount >= amount) {
		if (global->listUTXO[i]->owner == user) {
			userAmount += global->listUTXO[i]->amount;
			doTx = fAddUTXOGlobal(global->listUTXO[i]);

			for (int k=i; k<global->size-1; k++) {
				global->listUTXO[k] = global->listUTXO[k+1];
			}
			global->listUTXO[global->size] = NULL;
			global->size--;
			global = realloc(global, (global->size) * sizeof(UTXO) + sizeof(global->size));
		}
	}

	if (userAmount > amount) { //Tx vers soit même
		UTXO* out;
		out->amount = amount - userAmount;
		out->owner = user;
		out->txSource = NULL; //N'est pas une transaction techniquement
		fAddUTXOGlobal(out);
		global->size++;
	}
	return global;
}

/**
 * Fonction to create a list of transaction
 * \return list of transaction
 */
ListTransaction* fCreateListTransaction() {
    ListTransaction* listTx = malloc(sizeof(ListTransaction));
    if(listTx == NULL){
        perror("Error malloc listTx");
        exit(EXIT_FAILURE);
    }
    listTx->size = 0;
    listTx->tx = NULL;
	listTx->capacity = MAX_CAPACITY;
    return listTx;
}

/**
 * Fonction to create a transaction
 * \param listTx
 * \param sender
 * \param receiver
 * \param amount
 * \return 0 if the transaction is done and -1 else
 */
int fTransactionU1ToU2(ListTransaction* listTx, User* sender, User* receiver, long int amount) {
	if (fGetUTXOUser(sender) < amount) {
        printf("Impossible transaction : not enough BT.\n");
        return -1;
    }
	if (listTx->size + 1 > listTx->capacity) {
		fprintf(stderr, "Maximum capacity has been reach, please create a new list of transaction\n");
		return -1;
	}

	Transaction* transaction = NULL;
	Global* doTx = fInitGlobal();
	if (sender == receiver && strcmp(fGetUsername(sender), "coinbase")) { //Creation monaitaire de base
		transaction->input = NULL;
	} else {
		global = fRemoveUTXOGlobal(sender, amount, doTx);
		listTx->tx = realloc(listTx->tx, (listTx->size + 1) * sizeof(Transaction));
		for (int i=0; i<doTx->size; i++) {
			transaction->input[i] = doTx->listUTXO[i];
		}
	}

    transaction->sender = sender;
    transaction->receiver = receiver;
    transaction->amount = amount;
    *transaction->timestamp = time(NULL);

	fDestroyGlobal();
	transaction->output->owner = receiver;
	transaction->output->amount = amount - FEES_TX;
	transaction->output->txSource = transaction;
	fCalculateHashTransaction(transaction);

	fAddUTXOGlobal(transaction->output);
	listTx->tx[listTx->size] = transaction;
	listTx->size++;
	return 0;
}

/**
 * Fonction to calculate the hash of a transaction
 * \param transaction
 */
void fCalculateHashTransaction(Transaction* tx) {
    char* strTx = malloc(sizeof(char)*256);
    if (tx == NULL) {
        return;
    }
    snprintf(strTx, sizeof(strTx), "%s", fGetUsername(tx->sender));
    snprintf(strTx, sizeof(strTx), "%s|%s|%ld|%ld",
             fGetUsername(tx->sender),
             fGetUsername(tx->receiver),
             tx->amount,
             *tx->timestamp);
    sha256ofString((BYTE *) strTx, tx->hash);
}
/*Parameters : a transaction, the hash for the transaction
Fonction : transform the transaction into char* then hash it
Return : nothing*/
static void fHashTransaction(Transaction transaction, char hash[32]) {
    char strTx[256];
    snprintf(strTx, sizeof(strTx), "%s send %ld BT to %s", fGetUsername(transaction.sender), transaction.amount, fGetUsername(transaction.receiver));
    sha256ofString((BYTE *)strTx, transaction.hash);
}
/**
 * Fonction to calculate the hash of a list of transaction
 * \param ListTransaction
 * \return list of hash
 */
BYTE* fListTxToListBYTE(ListTransaction* listTx) {
    BYTE* liste = malloc(listTx->size * 32 * sizeof(BYTE));
    for(int i = 0; i < listTx->size; i++) {
        fHashTransaction(*listTx->tx[i], (char*) &liste[i * 32]);
    }
    return liste;
}

/**
 * Fonction to get the sender of a transaction
 * \param transaction
 * \return sender
 */
User* fGetSender(Transaction* tx) {
	return tx->sender;
}

/**
 * Fonction to get the hash of a transaction
 * \param transaction
 * \return hash
 */
char* fGetHashTx(Transaction* tx) {
	return tx->hash;
}

time_t* fGetTxTimestamp(Transaction* tx){
    return tx->timestamp;
}

User* fGetTxSender(Transaction* tx){
    return tx->sender;
}

User* fGetTxReceiver(Transaction* tx){
    return tx->receiver;
}

/**
 * Fonction to get the transaction at the index
 * \param listTransaction
 * \param index
 * \return the transaction or NULL if out of index
 */
Transaction* fGetTxInList(ListTransaction* listTx, int index) {
	if (index < listTx->size) {
		return listTx->tx[index];
	}
	fprintf(stderr, "Index is out of range\n");
	return NULL;
}

/**
 * Fonction to get the size of a list of transaction
 * \param listTransaction
 * \return size
 */
int fGetListSize(ListTransaction* listTx) {
	return listTx->size;
}

/**
 * Fonction to calculate the difference between the capacity and the size
 * \param ListTransaction
 * \return 0 if capacity == size else the difference
 */
int fIsMaximumReach(ListTransaction* listTx) {
	return listTx->capacity - listTx->size;
}

/**
 * Fonction to free a transaction
 * \param transaction
 */
void fDestroyTransaction(Transaction** tx) {
	free(tx);
}

/**
 * Fonction to free a list of transaction
 * \param ListTransaction
 */
void fDestroyListTransaction(ListTransaction* listTx) {
	for (int i=0; i<listTx->size; i++) {
		fDestroyTransaction(&listTx->tx[i]);
	}
    if (listTx == NULL) {
        return;
    }
    free(listTx->tx);
    free(listTx);
}

/**
 * Remove amount from the sender and add amount to the receiver.
 * @param[in] sender, receiver, amount */
void fPayU1toU2(User* sender, User* receiver, long int amount){
    fRemoveAmountWallet(fGetWalletFromUser(sender), amount);
    fAddAmountWallet(fGetWalletFromUser(receiver), amount);
}

/*Entrée : une transaction
Fonction : free la transaction
Sortie : rien*/
void fDetruireTransaction(Transaction* tx) {
	free(tx);
}

/** Fonction to add a transaction to a Transaction List
 * \param listTx
 * \param sender
 * \param receiver
 * \param amount
 */
void fAddTransactionToList(ListTransaction* listTx, User* sender, User* receiver, long int amount){
	if(listTx == NULL || sender == NULL || receiver == NULL){
        return;
    }
    //Resize the array of Transaction pointers
    Transaction **newArray = realloc(listTx->tx, (listTx->size + 1) * sizeof(Transaction *));
    if(newArray == NULL){
        perror("Error realloc listTx");
        exit(EXIT_FAILURE);
    }
    listTx->tx = newArray;
    //Creates  new transaction
    Transaction *transaction = fCreateTransaction();
    transaction->sender = sender;
    transaction->receiver = receiver;
    transaction->amount = amount;
    time(transaction->timestamp);
    transaction->hash[0] = '\0';
    fCalculateHashTransaction(transaction);
    //Add it to the list
    listTx->tx[listTx->size] = transaction;
    listTx->size++;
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
    transaction->timestamp = malloc(sizeof(time_t));
    transaction->hash[0] = '\0';
    return transaction;
}

/** Function to get the size of a Transaction list
 * \param ListTx Transaction List
 * \returns size of the Transaction list
 */
int fGetListTransactionSize(const ListTransaction * listTx){
	return listTx->size;
}
