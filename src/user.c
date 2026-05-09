#include "blockchain.h"
#include "stdio.h"
#include "stdlib.h"
#include "transaction.h"
#include "wallet.h"
#define USER_NAME_SIZE 16

typedef struct s_user{
    //int publicKey;
    //int privateKey;
    char* nom;
    Wallet* wallet;
} User;

typedef struct s_userbase {
    User* users;
    int numberOfUsers;
} Userbase;
/**
 * @brief Creates the Coinbase
 * Fonction to allocate memory for a special user, the coinbase.
 * 
 * \return Coinbase user @
 */
User * fCreateCoinbase(void){
    User * coinbase = malloc(sizeof(User));
    if(coinbase == NULL){
        perror("Error malloc coinbase");
        exit(EXIT_FAILURE);
    }
    coinbase->nom = malloc(sizeof(char)*USER_NAME_SIZE);
    if(coinbase->nom == NULL){
        perror("Error malloc coinbase name");
        free(coinbase);
        exit(EXIT_FAILURE);
    }
    snprintf(coinbase->nom,USER_NAME_SIZE,"%s","coinbase");
    coinbase->wallet = fCreateWallet(coinbase);

    return coinbase;
}

/**
 * Allocates an array of users, intialize it and returns it.
 */
Userbase* fCreateUserbase(int numberOfUsers){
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
        users[i].nom = malloc(sizeof(char)*USER_NAME_SIZE);
        snprintf(users[i].nom,USER_NAME_SIZE,"user%d",i);
        userbase->users[i].wallet = fCreateWallet(&userbase->users[i]);
    }
    return userbase;
}

void fDestroyUserContent(User * user){
    if(user != NULL){
        if(user->nom != NULL){
            free(user->nom);
            user->nom = NULL;
        }
        fDestroyWallet(user->wallet);
    }
}

void fDestroyUser(User* user){
    if (user != NULL){
        //free(user->nom);
        //fDestroyWallet(user->wallet);
        fDestroyUserContent(user);
        free(user);
    }
}

void fDestroyUserbase(Userbase* userbase){
    if (userbase == NULL) {
        return;
    }
    for (int i = 0; i < userbase->numberOfUsers; i++){
        fDestroyUserContent(&(userbase->users[i]));
    }
    free(userbase->users);
    free(userbase);
}

int fGetNumberOfUsers(Userbase* userbase){
    return userbase->numberOfUsers;
}

User* fGetUser(Userbase* userbase, int userId){
    if (userId < (userbase->numberOfUsers)-1 && userId < 0){
        perror("Error userId");
        exit(EXIT_FAILURE);
    }
    return &userbase->users[userId];
}

char* fGetUsername(User* user){
    if (user == NULL){
        return NULL;
    }
    return user->nom;
}

Wallet* fGetWalletFromUser(User* user){
    return user->wallet;
}

/**
 * Prints the username and amount of the wallet of each users in the provided userbased
 */
void fViewUserbase(Userbase* userbase){
    for (int i = 0; i < userbase->numberOfUsers; i++){
        printf("User : %s, %ld BT\n", userbase->users[i].nom, fGetUTXOUser(&userbase->users[i]));
    }
}

void fViewDetailedUserbase(Userbase* userbase){
    for (int i = 0; i < userbase->numberOfUsers; i++){
        printf("%s has %ld BT\n", fGetUsername(&userbase->users[i]), fGetUTXOUser(&userbase->users[i]));
        Global* list = fGetUserUTXOList(&userbase->users[i]);
        for (int j = 0; j < fGetGlobalSize(list); j++){
            fPrintUTXO(fGetUTXOFromSpecificGlobal(list, j));
        }
        fDestroyTempGlobalList(list);
    }
}
