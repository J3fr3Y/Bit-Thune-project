#include "blockchain.h"
#include "stdio.h"
#include "stdlib.h"
#include "transaction.h"
#include "wallet.h"
#include "utils.h"
#include <openssl/ec.h>
#include <openssl/ecdsa.h>
#include <openssl/bn.h>
#include <openssl/obj_mac.h>
#include <openssl/ripemd.h>
#define USER_NAME_SIZE 16

typedef struct s_user{
    char* publicKey;
    char* privateKey;
    EC_KEY* key_pair;
    char* address;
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
    coinbase->key_pair = EC_KEY_new_by_curve_name(NID_secp256k1);
    EC_KEY_generate_key(coinbase->key_pair);

    coinbase->privateKey = BN_bn2hex((BIGNUM *)EC_KEY_get0_private_key(coinbase->key_pair));
    EC_POINT* tempPub = (EC_POINT *)EC_KEY_get0_public_key(coinbase->key_pair);

    EC_GROUP* secp256k1_group = EC_GROUP_new_by_curve_name(NID_secp256k1);
    coinbase->publicKey = EC_POINT_point2hex(secp256k1_group, tempPub, POINT_CONVERSION_COMPRESSED, NULL);

    EC_GROUP_free(secp256k1_group);

    // generate address
    coinbase->address = malloc(sizeof(char)*35); // from test->c
    calc_address(coinbase->address, coinbase->publicKey);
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
        //useless ? we will use addresses
        users[i].nom = malloc(sizeof(char)*USER_NAME_SIZE);
        snprintf(users[i].nom,USER_NAME_SIZE,"user%d",i);
        userbase->users[i].wallet = fCreateWallet(&userbase->users[i]);
        //key_pair
        users[i].key_pair = EC_KEY_new_by_curve_name(NID_secp256k1);
        EC_KEY_generate_key(users[i].key_pair);

        users[i].privateKey = BN_bn2hex((BIGNUM *)EC_KEY_get0_private_key(users[i].key_pair));
        EC_POINT* tempPub = (EC_POINT *)EC_KEY_get0_public_key(users[i].key_pair);

        EC_GROUP* secp256k1_group = EC_GROUP_new_by_curve_name(NID_secp256k1);
        users[i].publicKey = EC_POINT_point2hex(secp256k1_group, tempPub, POINT_CONVERSION_COMPRESSED, NULL);

        EC_GROUP_free(secp256k1_group);

        // generate address
        users[i].address = malloc(sizeof(char)*35); // from test.c
        calc_address(users[i].address, users[i].publicKey);
    }
    return userbase;
}

void fDestroyUserContent(User * user){
    if(user != NULL){
        if(user->nom != NULL){
            free(user->nom);
            user->nom = NULL;
        }
        if(user->address != NULL){
            free(user->address);
            user->address = NULL;
        }
        if(user->key_pair != NULL){
            EC_KEY_free(user->key_pair);
            user->key_pair = NULL;
        }
        if(user->publicKey != NULL){
            free(user->publicKey);
            user->publicKey = NULL;
        }
        if(user->privateKey != NULL){
            free(user->privateKey);
            user->privateKey = NULL;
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

char* fGetPublicKey(User* user) {
    return user->publicKey;
}

char* fGetPrivateKey(User* user) {
    return user->privateKey;
}

/**
 * Returns user's address
 */
char* fGetUserAdress(User* user){
    if (user == NULL){
        return NULL;
    }
    return user->address;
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
        printf("User : %s, %ld BT\n", fGetUserAdress(&userbase->users[i]), fGetUTXOUser(&userbase->users[i]));
    }
}

/**
 * Prints each user of the userbase with the total value of UTXOs and the detail of each UTXO.
 */
void fViewDetailedUserbase(Userbase* userbase){
    for (int i = 0; i < userbase->numberOfUsers; i++){
        printf("-----------------\n");
        printf("%s has %ld BT\n", fGetUserAdress(&userbase->users[i]), fGetUTXOUser(&userbase->users[i]));
        Global* list = fGetUserUTXOList(&userbase->users[i]);
        for (int j = 0; j < fGetGlobalSize(list); j++){
            fPrintUTXO(fGetUTXOFromSpecificGlobal(list, j));
        }
        fDestroyTempGlobalList(list);
    }
}


/**
 * \brief Getter for the EC keypair of a given user
 * \param user
 *
 */
EC_KEY * fGetKeyPair(User * user){
    if(user == NULL){
        return NULL;
    }
    return user->key_pair;
}
