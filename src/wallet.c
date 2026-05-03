#include "user.h"
#include "transaction.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

typedef struct s_wallet{
    User* user;
    unsigned int amount;
} Wallet;

/**
 * Creates a wallet linked to the specified user and with a specified amount of BT
 * @param[in] user, amount
 * @param[out] wallet
 */
Wallet* fCreateWallet(User* user){
    Wallet* wallet = malloc(sizeof(Wallet));
    if (wallet == NULL){
        perror("Error malloc wallet");
        exit(EXIT_FAILURE);
    }
    if (strcmp(fGetUsername(user), "coinbase")){
        wallet->amount = -1;
    } else {
        wallet->amount = fGetUTXOUser(user);
    }
    wallet->user = user;
    return wallet;
}

long int fGetAmountWallet(Wallet* wallet){
    if (!strcmp(fGetUsername(wallet->user), "coinbase")){
        wallet->amount = fGetUTXOUser(wallet->user);
    }
    return wallet->amount;
}

/**
 * Frees the wallet
 */
void fDestroyWallet(Wallet* wallet){
    free(wallet);
}
