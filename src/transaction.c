#include "blockchain.h" //Inclure user.c plus tard
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include "Sha256/sha256.h"
#include "Sha256/sha256_utils.h"

#define HASH_HEX_SIZE (SHA256_BLOCK_SIZE * 2 + 1)
#define FEESTX 1 //Frais de transaction (universel)

typedef struct s_UTXO UTXO;

typedef struct s_transaction{
    User* sender;
    User* receiver;
    long int amount;
    //int idKey;
    time_t timestamp;
    char hash[HASH_HEX_SIZE];
	UTXO** input;
	UTXO* output;
} Transaction;

typedef struct s_listTransaction{
    Transaction** tx;
    int size;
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
    return listTx;
}

/**
 * Fonction to create a transaction
 * \param listTx
 * \param sender
 * \param receiver
 * \param amount
 */
void fTransactionU1ToU2(ListTransaction* listTx, User* sender, User* receiver, long int amount) {
	if (fGetUTXOUser(sender) < amount) {
        printf("Impossible transaction : not enough BT.\n");
        return;
    }
	Global* doTx = fInitGlobal();
	global = fRemoveUTXOGlobal(sender, amount, doTx);
    listTx->tx = realloc(listTx->tx, (listTx->size + 1) * sizeof(Transaction));

	Transaction* transaction = NULL;
    transaction->sender = sender;
    transaction->receiver = receiver;
    transaction->amount = amount;
	transaction->timestamp = time(NULL);

	for (int i=0; i<doTx->size; i++) {
		transaction->input[i] = doTx->listUTXO[i];
	}
	fDestroyGlobal(&doTx);
	transaction->output->owner = receiver;
	transaction->output->amount = amount - FEESTX;
	transaction->output->txSource = transaction;
	fCalculateHashTransaction(transaction);
	
	fAddUTXOGlobal(transaction->output);
	listTx->tx[listTx->size] = transaction;
}

/**
 * Fonction to calculate the hash of a transaction
 * \param transaction
 */
void fCalculateHashTransaction(Transaction* tx) {
    char strTx[512];
    if (tx == NULL) {
        return;
    }

    snprintf(strTx, sizeof(strTx), "%s|%s|%ld|%ld",
             fGetUsername(tx->sender),
             fGetUsername(tx->receiver),
             tx->amount,
             tx->timestamp);
    sha256ofString((BYTE *) strTx, tx->hash);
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