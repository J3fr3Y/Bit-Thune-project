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
#include "script.h"
#include "Sha256/sha256.h"
#include "Sha256/sha256_utils.h"
#include <openssl/ssl.h>
#include <openssl/ec.h>
#include <openssl/ecdsa.h>
#include <openssl/obj_mac.h>

#define HASH_HEX_SIZE (SHA256_BLOCK_SIZE * 2 + 1)
#define FEES_TX 10 //Frais de transaction (universel)
#define TX 0
#define CHANGE 1
#define DUP 10
#define EQ 11
#define HASH 12
#define VER 13
#define SIG 14
#define PUBKEY 15
#define HPUBKEY 16

typedef struct s_UTXO UTXO;

typedef struct s_transaction{
    User* sender;
    User* receiver;
    long int amount;
    time_t timestamp;
    char hash[HASH_HEX_SIZE];
	unsigned char * signature;
	unsigned int signatureLength;
	UTXO** input;
	int sizeInput;
	UTXO** output;
	int sizeOutput;
	int type;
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
	ScriptStack* stack;
} UTXO;

typedef struct s_global{
	UTXO** listUTXO;
	int size;
} Global;

typedef struct s_node{
	Transaction* tx;
	NodeTx* next;
} NodeTx;

typedef struct s_bufferTx{
	NodeTx* head;
	NodeTx* tail;
} Buffer;

typedef struct scriptStack_struct{
	unsigned int size;
	ScriptStackElement *top;
} ScriptStack;

Global* global;
/**
 * Fonction to allocate space and initialize a Buffer
 * @returns New buffer @
 */
Buffer* fCreateBuffer(void) {
	Buffer* buffer = malloc(sizeof(Buffer));
	if (buffer == NULL) {
		fprintf(stderr, "Allocation error buffer\n");
		return NULL;
	}
	buffer->head = NULL;
	buffer->tail = NULL;
	return buffer;
}

void fAddTxInBuffer(Buffer* buffer, Transaction* tx) {
	NodeTx* node = malloc(sizeof(NodeTx));
	if (node == NULL) {
		return;
	}
	node->tx = tx;
	node->next = NULL;
	if (buffer->tail) {
	    buffer->tail->next = node;
	} else {
	    buffer->head = node;
	}
	buffer->tail = node;
}

static Transaction* fRemoveTxFromBuffer(Buffer* buf) {
    if (buf->head == NULL) {
		return NULL;
	}
    NodeTx* temp = buf->head;
    Transaction* tx = temp->tx;
    buf->head = temp->next;
    if (buf->head == NULL) {
		buf->tail = NULL;
	}
    free(temp);
    return tx;
}

void fDestroyBuffer(Buffer* buffer) {
	if(buffer == NULL) return;
	/*
	NodeTx * next = NULL;
	for(NodeTx * current = buffer->head; current != NULL ; next = current->next){
		fDestroyTransaction(current->tx);
		free(current);
		current = next;
	}
	*/
	NodeTx * current = buffer->head;
	while(current != NULL){
		NodeTx * next = current->next;
		fDestroyTransaction(current->tx);
		free(current);
		current = next;
	}
	free(buffer);
	buffer = NULL;
}

bool fIsBufferEmpty(Buffer* buffer){
    return buffer->head == NULL;
}

/**
 * Fonction to allocate space and initialize a global list
 * @returns New global list @
 */
Global* fCreateGlobal(void){
   	Global* globalList = malloc(sizeof(Global));
   	if(globalList == NULL){
        perror("Error malloc global");
        exit(EXIT_FAILURE);
    }
   	globalList->listUTXO = NULL;
   	globalList->size = 0;
    return globalList;
}

/**
 * Fonction to initialise the global UTXO list
 * \return global
 */
Global* fInitGlobal(Global* g) {
    if (g == NULL){
        printf("Global initialized.\n");
        g = fCreateGlobal();
    }
    return g;
}

// not sure, temporary fix to use "global" global variable
void fUseGlobal(Global* g){
    global = g;
}

/**
 * Fonction to allocate memory and initalize a Transaction
 * @returns New transaction @
 */
Transaction* fCreateTransaction(void){
    Transaction* transaction = malloc(sizeof(Transaction));
    if (transaction == NULL){
        perror("Error malloc transaction");
        exit(EXIT_FAILURE);
    }
    transaction->sizeInput = 0;
    transaction->sizeOutput = 0;
	transaction->signature = NULL;
	transaction->signatureLength = 0;
    return transaction;
}

/**
 * Fonction to add an UTXO to the global list
 * \param output an Unspend Transaction Output
 * \return global
 */
static Global* fAddUTXOGlobal(UTXO* output) {
	if (global == NULL) {
        fprintf(stderr, "global is NULL\n");
        return NULL;
    }
    UTXO** temp = realloc(global->listUTXO, (global->size + 1) * sizeof(UTXO*));
    if (temp == NULL) {
        fprintf(stderr, "Allocation error in adding an UTXO in the global list\n");
        return global; //Ancien etat
    }

    global->listUTXO = temp;
    global->listUTXO[global->size] = output;
    global->size++;
    return global;
}
/**
 * Fonction to add an UTXO to the global list
 * \param output an Unspend Transaction Output
 * \return global
 */
static Global* fAddUTXOToAGlobal(UTXO* output, Global* globalRes) {
	if (globalRes == NULL) {
        fprintf(stderr, "globalRes is NULL\n");
        return NULL;
    }
    UTXO** temp = realloc(globalRes->listUTXO, (globalRes->size + 1) * sizeof(UTXO*));
    if (temp == NULL) {
        fprintf(stderr, "Allocation error in adding an UTXO in the globalRes list\n");
        return globalRes; //Ancien etat
    }

    globalRes->listUTXO = temp;
    globalRes->listUTXO[globalRes->size] = output;
    globalRes->size++;
    return globalRes;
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

uint8_t* fSignTx(Transaction* txSource, User* owner){
    int             ret_error;
    BIGNUM         *priv_key;
    EC_POINT       *pub_key;
    EC_GROUP       *secp256k1_group;
    char           *pub_key_char, *priv_key_char;
    char            address[34];
    const char     *message = txSource->hash;
    unsigned char   buffer_digest[SHA256_DIGEST_LENGTH];
    uint8_t        *digest;
    uint8_t        *signature;
    uint32_t        signature_len;
    int             verification;
    EC_KEY* key_pair_obj = fGetKeyPair(owner);
    signature_len = ECDSA_size(key_pair_obj); // the signature size depends on the key
    signature     = (uint8_t *) OPENSSL_malloc(signature_len);
    digest        = SHA256((const unsigned char *)message, strlen(message), buffer_digest);
    ret_error     = ECDSA_sign(0, (const uint8_t *)digest, SHA256_DIGEST_LENGTH, signature, &signature_len, key_pair_obj);
    return signature;
}

void fLockUTXO(UTXO* utxo) {
	OpList* opList = fCreateListOp();
	ScriptStack* stack = fGetStackUTXO(utxo);
	User* owner = fGetOwnerUTXO(utxo);
	fAddOperation(opList, SIG, (char*)fSignTx(utxo->txSource, owner));
	fAddOperation(opList, PUBKEY, fGetPublicKey(owner));
	fAddOperation(opList, DUP, "");
	fAddOperation(opList, HASH, "");
	fApplyOperationList(stack, opList);
	fDestroyOpList(opList);
}

bool fIsScriptedUTXO(UTXO* utxo) {
    printf("type pris : %d\n",fGetTypeStack(fGetStackTop(fGetStackUTXO(utxo))));
	return fGetTypeStack(fGetStackTop(fGetStackUTXO(utxo))) == 1;
}

int fTryUnlockUTXO(UTXO* utxo, char* pubKey) {
	OpList* OpList = fCreateListOp();
	char* temp = malloc(HASH_HEX_SIZE); //pas sur
	sha256ofString((BYTE*)pubKey, temp);
	ScriptStack* stack = fGetStackUTXO(utxo);
	ScriptStack* copy = malloc(sizeof(ScriptStack));
	copy->size = stack->size;
	copy->top = fCopyElementStack(stack->top); //Copie trèèès profonde

	fAddOperation(OpList, HPUBKEY, temp);
	fAddOperation(OpList, EQ, "");
	fAddOperation(OpList, VER, "");
	fApplyOperationList(stack, OpList);
	int res = 0;
	if (fGetTypeStack(stack->top) == 1) {
		res = 1;
	} else {
	    fSetStackUTXO(utxo, copy);
		res = 0;
	}
	fDestroyOpList(OpList);
	return res;
}

int fGetNbInput(Transaction* tx) {
	return tx->sizeInput;
}

int fGetNbOutput(Transaction* tx) {
	return tx->sizeOutput;
}

UTXO* fGetUTXOInputIndex(Transaction* tx, int index) {
	return tx->input[index];
}

UTXO* fGetUTXOOutputIndex(Transaction* tx, int index) {
	return tx->output[index];
}

Transaction* fGetTxSource(UTXO* utxo) {
	return utxo->txSource;
}

/**
 * Fonction to get the amount of an UTXO
 * \param out: UTXO
 * \return UTXO amount
 */
long int fGetAmountUTXO(UTXO* out) {
	return out->amount;
}

/**
 * @brief Transaction amount getter
 * \param tx: Transaction
 * \return Transaction amount
 */
long int fGetTxAmount(Transaction *tx){
    return tx->amount;
}

/**
 * UTXO owner getter
 * \param out: UTXO
 * \return Owner : User *
 */
User* fGetOwnerUTXO(UTXO* out) {
	return out->owner;
}

ScriptStack* fGetStackUTXO(UTXO* out) {
	return out->stack;
}

void fSetStackUTXO(UTXO* utxo, ScriptStack* stack) {
	utxo->stack = stack;
}

static void fMakeChange(User* user, long int change, Global* doTx, Buffer* buffer){
    UTXO* out = calloc(1, sizeof(UTXO));
	if (out == NULL) {
		fprintf(stderr, "allocation error in creation of an UTXO of change\n");
		return;
	}
	out->amount = change;
	out->owner = user;
	out->stack = fScriptStackCreate();
	fLockUTXO(out);
	Transaction* tx = fCreateTransaction();
	tx->amount = change;
	tx->input = calloc(doTx->size + 1, sizeof(UTXO *));
	memcpy(tx->input, doTx->listUTXO,doTx->size * sizeof(UTXO *));
	tx->sizeInput = doTx->size;
	tx->output = calloc(2, sizeof(UTXO*));
	tx->output[0] = out;
	tx->sizeOutput += 1;
	tx->sender = user;
	tx->receiver = user;
	tx->timestamp = fGetTimeStamp();
	tx->type = CHANGE;
	out->txSource = tx;
	fCalculateHashTransaction(tx);
	fAddUTXOGlobal(out);
	fAddTxInBuffer(buffer, tx);
}

/**
 * Fonction to free the global UTXO list
 * \param globale: Global UTXO list
 * \return NULL
 *
 */
Global * fDestroyGlobal(Global* globale) {
	if (globale == NULL){
		return NULL;
	}
	/*
	//frees each UTXO
	for(int i = 0; i < globale->size;i++){
		free(globale->listUTXO[i]);
	}*/
	//frees UTXO list
	free(globale->listUTXO);
	//frees Global
	free(globale);
	return NULL;
}

/**
 * Fonction to free the temporary UTXO list only, not the UTXO themselves
 * \param global
 * \return NULL
 */
Global * fDestroyTempGlobalList(Global * global){
	if(global == NULL) return NULL;

	//frees ONLY the UTXO list, not it's content!
	if(global->listUTXO != NULL){
		free(global->listUTXO);

	}
	free(global);
	return NULL;
}

/**
 * Fonction to remove an UTXO from the global list
 * \param user who we remove
 * \param amount
 * \param tempGlobal
 * \param sourceTransaction
 * \return global
 */
static Global* fRemoveUTXOGlobal(Global* doTx, long int change, User* user, Buffer* buffer) {
	int j=0;
	for (int i=0; i<global->size && j<doTx->size; i++) {
		if (global->listUTXO[i] == doTx->listUTXO[j]) {

			for (int k=i; k<global->size-1; k++) {
				global->listUTXO[k] = global->listUTXO[k+1];
			}
			global->listUTXO[global->size-1] = NULL;
			global->size--;
			if (global->size == 0) {
                free(global->listUTXO);
                global->listUTXO = NULL;
			}else{
				UTXO** temp = realloc(global->listUTXO, (global->size) * sizeof(UTXO *));
				if (temp == NULL) {
					fprintf(stderr, "Allocation error in removing an UTXO in the global list\n");
					return global;
				}
				global->listUTXO = temp;
			}

			j++;
			i--;
		}
	}

	if (change > 0) { //Tx vers soit même
		fMakeChange(user, change, doTx, buffer);
	}
	return global;
}

/**
 * Fonction to create a list of transaction
 * \return list of transaction
 */
ListTransaction* fCreateListTransaction(Buffer* buffer) {
    ListTransaction* listTx = malloc(sizeof(ListTransaction));
    if(listTx == NULL){
        perror("Error malloc listTx");
        exit(EXIT_FAILURE);
    }
    listTx->size = 0;
	listTx->capacity = (rand() % 10) + 20; //Entre 20 et 30 transactions dans une liste
	listTx->tx = malloc(listTx->capacity * sizeof(Transaction*));
	for (; buffer->head != NULL&&listTx->size<listTx->capacity; listTx->size++) {
		listTx->tx[listTx->size] = fRemoveTxFromBuffer(buffer);
	}
    return listTx;
}


int compare (const void* a, const void* b){ //Not used
    return ((UTXO*)b)->amount - ((UTXO*)a)->amount;
}

static Global* fGreedy(Global* userGlobal, long int amountTx, long int* change){
    UTXO** users = userGlobal->listUTXO;
    UTXO** lessers = malloc(userGlobal->size*sizeof(UTXO*));
    UTXO** greaters = malloc(userGlobal->size*sizeof(UTXO*));
    Global* res = fCreateGlobal();
    int lessersSize = 0;
    int greatersSize = 0;
    int minGreater = -1;
    int indexMinGreater = -1;
    for (int i = 0; i < userGlobal->size; i++){
        if (users[i]->amount >= amountTx){
            greaters[greatersSize] = users[i];
            // printf("Adding %ld to greaters.\n", users[i]->amount);
            if (minGreater == -1 || minGreater > users[i]->amount){
                minGreater = users[i]->amount;
                indexMinGreater = i;
            }
            greatersSize++;
        } else {
            // printf("Adding %ld to lessers.\n", users[i]->amount);
            lessers[lessersSize] = users[i];
            lessersSize++;
        }
    }
    if (minGreater != -1){
        *change = minGreater - amountTx;
        free(lessers);
        free(greaters);
        fAddUTXOToAGlobal(users[indexMinGreater], res);
        //free(users);
        return res;
    }
    long int accum = 0;
    free(greaters);
    for (int i = 0; i < lessersSize; i++){
        fAddUTXOToAGlobal(lessers[i], res);
        accum += lessers[i]->amount;;
        if (amountTx <= accum){
            *change = accum - amountTx;
            free(lessers);
            // printf("Le change est %ld\n", *change);
            return res;
        }
    }
	free(lessers);
    return NULL;
}


// returns the a global of utxo of a user
Global* fGetUserUTXO(User* user){
    Global* res = fCreateGlobal();
    if (global == NULL){
        return NULL;
    }
	for (int i=0; i<global->size; i++) {
		UTXO* utxo = global->listUTXO[i];
		if (utxo->owner == user) {
			fAddUTXOToAGlobal(global->listUTXO[i], res);
		}
	}
    return res;
}

/**
 * Fonction to create a transaction
 * \param buffer
 * \param sender
 * \param receiver
 * \param amount
 * \return 0 if the transaction is done and -1 else
 */
int fTransactionU1ToU2(Buffer* buffer, User* sender, User* receiver, long int amount) {
	if (strcmp("coinbase", fGetUsername(sender)) != 0 && fGetUTXOUser(sender) < amount) {
        printf("Impossible transaction : %s tried to send %ld but only has %ld.\n", fGetUsername(sender), amount, fGetUTXOUser(sender));
        return -1;
    }
	if (amount < FEES_TX) {
		fprintf(stderr, "The amount is too low\n");
		return -1;
	}

	Transaction* transaction = fCreateTransaction();
	Global* userUTXO = fGetUserUTXO(sender);
	Global* res = NULL;

	if (strcmp(fGetUsername(sender), "coinbase") != 0) {
		long int change = 0;
		res = fGreedy(userUTXO, amount, &change);
		global = fRemoveUTXOGlobal(res, change, sender, buffer);

		transaction->input = calloc(res->size +1, sizeof(UTXO*));
		transaction->sizeInput = res->size;
		if (transaction->input == NULL) {
			fprintf(stderr, "Allocation error input[]\n");
			free(transaction);
			/*
			if(res != NULL && res != userUTXO){
				if(userUTXO != NULL && res->listUTXO == userUTXO->listUTXO)
				res->listUTXO = NULL;
				res = fDestroyTempGlobalList(res);
			}
			//fDestroyTempGlobalList(userUTXO);
			if (userUTXO != NULL) fDestroyTempGlobalList(userUTXO);
			*/
			if (res != NULL && res != userUTXO) {
                if (res->size == 0) res->listUTXO = NULL;
                if (userUTXO != NULL && res->listUTXO == userUTXO->listUTXO) res->listUTXO = NULL;
                fDestroyTempGlobalList(res);
            }
            if (userUTXO != NULL) {
                if (userUTXO->size == 0) userUTXO->listUTXO = NULL;
                fDestroyTempGlobalList(userUTXO);
            }

			return -1;
		}
		/*
		for (int i=0; i<res->size; i++) {
			transaction->input[i] = res->listUTXO[i];
		}*/
		//better than previous for loop xD
		memcpy(transaction->input,res->listUTXO,res->size * sizeof(UTXO *));
	} else {
		transaction->input = NULL;
	}


    transaction->sender = sender;
    transaction->receiver = receiver;
    transaction->amount = amount;

	transaction->output = calloc(2, sizeof(UTXO*)); // repassé à 1
	transaction->sizeOutput = 1;
	if (transaction->output == NULL) {
    	fprintf(stderr, "Allocation error output of transaction\n");
		if (transaction->input != NULL) {
			free(transaction->input);
		}
		free(transaction);
		/*
		if (res != NULL && res != userUTXO) {
            if (userUTXO != NULL && res->listUTXO == userUTXO->listUTXO) res->listUTXO = NULL;
            fDestroyTempGlobalList(res);
        }
		//fDestroyTempGlobalList(userUTXO);
		if(userUTXO != NULL) fDestroyTempGlobalList(userUTXO);
    	*/
		if (res != NULL && res != userUTXO) {
            if (res->size == 0) res->listUTXO = NULL;
            if (userUTXO != NULL && res->listUTXO == userUTXO->listUTXO) res->listUTXO = NULL;
            fDestroyTempGlobalList(res);
        }
        if (userUTXO != NULL) {
            if (userUTXO->size == 0) userUTXO->listUTXO = NULL;
            fDestroyTempGlobalList(userUTXO);
        }
		return -1;
	}
	transaction->output[0] = calloc(1, sizeof(UTXO));
	transaction->sizeOutput = 1;
	if (transaction->output[0] == NULL) {
    	fprintf(stderr, "Allocation error output[0] of transaction\n");
		if (transaction->input != NULL) {
			free(transaction->input);
		}
		free(transaction->output);
		free(transaction);

		//fDestroyTempGlobalList(userUTXO);
		/*
		if (res != NULL && res != userUTXO) {
            if (userUTXO != NULL && res->listUTXO == userUTXO->listUTXO) res->listUTXO = NULL;
            fDestroyTempGlobalList(res);
        }
        if (userUTXO != NULL) fDestroyTempGlobalList(userUTXO);
		*/
		if (res != NULL && res != userUTXO) {
            if (res->size == 0) res->listUTXO = NULL;
            if (userUTXO != NULL && res->listUTXO == userUTXO->listUTXO) res->listUTXO = NULL;
            fDestroyTempGlobalList(res);
        }
        if (userUTXO != NULL) {
            if (userUTXO->size == 0) userUTXO->listUTXO = NULL;
            fDestroyTempGlobalList(userUTXO);
        }
    	return -1;
	}


	transaction->output[0]->txSource = transaction;
	transaction->output[0]->owner = receiver;
	transaction->output[0]->amount = amount - FEES_TX;
	transaction->output[0]->stack = fScriptStackCreate();
	fLockUTXO(transaction->output[0]);
	transaction->timestamp = fGetTimeStamp();
	fAddUTXOGlobal(transaction->output[0]);
	fCalculateHashTransaction(transaction);
	fAddTxInBuffer(buffer, transaction);
	//fDestroyTempGlobalList(userUTXO);
	/*
	if (res != NULL && res != userUTXO) {
        if (userUTXO != NULL && res->listUTXO == userUTXO->listUTXO) {
            res->listUTXO = NULL;
        }
        fDestroyTempGlobalList(res);
    }
	if (userUTXO != NULL) fDestroyTempGlobalList(userUTXO);
	*/
	if (res != NULL && res != userUTXO) {
        if (res->size == 0) res->listUTXO = NULL;
        if (userUTXO != NULL && res->listUTXO == userUTXO->listUTXO) res->listUTXO = NULL;
        fDestroyTempGlobalList(res);
    }

    if (userUTXO != NULL) {
        if (userUTXO->size == 0) userUTXO->listUTXO = NULL;
        fDestroyTempGlobalList(userUTXO);
    }
	return 0;
}

/**
 * Fonction to calculate and print the hash of a transaction
 * \param tx : transaction
 */
void fCalculateHashTransaction(Transaction* tx) {
    char strTx[256];
    if (tx == NULL) {
		fprintf(stderr, "This transaction is NULL\n");
        return;
    }
    snprintf(strTx, sizeof(strTx), "%s|%s|%ld|%ld",
            fGetUsername(tx->sender),
            fGetUsername(tx->receiver),
            tx->amount,
            tx->timestamp);
    sha256ofString((BYTE *) strTx, tx->hash);
}

/*Parameters : a transaction, the hash for the transaction
Fonction : transform the transaction into char* then hash it
Return : nothing*/
static void fHashTransaction(Transaction* tx, char hash[HASH_HEX_SIZE]) {
    char strTx[256];
    snprintf(strTx, sizeof(strTx), "%s|%s|%ld|%ld",
                fGetUsername(tx->sender),
                fGetUsername(tx->receiver),
                tx->amount,
                tx->timestamp);
    sha256ofString((BYTE *)strTx, hash);
    // printf("strTx = %s\n", hash);
}
/**
 * Fonction to calculate the hash of a list of transaction
 * \param listTx: Transactions list
 * \return list of hashed transactions
 */
char* fListTxToListChar(ListTransaction* listTx) {
    char* liste = malloc(listTx->size * HASH_HEX_SIZE);
    for(int i = 0; i < listTx->size; i++) {
        fHashTransaction(listTx->tx[i], &liste[i * HASH_HEX_SIZE]);
    }
    return liste;
}

/**
 * Fonction to get the sender of a transaction
 * \param tx: transaction
 * \return Sender : User *
 */
User* fGetSender(Transaction* tx) {
	return tx->sender;
}

/**
 * Fonction to get the hash of a transaction
 * \param tx: Transaction
 * \return hash transaction
 */
char* fGetHashTx(Transaction* tx) {
	return tx->hash;
}

time_t* fGetTxTimestamp(Transaction* tx){
    return &tx->timestamp;
}

User* fGetTxSender(Transaction* tx){
    return tx->sender;
}

User* fGetTxReceiver(Transaction* tx){
    return tx->receiver;
}

/**
 * @brief Gets a transaction at the given index
 * Fonction to get the transaction at the index
 * \param listTx: Transactions list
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
 * Transaction list size getter
 * \param listTx: Transaction list
 * \return Size of transaction list: int
 */
int fGetListSize(ListTransaction* listTx) {
	return listTx->size;
}

/**
 * Fonction to calculate the difference between the capacity and the size
 * \param listTx: Transaction list
 * \return 0 if capacity == size else the difference
 */
int fIsMaximumReach(ListTransaction* listTx) {
	return listTx->capacity - listTx->size;
}

/**
 * Fonction to free a transaction
 * \param tx: transaction
 */
void fDestroyTransaction(Transaction* tx) {
    if(tx == NULL) return;

	if (tx->output != NULL) {
        for (int i = 0; tx->output[i] != NULL; i++) {
            free(tx->output[i]);
        }
    }
	if(tx->signature != NULL){
		free(tx->signature);
	}

	free(tx->input);
    free(tx->output);
    free(tx);
}

/**
 * Fonction to free a list of transaction
 * \param listTx: Transaction list
 */
void fDestroyListTransaction(ListTransaction* listTx) {
	if(listTx == NULL) return;

	//frees each Transaction
	for (int i=0; i<listTx->size; i++) {
		fDestroyTransaction(listTx->tx[i]);
	}
	//frees tx array
    free(listTx->tx);

	//frees ListTransaction
    free(listTx);
}

/** Function to get the size of a Transaction list
 * \param listTx Transaction List
 * \returns size of the Transaction list
 */
int fGetListTransactionSize(const ListTransaction * listTx){
	return listTx->size;
}

/**
 * Fonction to calculate the moneraty mass
 * \returns Monetary mass
 */
long int fMoneyMass(void){
    long int total = 0;
    for(int i = 0; i < global->size; i++){

        total += global->listUTXO[i]->amount;
    }

    return total;
}

/**
 * Fonction to make make a random transaction, between 2 random users, with a random amount
 * \param userbase
 * \param buffer
 * \param maxAmountRandom
 * \return 0 if random Tx was successful -1 otherwise
 */
int fRandomTx(Userbase * userbase, Buffer * buffer,int maxAmountRandom){
	if(userbase == NULL){
		return -1;
	}

	long int amount = rand() % maxAmountRandom;
	int indexUser1 = rand() % fGetNumberOfUsers(userbase);
	User * user1 = fGetUser(userbase,indexUser1);

	int indexUser2 = rand() % fGetNumberOfUsers(userbase);
	while(indexUser1 == indexUser2){
		indexUser2 = rand() % fGetNumberOfUsers(userbase);
	}
	User * user2 = fGetUser(userbase,indexUser2);
	fTransactionU1ToU2(buffer,user1,user2, amount);
	return 0;
}

Global* fGetUserUTXOList(User* user){
    Global* list = fCreateGlobal();
    for (int i = 0; i < global->size; i++){
        if (global->listUTXO[i]->owner == user){
            fAddUTXOToAGlobal(global->listUTXO[i], list);
        }
    }
    return list;
}

int fGetGlobalSize(Global* global){
    return global->size;
}

void fPrintUTXO(UTXO* utxo){
    printf("Owner : %s of %ld from %s\n", fGetUsername(utxo->owner), utxo->amount, utxo->txSource->hash);
}

UTXO* fGetUTXOFromSpecificGlobal(Global* global, int index){
    return global->listUTXO[index];
}


/**
 * \brief Fonction to sign a transaction
 * \param tx: Transaction to sign
 * \return true is signature was done correctly, else returns false
 */
bool fSignTransaction(Transaction *tx){
	EC_KEY * key = NULL;
	unsigned int signatureLength = 0;
	unsigned char * signature = NULL;

	if(tx == NULL || tx->sender == NULL){
		return false;
	}

	if(tx->hash[0] == '\0'){
		fCalculateHashTransaction(tx);
	}

	key = fGetKeyPair(tx->sender);
	if(key == NULL){
		return false;
	}

	//allocate space for ECDSA signature
	signature = malloc(ECDSA_size(key));
	if(signature == NULL){
		return false;
	}

	if(ECDSA_sign(0,(const unsigned char *) tx->hash,strlen(tx->hash), signature, &signatureLength, key) != 1){
		free(signature);
		return false;
	}

	tx->signature = signature;
	tx->signatureLength = signatureLength;
	return true;
}

void fDemoWalletByAddress(char* address, Userbase* userbase) {
	int nb = fGetNumberOfUsers(userbase);
	int cond = 0;
	int indexUser = 0;
	for (int i=0; i<nb && cond==0; i++) {
		if (strcmp(fGetUserAdress(fGetUser(userbase, i)), address)) {
			cond = 1;
			indexUser = i;
		}
	}
	if (cond == 0) {
		fprintf(stderr, "Cette adresse n'existe pas\n");
		return;
	}
	long int montant = 0;
	char* pubKey = fGetPublicKey(fGetUser(userbase, indexUser));
	for (int k=0; k<global->size; k++) {
		UTXO* utxo = global->listUTXO[k];
		int res = fTryUnlockUTXO(utxo, pubKey);
		if (res){
    		fPrintStackState(utxo->stack); //Flashlight !!!
    		if (fIsScriptedUTXO(utxo)) {
    			montant += utxo->amount;
    			fLockUTXO(utxo);
    		}
		}
	}
	printf("L'adresse [%s] contient actuellement %ld BT\n", address, montant);
}
