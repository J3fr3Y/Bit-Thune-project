#ifndef __USER__
#define __USER__
#include "wallet.h"
#include <openssl/ec.h>
typedef struct s_user User;
typedef struct s_userbase Userbase;
int fGetNumberOfUsers(Userbase* userbase);
char* fGetUsername(User* user);
Userbase* fCreateUserbase(int numberOfUsers);
User* fCreateCoinbase(void);
void fViewUserbase(Userbase* userbase);
Wallet* fGetWalletFromUser(User* user);
char* fGetPublicKey(User* user);
char* fGetPrivateKey(User* user);
char* fGetUserAdress(User* user);
EC_KEY* fGetKeyPair(User* user);
void fDestroyUserbase(Userbase* userbase);
void fDestroyUser(User* user);
void fViewDetailedUserbase(Userbase* userbase);
#endif
