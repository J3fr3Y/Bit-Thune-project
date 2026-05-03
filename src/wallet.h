#ifndef __WALLET__
#define __WALLET__

typedef struct s_user User;
typedef struct s_wallet Wallet;
Wallet* fCreateWallet(User* user);
long int fGetAmountWallet(Wallet* wallet);
void fDestroyWallet(Wallet* wallet);
#endif
