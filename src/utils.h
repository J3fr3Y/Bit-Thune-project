#ifndef __UTILS__
#define __UTILS__
#include "user.h"
#include "transaction.h"
#include "blockchain.h"
#include <stdint.h>
typedef unsigned char byte;
char* fMerkleTree(ListTransaction* listeTx);
User* fPickMiner(Userbase* userbase);
time_t fGetTimeStamp(void);
bool fHelicopterMoney(Blockchain* blockchain,User * coinbase, Userbase * userbase,long int amount, Buffer* buffer);
void hex_string2int_array(byte * hex_string,uint8_t tab[33]);
void calc_address(char address[],char * pub_key_char);
#endif
