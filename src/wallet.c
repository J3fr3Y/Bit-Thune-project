#include "user.h"
#include <stdlib.h>
#include <stdio.h>

typedef struct s_wallet{
    User* user;
    unsigned int amount;
} Wallet;

/**
 * Creates a wallet linked to the specified user and with a specified amount of BT
 * @param[in] user, amount
 * @param[out] wallet
 */
Wallet* fCreateWallet(User* user, int amount){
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
void fRemoveAmountWallet(Wallet* wallet, int amount){
    wallet->amount -= amount;
}

int fGetWalletValue(User* user){
    if (user == NULL){
        perror("Error user null");
        exit(EXIT_FAILURE);
    }
    return fGetWalletFromUser(user)->amount;
}
