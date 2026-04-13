#include "blockchain.h"
#include <stdio.h>
#include <stdlib.h>

const int diffculty = 4;
const int initialReward = 50000; // unsure abt those two
const int defaultAmount = 50;
const int numberOfUsers = 50;

int main(void){
    Block* genesis;
    Blockchain* blockchain;
    Userbase* userbase = nullptr;
    printf("==== Main intéractif ====\n");
    while (1){
        printf("1. Création de la blockchain, la genesis ainsi que les utilisateurs\n");
        printf("2. Création d'une transaction\n");
        printf("3. Vérification de la cohérence de la blockchain\n");
        printf("4. Exporter la blockchain en .json\n");
        char* input = malloc(sizeof(char)*5); // poor string handling unsure abt that
	if (input == nullptr){
		perror("Erreur fatale ");
		exit(EXIT_FAILURE);
        scanf("%c", input);
        if (*input == '1'){
            genesis = fCreateGenesis();
            blockchain = fCreateBlockchain(diffculty, initialReward, genesis);
            userbase = fCreateUserbase(numberOfUsers, defaultAmount);
            fViewUserbase(userbase);
        } if (*input == '2'){
            int sender = -1;
            int receiver = -1;
            int amount;

            if (userbase == nullptr){
                printf("Blockchain non initialisée, lancement des fonction de création.");
                genesis = fCreateGenesis();
                blockchain = fCreateBlockchain(diffculty, initialReward, genesis);
                userbase = fCreateUserbase(numberOfUsers, defaultAmount);
            }

            printf("Création d'une transaction.\n");
            printf("Qui sera l'émetteur de la transaction ? (ex: 50 pour user50)\n");
            scanf("%d", &sender);
            printf("Qui sera le receveur de la transaction ? (ex: 50 pour user50)\n");
            scanf("%d", &receiver);
            printf("Quelle sera la somme de la transaction ? (ex: 50 pour 50 BT)\n");
            scanf("%d", &amount);
            printf("%d to %d for %d\n", sender, receiver, amount);

            User* u1 = fGetUser(userbase, sender);
            User* u2 = fGetUser(userbase, receiver);
            ListTransaction* listTx = fCreateListTransaction();
            fTransactionU1ToU2(listTx,u1, u2, amount);

            printf("%s - Solde actuel : %d\n", fGetUsername(u1), fGetWalletValue(u1));
            printf("%s - Solde actuel : %d\n", fGetUsername(u2), fGetWalletValue(u2));
        }
    }


}
