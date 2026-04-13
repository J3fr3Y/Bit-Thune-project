#include "blockchain.h"
#include <stdio.h>
#include <stdlib.h>

const int diffculty = 4;
const int initialReward = 50000; // unsure abt those two
const int defaultAmount = 50;
const int numberOfUsers = 50;

int main(void){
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
	}
	else{
		scanf("%c", input);
		if (*input == '1'){
		    Block* genesis = fcreate_genesis();
		    Blockchain* blockchain = fcreate_blockchain(diffculty, initialReward, genesis);
		    Utilisateur* userbase = fcreate_userbase(numberOfUsers, defaultAmount);
		    fview_userbase(userbase, numberOfUsers);
		}
	}
    }


}
