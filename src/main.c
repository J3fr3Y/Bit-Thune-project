#include "blockchain.h"
#include <stdio.h>

int main(void){
    printf("==== Main intéractif ====\n");
    while (1){
        printf("1. Création de la blockchain, la genesis ainsi que les utilisateurs\n");
        printf("2. Création d'une transaction\n");
        printf("3. Vérification de la cohérence de la blockchain\n"); // TODO : verification cohérence
        printf("4. Exporter la blockchain en .json\n"); // TODO : json export
        char* input;
        scanf("%c", input);
        if (*input == '1'){
            Blockchain* blockchain;
        }
    }


}
