#include "blockchain.h"
#include "transaction.h"
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdbool.h>
#include "utils.h"
#include "Sha256/sha256_utils.h"
#include "wallet.h"

#define HASH_HEX_SIZE (SHA256_BLOCK_SIZE * 2 + 1)

typedef struct s_block {
    char hash[HASH_HEX_SIZE];
    char prevHash[HASH_HEX_SIZE];
    char merkleTree[HASH_HEX_SIZE];
    time_t timestamp;
    unsigned int nonce;
    Block* next;
    ListTransaction * txList;
} Block;

typedef struct s_blockchain{
    Block* genesis;
    unsigned int size;
    unsigned int difficulty;
    long int initialReward;
} Blockchain;

void fDestroyBlock(Block* block){
    if (block != NULL){
        fDestroyListTransaction(block->txList);
        free(block);
    }
}

void fDestroyBlockchain(Blockchain* blockchain){
    Block* current = blockchain->genesis;
    Block* next;
    while (current != NULL){
        next = current->next;
        fDestroyBlock(current);
        current = next;
    }
    free(blockchain);
}

void fPrintBlocksOfBlockchain(Blockchain* blockchain){
    Block* current = blockchain->genesis;
    while (current != NULL){
        printf("Block (%s) créé à %ld\nHash précédent : %s\n", current->hash, current->timestamp, current->prevHash);
        for (int i = 0; i < fGetListSize(current->txList); i++){
            Transaction* currentTx = fGetTxInList(current->txList, i);
            printf("%s a envoyé %ld BT à %s (%s)\n", fGetUsername(fGetTxSender(currentTx)), fGetTxAmount(currentTx), fGetUsername(fGetTxReceiver(currentTx)), fGetHashTx(currentTx));

        }
        printf("-------------------\n");
        current = current->next;
    }
}

/**
 * Function that returns the last block added to the blockchain
 * \param blockchain
 * \return Latest block of the blockchain
 */

Block* fGetLatestBlock(Blockchain * blockchain){

    if (blockchain == NULL){
        return NULL;
    }
    Block* block = blockchain->genesis;
    if (block == NULL){
        return NULL;
    }
    while (block->next != NULL){
        block = block->next;
    }
    return block;
}

char* fGetBlockPrevHash(Block* block){
    return block->prevHash;
}

char* fGetBlockMerkleTree(Block* block){
    return block->merkleTree;
}

time_t fGetBlockTimestamp(Block* block){
    return block->timestamp;
}

unsigned int fGetBlockNonce(Block* block){
    return block->nonce;
}

/** Fonction that creates and initializes it and new block
 * \returns New empty block
*/
Block* fCreateBlock(Buffer* buffer){
    Block * block = malloc(sizeof(Block));
    if (block == NULL){
        perror("Error malloc block");
        exit(EXIT_FAILURE);
    }

    block->hash[0] = '\0';
    block->prevHash[0] = '\0';
    block->merkleTree[0] = '\0';
    block->timestamp = time(NULL);
    block->nonce = 0;
    block->next = NULL;
    block->txList = fCreateListTransaction(buffer);
    return block;
}

void fAddToBlockchain(Blockchain* blockchain, Block* block){
    Block* latest = fGetLatestBlock(blockchain);
    latest->next = block;
}

char* fGetHashBlock(Block* block){
    char strBlock[256];
    char* strBlockFinal = malloc(256*sizeof(char));
    snprintf(strBlock, sizeof(strBlock), "%s%d%s%ld%s", (char*)block->next, block->nonce, block->prevHash, block->timestamp, block->merkleTree);
    sha256ofString((BYTE*)strBlock, strBlockFinal);
    return strBlockFinal;
}

char* fHashBlock(Block* block) {
    char strBlock[256];
    snprintf(strBlock, sizeof(strBlock), "%s%d%s%ld%s", (char*)block->next, block->nonce, block->prevHash, block->timestamp, block->merkleTree);
    sha256ofString((BYTE*)strBlock, block->hash);
    return block->hash;
}

bool fMine(Blockchain* blockchain, Userbase* userbase, int amount, Buffer* buffer, User* coinbase){
    User* miner = fPickMiner(userbase);
    Block* latestBlock = fGetLatestBlock(blockchain);
    Block* newBlock = fCreateBlock(buffer);
    char* merkleBin = NULL;

    if (miner == NULL){
        fDestroyBlock(newBlock);
        return false;
    }
    if (latestBlock == NULL){
        fDestroyBlock(newBlock);
        return false;
    }
    if (newBlock == NULL){
        fDestroyBlock(newBlock);
        fDestroyBlock(latestBlock);
        return false;
    }

    newBlock->txList = fCreateListTransaction(buffer);
    strcpy(newBlock->prevHash,latestBlock->hash);

    //coinbase rewards the miner
    fTransactionU1ToU2(buffer,coinbase,miner,amount);
    merkleBin = fMerkleTree(newBlock->txList);
    if (merkleBin == NULL){
        fDestroyBlock(newBlock);
        fDestroyBlock(latestBlock);
        return false;
    }

    sha256ofString((BYTE*)merkleBin, newBlock->merkleTree);
    free(merkleBin);

    //Mine the new bloc
    if(!fMinerBloc(newBlock,blockchain)){
        fDestroyBlock(newBlock);
        fDestroyBlock(latestBlock);
        return false;
    }

    //add new block to the blockchain
    latestBlock->next = newBlock;
    blockchain->size++;

    // printf("%s reçoit %d BT de %s\n",fGetUsername(miner),amount,"coinbase");
    return true;
}

/**
 * Allocates the genesis block, initialize it then returns it.
 * \returns The Genesis block
 */
Block* fCreateGenesis(User * coinbase, Buffer* buffer) {
    Block* genesis = fCreateBlock(buffer);
    genesis->timestamp = time(NULL);
    genesis->nonce = 0;

    /* prevHash of genesis is 0
    Since prevHash is an array of 64 HEX values,
    we have to initialize it to 64 * '0'
    */
    for(int i = 0; i < HASH_HEX_SIZE - 1; i++){
        genesis->prevHash[i] = '0';
    }
    genesis->prevHash[HASH_HEX_SIZE - 1] = '\0';

    ListTransaction * newList = fCreateListTransaction(buffer);
    fTransactionU1ToU2(buffer, coinbase, coinbase, 0);
    genesis->txList = newList;

    char* merkleBin = fMerkleTree(newList);
    if(merkleBin == NULL){
        perror("Error merkle tree root");
        exit(EXIT_FAILURE);
    }

    //Conversion of the merkle tree root from Binary to Hex
    //sha256ofString((BYTE *) merkleBin, genesis->merkleTree);

    //free the memory allocated for the binary merkle root
    free(merkleBin);

    fCalculateHashcode(genesis,genesis->hash);

    return genesis;
}

/**
 * Allocates the blockchain block, intialize it and returns it.
 * \param difficulty
 * \param initialreward Reward to be given initially to each user
 * \param genesis
 * \returns The blockchain
 */
Blockchain* fCreateBlockchain(int difficulty, int initialreward, Block* genesis){
    Blockchain* blockchain = malloc(sizeof(Blockchain));
    if (blockchain == NULL){
        perror("Error malloc blockchain");
        exit(EXIT_FAILURE);
    }
    blockchain->difficulty = difficulty;
    blockchain->initialReward = initialreward;
    blockchain->genesis = genesis;
    blockchain->size = 1; // 1 because we have the genesis;
    return blockchain;
}

int fVerifyBlockChain(Blockchain* bc) {
    if (bc == NULL){
        printf("1\n");
         return 1;
    }
    if (bc->size == 0) {
        printf("2\n");
        return 2;
    }
    char* hNull = "\0";
    if (bc->genesis->prevHash == hNull) { //If the genesis has a previous
        printf("3\n");
        return 3;
    }
    Block* cur = bc->genesis->next;
    Block* prev = bc->genesis;
    unsigned int size = 1; //1 for the genesis
    while (cur != NULL) { //Verifying of the right build of the blockchain
        if (strcmp(cur->prevHash, prev->hash) != 0) { //If the prevHash isn't the hash on the prev
            printf("Expected : %s, got : %s | ", cur->prevHash, prev->hash);
            printf("4\n");
            return 4;
        }
        for (unsigned int i=0; i<bc->difficulty; i++) {
            if (cur->hash[i] != '0') { //If the difficulty does not match with the hash
         printf("5\n");
                return 5;
            }
        }
        if (cur->timestamp < prev->timestamp) { //If the current block is younger than the previous
                   printf("6\n");
            return 6;

        }
        char hash[65];
        fCalculateHashcode(cur, hash);
        if (strcmp(cur->hash, hash) != 0) { //If the block has his right hash
                printf("%s expected %s\n", cur->hash, fGetHashBlock(cur));
                printf("7\n");
            return 7;
        }
        if (strcmp(fMerkleTree(cur->txList), cur->merkleTree) == 0) { //If the just built merkle tree is different
                    printf("8\n");
            return 8;
        }
        prev = cur;
        cur = cur->next;
        size++;
    }
    if (size != bc->size) { //If the size of the blockchain is wrong
         printf("9\n");
         printf("%u expected, got %u \n", bc->size, size);
        return 9;
    }
    printf("That blockchain is perfect !\n");
    return 0;
}

/** Fonction qui verifie le critère "difficulté" du bloc
 * \param bloc Bloc de la blockchain
 * \param blockchain Diffuculté de la blockchain
 * \return Indique si le bloc respecte bien le critère de "difficulté"
 */

 bool fVerifyDifficulty(const Block* block, const Blockchain *blockchain){
    if (block == NULL || blockchain == NULL) {
        return false;
    }
    //on verifie si le hash du bloc commence par '0' * difficultes
    char firstDigits[blockchain->difficulty+1];
    char expected[blockchain->difficulty+1];

    for (unsigned int i = 0; i < blockchain->difficulty; i++) {
        expected[i] = '0';
    }
    expected[blockchain->difficulty] = '\0';
    strncpy(firstDigits, block->hash, blockchain->difficulty);
    firstDigits[blockchain->difficulty] = '\0';
    if (strcmp(expected, firstDigits) != 0){
        return false;
    }
    return true;
 }
 /** Fonction qui fait le minage d'un bloc
  * \param bloc Bloc de la Blockchain a miner
  * \return Indique si le minage du bloc a été réalisé
 */

 bool fMinerBloc(Block * bloc, const Blockchain * blockchain){
     if(bloc == NULL || blockchain == NULL){
         return false;
     }

     //on initialise la nonce du bloc a 0
     bloc->nonce = 0;

     bloc->timestamp = fGetTimeStamp();

     //premier calcul de la nonce
     fCalculateHashcode(bloc,bloc->hash);
     while(!fVerifyDifficulty(bloc,blockchain)){
         bloc->nonce++;
         //on recalcule le hash du bloc
         fCalculateHashcode(bloc,bloc->hash);
     }
     return true;
 }

bool fCreateJson(Blockchain* bc) {
    FILE* f = fopen("blockchain.json", "w");
    if (f == NULL) {
        perror("Failed to open the file");
        return false;
    }
    fprintf(f, "{\n");
    fprintf(f, "\"Name\": \"Bit Thune\",\n");
    fprintf(f, "\"Money supply\": %ld,\n", bc->initialReward * bc->size);
    fprintf(f, "\"blockchain\":{\n");
    fprintf(f, "\"Difficulty\": %u,\n", bc->difficulty);
    fprintf(f, "\"Nb blocks\": %u,\n", bc->size);
    fprintf(f, "\"Actual reward\": %ld,\n", bc->initialReward);
    fprintf(f, "\"blocks\":[\n");

    Block* cur = bc->genesis;
    int blockIndex = bc->size - 1;
    while(cur != NULL) {
        char* date = ctime(&cur->timestamp);
        date[strcspn(date, "\n")] = 0;
        fprintf(f, "{\n");
        fprintf(f, "\"index\": %d,\n", blockIndex--);
        fprintf(f, "\"time stamp\": \"%s\",\n", date);
        fprintf(f, "\"previous hash\": \"%s\",\n", cur->prevHash);
        fprintf(f, "\"Nb tx\": %d,\n", fGetListSize(cur->txList));
        fprintf(f, "\"transactions\":[\n");

        for(int i = 0; i < fGetListSize(cur->txList); i++) {
            Transaction* tx = fGetTxInList(cur->txList, i);
            char* date = ctime(fGetTxTimestamp(tx));
            date[strcspn(date, "\n")] = 0;
            fprintf(f, "{\n");
            fprintf(f, "\"TxId\": \"%s\",\n", fGetHashTx(tx));
            fprintf(f, "\"Timestamp\": \"%s\",\n", date);
            fprintf(f, "\"Sender\": \"%s\",\n", fGetUsername(fGetTxSender(tx)));
            fprintf(f, "\"Receiver\": \"%s\",\n", fGetUsername(fGetTxReceiver(tx)));
            fprintf(f, "\"Amount\": %ld,\n", fGetTxAmount(tx));
            
            int nbInput = fGetNbInput(tx);
            fprintf(f, "\"Nb inputs\": %d,\n", nbInput);
            fprintf(f, "\"Inputs list\":[\n");
            for(int j=0; j<nbInput; j++) {
                UTXO* in = fGetUTXOInputIndex(tx, j);
                fprintf(f, "{");
                fprintf(f, "\"owner\": \"%s\", ", fGetUsername(fGetOwnerUTXO(in)));
                fprintf(f, "\"source tx\": \"%s\", ", fGetHashTx(fGetTxSource(in)));
                fprintf(f, "\"amount\": %ld", fGetAmountUTXO(in));
                fprintf(f, "}");
                if (j < nbInput-1) {
                    fprintf(f, ",");
                }    
                fprintf(f, "\n");
            }
            fprintf(f, "],\n");

            int nbOutput = fGetNbOutput(tx);
            fprintf(f, "\"Nb outputs\": %d,\n", nbOutput);
            fprintf(f, "\"Outputs list\":[\n");
            for(int k=0; k<nbOutput; k++) {
                UTXO* out = fGetUTXOOutputIndex(tx, k);
                fprintf(f, "{");
                fprintf(f, "\"out index\": %d, ", k);
                fprintf(f, "\"owner\": \"%s\", ", fGetUsername(fGetOwnerUTXO(out)));
                fprintf(f, "\"amount\": %ld, ", fGetAmountUTXO(out));
                if(fGetTxSource(out) != NULL) {
                    fprintf(f, "\"source tx\": \"%s\"", fGetHashTx(fGetTxSource(out)));
                } else {
                    fprintf(f, "\"source tx\": \"null\"");
                }
                fprintf(f, "}");
                if (k < nbOutput-1) {
                    fprintf(f, ",");
                }
                fprintf(f, "\n");
            }
            fprintf(f, "]");

            fprintf(f, "\"Nb outputs\": 1,\n");
            fprintf(f, "\"Outputs list\":[\n");
            fprintf(f, "{");
            fprintf(f, "\"out index\": 0, ");
            fprintf(f, "\"Categorie\": \"transfer\", ");
            fprintf(f, "\"Timestamp\": \"%s\", ", date);
            fprintf(f, "\"lock\": \"<tx sign %s><pubKey%s>DUPHASH\", ", fGetUsername(fGetTxReceiver(tx)), fGetUsername(fGetTxReceiver(tx)));
            fprintf(f, "\"Amount\": %ld", fGetTxAmount(tx));
            fprintf(f, "}\n");
            fprintf(f, "]");
            fprintf(f, ",\n\"Comments\": \"standard\"");
            fprintf(f, "}");

            if (i < fGetListSize(cur->txList)-1)
               fprintf(f, ",");
            fprintf(f, "\n");
        }
        fprintf(f, "],\n");
        fprintf(f, "\"Merkle root\": \"%s\",\n", cur->merkleTree);
        fprintf(f, "\"current hash\": \"%s\",\n", cur->hash);
        fprintf(f, "\"nonce\": %u,\n", cur->nonce);
        fprintf(f, "\"miner name\": \"coinbase\",\n");
        fprintf(f, "\"comment\": \"block\"\n");
        fprintf(f, "}");

        if (cur->next != NULL)
            fprintf(f, ",");
        fprintf(f, "\n");
        cur = cur->next;
    }
    fprintf(f, "]\n");
    fprintf(f, "}\n");
    fprintf(f, "}\n");
    fclose(f);
    return true;
}
