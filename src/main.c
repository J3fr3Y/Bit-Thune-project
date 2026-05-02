#include "blockchain.h"
#include "user.h"
#include "transaction.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>

const int diffculty = 4;
const int initialReward = 50000; // unsure abt those two
const int defaultAmount = 50;
const int numberOfUsers = 10;

int main(void){
    Block* genesis;
    Blockchain* blockchain;
    Userbase* userbase;
    User* coinbase = fCreateCoinbase();
    Buffer* buffer = fCreateBuffer();

    printf("==== Main intéractif ====\n");
    char input = '+'; // poor string handling unsure abt that
    while (1){
        printf("1. Création de la blockchain, la genesis ainsi que les utilisateurs\n");
        printf("2. Création d'une transaction\n");
        printf("3. Vérification de la cohérence de la blockchain\n");
        printf("4. Activer l'helicopter money\n");
        printf("5. Afficher les blocks de la blockchain\n");
        printf("6. Exporter vers un fichier .json\n");
        printf("7. Destroy all (currently broken)\n");
		scanf(" %c", &input);
		printf("\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n"); //lul
		switch(input){
			case '1':
			    Global* global;
				global = fInitGlobal(global);
				fUseGlobal(global);
				genesis = fCreateGenesis(coinbase, buffer);
				blockchain = fCreateBlockchain(diffculty, initialReward, genesis);
				userbase = fCreateUserbase(numberOfUsers, defaultAmount);
				fViewUserbase(userbase);
				break;

			case '2':
				int sender = -1;
				int receiver = -1;
				int amount;

				if (userbase == NULL) {
				    printf("Blockchain non initialisée, lancement des fonction de création.");
					genesis = fCreateGenesis(coinbase, buffer);
					blockchain = fCreateBlockchain(diffculty, initialReward, genesis);
					userbase = fCreateUserbase(numberOfUsers, defaultAmount);
				} else {
      				  printf("Création d'une transaction.\n");
      				  printf("Qui sera l'émetteur de la transaction ? (ex: 50 pour user50)\n");
      				  scanf("%d", &sender);
      				  printf("Qui sera le receveur de la transaction ? (ex: 50 pour user50)\n");
      				  scanf("%d", &receiver);
      				  printf("Quelle sera la somme de la transaction ? (ex: 50 pour 50 BT)\n");
      				  scanf("%d", &amount);
      				  User* u1 = fGetUser(userbase, sender);
      				  User* u2 = fGetUser(userbase, receiver);
      				  ListTransaction* listTx = fCreateListTransaction(buffer);
      				  fTransactionU1ToU2(buffer, u1, u2, amount);
      				  printf("%s - Solde actuel : %d BT\n", fGetUsername(u1), fGetWalletValue(u1));
      				  printf("%s - Solde actuel : %d BT\n", fGetUsername(u2), fGetWalletValue(u2));
				}
				break;
			case '3':
				fVerifyBlockChain(blockchain);
			    break;
			case '4':
                fHelicopterMoney(blockchain, coinbase, userbase, initialReward, buffer);
                break;
            case '5':
                fPrintBlocksOfBlockchain(blockchain);
                break;
            case '6':
                if (fCreateJson(blockchain)){
                    printf("blockchain.json a été créé.\n");
                }
                break;
            case '7':
                if (blockchain != NULL){
                    fDestroyBlockchain(blockchain);
                }
                if (userbase != NULL){
                    fDestroyUserbase(userbase);
                }
                if (coinbase != NULL){
                    fDestroyUser(coinbase);
                }
                if (global != NULL){
                    fDestroyGlobal(global);
                }
                exit(EXIT_SUCCESS);
			default:
				puts("Option non valide ou non implémentée");
				break;
		}
		printf("Masse monétaire : %ld\n", fMoneyMass(userbase));
    }
}
