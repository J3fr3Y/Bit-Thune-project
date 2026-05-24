#include "Sha256/sha256.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Sha256/sha256_utils.h"
#include <stdbool.h>
#include "blockchain.h"
#include "user.h"
#include "transaction.h"
#include "wallet.h"
#include <time.h>
#define HASH_HEX_SIZE (SHA256_BLOCK_SIZE * 2 + 1)
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <openssl/sha.h>
#include <openssl/ec.h>
#include <openssl/ecdsa.h>
#include <openssl/bn.h>
#include <openssl/obj_mac.h>
#include <openssl/ripemd.h>
#include "Jordaney/base58-code-decode.h"

#define nullptr NULL

void hex_string2int_array(byte * hex_string,uint8_t tab[33]){
  char sub[3];
  int j = 0; // for int tab
  for (int i = 0 ;i<65;i=i+2){
    // Extract substring of length 2 using strncpy
    strncpy(sub,(char *)hex_string + i, 2);
    sub[2] = '\0'; // Null terminate the substring
    tab[j] = (int)strtol(sub, NULL, 16); // convert ascii hex to binary
    j++;
  }
}

void calc_address(char address[],char * pub_key_char){
  unsigned char rmd[5 + RIPEMD160_DIGEST_LENGTH];
  uint8_t pub_key_int[33] = {0};
  hex_string2int_array(pub_key_char,pub_key_int);
  rmd[0] = 0; // adresse réseau

  RIPEMD160(SHA256((byte *)pub_key_int, 33, 0), SHA256_DIGEST_LENGTH, rmd + 1);
  memcpy(rmd + 21, SHA256(SHA256(rmd, 21, 0), SHA256_DIGEST_LENGTH, 0), 4);
  base58_encode(rmd, 25, address, 34);

  /* Count the number of 1s at the beginning of the address */
  int n = 0;
  for (n = 0; address[n] == '1'; n++);

  /* Do we need to remove any 1s? */
  if (n > 1) {
/* Move the memory so that the address begins at the final 1 */
      memmove(address, address + (n-1), 34-(n-1));

      /* Force the address to finish at the correct length */
      address[34-(n-1)] = '\0';
  }
    //printf("Address: %s\n\n", address);
}
/*Parameters : hashed transaction 1, hashed transaction 2, result of combine
Fonction : combine the 2 hashs to stock it in the result
Return : nothing*/
static void fCombine2Hash(char h1[32], char h2[32], char res[HASH_HEX_SIZE]) {
    char* combiner = malloc(sizeof(char)*HASH_HEX_SIZE);
    if (combiner == NULL){
        perror("Error malloc combiner");
        exit(EXIT_FAILURE);
    }
    memcpy(combiner, h1, 32);
    memcpy(combiner+32, h2, 32);
    sha256ofString((BYTE*)combiner, res);
    free(combiner);
}

/**
 * Transaction from coinbase to each user
 * \param blockchain
 * \param coinbase
 * \param userbase list of users
 * \param amount money given to each user
 * \param buffer
 * \return Boolean to check if Helicopter money worked as expected
*/
bool fHelicopterMoney(Blockchain* blockchain,User * coinbase, Userbase * userbase,long int amount, Buffer* buffer){
    if(blockchain == NULL || coinbase == NULL || userbase == NULL){
        return false;
    }

    for (int i = 0; i <fGetNumberOfUsers(userbase) ; i++){
        User* receiver = fGetUser(userbase, i);

        //update of wallets
        //every users receives the inital money
        fTransactionU1ToU2(buffer, coinbase, receiver, amount);
        // fAddAmountWallet(fGetWalletFromUser(receiver),amount);
        }
    if (!fMine(blockchain, userbase, amount, buffer, coinbase)){
        perror("Mining went wrong");
        exit(EXIT_FAILURE);
    }
    return true;
}

/*Parameters : a list of transactions
Fonction : build the merkle tree of the list
Sortie : the merkle tree*/
char* fMerkleTreeOld(ListTransaction* listeTx) {
    char* liste = (char*)fListTxToListChar(listeTx);
    int t = fGetListSize(listeTx);
    while(t > 1) {
        int newT = (t+1)/2;
        char* newListe = malloc(newT*32);
        for(int i = 0; i < t; i += 2) {
            char* h1 = &liste[i*32];
            char* h2;
            if (i+1 < t) {
                h2 = &liste[(i+1)*32];
            } else {
                h2 = h1;
            }
            fCombine2Hash(h1, h2, &newListe[(i/2)*32]);
        }
        free(liste);
        liste = newListe;
        t = newT;
    }
    return liste;
}

char* fMerkleTreeAuxiliary(char* hashList, int sizeOfHashlist){
    // printf("size : %d\n", sizeOfHashlist);
    if (sizeOfHashlist <= 1){
        char* hash = malloc(sizeof(char)*HASH_HEX_SIZE);
        strcpy(hash, &hashList[0]);
        free(hashList);
        return hash;
    } else {
        for (int i = 0; i < sizeOfHashlist-1; i+= 2){
            char* temp = malloc(sizeof(char)*(HASH_HEX_SIZE*2+1)); // deux hash collés
            if (temp == NULL) {
                fprintf(stderr, "Allocation error in concat Merkle Tree");
                return "";
            }
            temp[HASH_HEX_SIZE*2] = '\0';
            if (i+1 > sizeOfHashlist){
                int index = i*HASH_HEX_SIZE;
                // printf("Impair) H1 : %s, H2 : %s\n", &hashList[index], &hashList[index]);
                strcpy(temp,&hashList[index]);
                strcat(temp, &hashList[index]);
                sha256ofString((BYTE*)temp, &hashList[index]);
                // printf("result : %s\n", &hashList[index]);
            } else {
                int index = i*HASH_HEX_SIZE;
                // printf("Pair) H1 : %s, H2 : %s\n", &hashList[index], &hashList[index+HASH_HEX_SIZE]);
                strcpy(temp, &hashList[index]);
                strcat(temp, &hashList[index+HASH_HEX_SIZE]); //PROBLEM HERE
                sha256ofString((BYTE*)temp, &hashList[index]);
                // printf("result : %s\n", &hashList[index]);
            }
            free(temp);
        }
        return fMerkleTreeAuxiliary(hashList, sizeOfHashlist/2);
    }
}

char* fMerkleTree(ListTransaction* listeTx){
    char* hashList = fListTxToListChar(listeTx);
    int sizeOfHashList = fGetListSize(listeTx);
    if (sizeOfHashList == 0){
        char* hashvoid = malloc(sizeof(char)*HASH_HEX_SIZE);
        if (hashvoid == NULL) {
            fprintf(stderr, "Allocation error of hashvoid\n");
            return "";
        }
        for (int i = 0; i <HASH_HEX_SIZE-1; i++){
            hashvoid[i] = '0';
        }
        hashvoid[HASH_HEX_SIZE-1] = '\0';
        free(hashList);
        return hashvoid;
    }
    return fMerkleTreeAuxiliary(hashList, sizeOfHashList);
}


/*Parameters : a hash
Fonction : show the hash in the terminal
Return : nothing*/
void fPrintHash(BYTE hash[32]) {
    for (int i = 0; i < 32; i++) {
        printf("%02x", hash[i]);
    }
    printf("\n");
}

/** @brief Picks a random miner.
 * Miner is picked between the users in the User base
 * \param userbase Liste of Users
 * \return The miner picked or NULL in case of error
*/
User* fPickMiner(Userbase* userbase){
    if (fGetNumberOfUsers(userbase) <= 0) {
        return NULL;
    }
    int indexMineur = rand() % fGetNumberOfUsers(userbase);
    User * miner = fGetUser(userbase, indexMineur);
    return miner;
}

/** Fonction pour calculer le hashcode du block
 * \param bloc Bloc dont on veut calculer son hashcode
 * \param hashRes hashcode resultant
*/
void fCalculateHashcode(Block * bloc, char hashRes[SHA256_BLOCK_SIZE * 2 + 1]){
   //buffer pour stocker les donnees du bloc
   char donneesBloc[1024];

   if (bloc == NULL || hashRes == NULL) {
       return;
   }

   snprintf(donneesBloc,sizeof(donneesBloc),"%s|%s|%ld|%u",
       fGetBlockPrevHash(bloc),
       fGetBlockMerkleTree(bloc),
       fGetBlockTimestamp(bloc),
       fGetBlockNonce(bloc));

   sha256ofString((BYTE *) donneesBloc, hashRes);

}
/**
 * @brief TimeStamp getter
 * \return TimeStamp
 */
time_t fGetTimeStamp(void) {
    time_t ltime;
    time(&ltime);
    return ltime;
}
