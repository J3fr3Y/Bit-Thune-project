#ifndef __WALLET__
#define __WALLET__

typedef struct s_user User;
typedef struct s_wallet Wallet;
void fRemoveAmountWallet(Wallet* wallet, int amount);
Wallet* fGetWalletFromUser(User* user);
int fGetWalletValue(User* user);
void fAddAmountWallet(Wallet* wallet, int amount);

void fDestroyWallet(Wallet* wallet);
#endif
