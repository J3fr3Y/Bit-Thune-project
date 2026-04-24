#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "Sha256/sha256_utils.h"
#include "stdbool.h"
#include "blockchain.h"
#include "user.h"
#include "transaction.h"
#include "wallet.h"

/*Parameters : hashed transaction 1, hashed transaction 2, result of combine
Fonction : combine the 2 hashs to stock it in the result
Return : nothing*/
static void fCombine2Hash(char h1[32], char h2[32], char res[64]) {
    char* combiner;
    memcpy(combiner, h1, 32);
    memcpy(combiner+32, h2, 32);
    sha256ofString((BYTE*)combiner, res);
}

/**
 * Transaction from coinbase to each user
 * \param blockchain
 * \param coinbase
 * \param users list of users
 * \param amount money given to each user
 * \return Boolean to check if Helicopter money worked as expected
*/

bool fHelicopterMoney(Blockchain* blockchain,User * coinbase, Userbase * userbase,long int amount){
    if(blockchain == NULL || coinbase == NULL || userbase == NULL){
        return false;
    }

    User * users[fGetNumberOfUsers(userbase)];
    for (int i = 0; i < fGetNumberOfUsers(userbase); i++){
        users[i] = fGetUser(userbase, i);
    }

    for (int i = 0; i <fGetNumberOfUsers(userbase) ; i++){
        User* receiver = fGetUser(userbase, i);
        if (!fMine(blockchain, coinbase, receiver, userbase, amount)){
            perror("Mining went wrong");
            exit(EXIT_FAILURE);
        }
        //update of wallets
        //every users receives the inital money
        fAddAmountWallet(fGetWalletFromUser(receiver),amount);
        }
    return true;

}

/**
 * Fonction to calculate the moneraty mass
 * \param userbase
 * \returns Monetary mass
 */
long int fMoneyMass(Userbase *userbase){
    if(userbase == NULL){
        return 0;
    }

    long int total = 0;
    for(int i = 0; i < fGetNumberOfUsers(userbase); i++){
        total += fGetWalletValue(fGetUser(userbase, i));
    }

    return total;
}


/*Parameters : a list of transactions
Fonction : build the merkle tree of the list
Sortie : the merkle tree*/
char* fMerkleTree(ListTransaction* listeTx) {
    char* liste = fListTxToListBYTE(listeTx);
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



/*Parameters : an hash
Fonction : show the hash in the terminal
Return : nothing*/
void fPrintHash(BYTE hash[32]) {
    for (int i = 0; i < 32; i++) {
        printf("%02x", hash[i]);
    }
    printf("\n");
}

/** Fonction pour choisir un mineur.
 * Le mineur est tiré au hasard parmi la liste des Users.
 * \param Users Liste des Users
 * \param nbUsers Nombre d'Users
 * \return Le mineur choisi ou NULL si il y a une erreur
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
void fCalculateHashcode(const Block * bloc, char hashRes[SHA256_BLOCK_SIZE * 2 + 1]){
   //buffer pour stocker les donnees du bloc
   char donneesBloc[1024];

   if (bloc == NULL || hashRes == NULL) {
       return;
   }

   snprintf(donneesBloc,sizeof(donneesBloc),"%s|%s|%ld|%u",
   bloc->prevHash,
   bloc->merkleTree,
   (long) bloc->timestamp,
   bloc->nonce);

   sha256ofString((BYTE *) donneesBloc, hashRes);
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

    if (bloc->timestamp == 0) {
        bloc->timestamp = time(NULL);
    }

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
    fprintf(f, "\"Nb blocks\": %zu,\n", bc->size);
    fprintf(f, "\"Actual reward\": %ld,\n", bc->initialReward);
    fprintf(f, "\"blocks\":[\n");

    Block* cur = bc->genesis;
    int blockIndex = bc->size - 1;
    while(cur != NULL) {
        char date[100];
        ctime_r(&cur->timestamp, date);
        date[strcspn(date, "\n")] = 0;

        fprintf(f, "{\n");
        fprintf(f, "\"index\": %d,\n", blockIndex--);
        fprintf(f, "\"time stamp\": \"%s\",\n", date);
        fprintf(f, "\"previous hash\": \"%s\",\n", cur->prevHash);
        fprintf(f, "\"Nb tx\": %d,\n", cur->txList->size);
        fprintf(f, "\"transactions\":[\n");

        for(int i = 0; i < cur->txList->size; i++) {
            Transaction tx = cur->txList->tx[i];
            char txDate[100];
            ctime_r(&tx.timestamp, txDate);
            txDate[strcspn(txDate, "\n")] = 0;

            fprintf(f, "{\n");
            fprintf(f, "\"TxId\": \"%s\",\n", tx.hash);
            fprintf(f, "\"Timestamp\": \"%s\",\n", txDate);
            fprintf(f, "\"Sender\": \"%s\",\n", tx.sender->nom);
            fprintf(f, "\"Receiver\": \"%s\",\n", tx.receiver->nom);
            fprintf(f, "\"Amount\": %ld,\n", tx.amount);
            fprintf(f, "\"Nb inputs\": 0,\n");
            fprintf(f, "\"Inputs list\":[],\n");
            fprintf(f, "\"Nb outputs\": 1,\n");
            fprintf(f, "\"Outputs list\":[\n");
            fprintf(f, "{");
            fprintf(f, "\"out index\": 0, ");
            fprintf(f, "\"Categorie\": \"transfer\", ");
            fprintf(f, "\"Timestamp\": \"%s\", ", txDate);
            fprintf(f, "\"lock\": \"<tx sign %s><pubKey%s>DUPHASH\", ", tx.receiver->nom, tx.receiver->nom);
            fprintf(f, "\"Amount\": %ld", tx.amount);
            fprintf(f, "}\n");
            fprintf(f, "]");
            fprintf(f, ",\n\"Comments\": \"standard\"");
            fprintf(f, "}");

            if (i < cur->txList->size-1)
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
