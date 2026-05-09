#include "blockchain.h"
#include "user.h"
#include "transaction.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>

const int diffculty = 4;
int rewardValue = 50000; // unsure abt those two
const int numberOfUsers = 10;
const int maxAmountRandom = 50000;
int out = 0;
int nbCycles = 1;
int nbCyclesToHalve = 30;

void INThandler(int sig) {
    char c;
    signal(sig, SIG_IGN);
    printf("Arrêt à = %d cycles\n",nbCycles);
    printf("Masse monétaire : %ld\n",fMoneyMass());
    printf("Valeur de la récompense actuelle : %d\n", rewardValue);
    printf("Voulez-vous vraiment arrêter le processus ? [y/n] ");
    scanf(" %c", &c);
    if (c == 'y' || c == 'Y'){
        printf("Fin blockchain. \n");
        out = 1;
    } else {
        printf("Je reprends au cycle %d avec %d en reward.\n",nbCycles, rewardValue);
        signal(SIGINT, INThandler);
    }
     getchar(); // Get new line character
}

int main(void){
    Block* genesis = NULL;
    Blockchain* blockchain = NULL;
    Userbase* userbase = NULL;
    Global* global = fCreateGlobal();
    fUseGlobal(global);
    User* coinbase = fCreateCoinbase();
    Buffer* buffer = fCreateBuffer();

    printf("==== Main intéractif ====\n");
    char input = '+'; // poor string handling unsure abt that
    while (1){
        printf("0. Init. for cycles\n");
        printf("1. Création de la blockchain, la genesis ainsi que les utilisateurs\n");
        printf("2. Création d'une transaction\n");
        printf("3. Vérification de la cohérence de la blockchain\n");
        printf("4. Activer l'helicopter money\n");
        printf("5. Afficher les blocks de la blockchain\n");
        printf("6. Exporter vers un fichier .json\n");
        printf("7. Démarrage du cycle\n");
        printf("8. Voir UTXO des utilisateurs\n");
        printf("9. Destroy all\n");
		scanf(" %c", &input);
		printf("\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n"); //lul
		switch(input){
		    case '0':
    			genesis = fCreateGenesis(coinbase, buffer);
				blockchain = fCreateBlockchain(diffculty, rewardValue, genesis);
				userbase = fCreateUserbase(numberOfUsers);
				fViewUserbase(userbase);
				fHelicopterMoney(blockchain, coinbase, userbase, rewardValue, buffer);
				fVerifyBlockChain(blockchain);
				break;
			case '1':
			    genesis = fCreateGenesis(coinbase, buffer);
				blockchain = fCreateBlockchain(diffculty, rewardValue, genesis);
				userbase = fCreateUserbase(numberOfUsers);
				fViewUserbase(userbase);
				break;
			case '2':
				int sender = -1;
				int receiver = -1;
				int amount;
				if (userbase == NULL) {
				    printf("Blockchain non initialisée, lancement des fonction de création.");
					genesis = fCreateGenesis(coinbase, buffer);
					blockchain = fCreateBlockchain(diffculty, rewardValue, genesis);
					userbase = fCreateUserbase(numberOfUsers);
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
      				  //ListTransaction* listTx = fCreateListTransaction(buffer);
      				  fTransactionU1ToU2(buffer, u1, u2, amount);
      				  printf("%s - Solde actuel : %ld BT\n", fGetUsername(u1), fGetUTXOUser(u1));
      				  printf("%s - Solde actuel : %ld BT\n", fGetUsername(u2), fGetUTXOUser(u2));
				}
				break;
			case '3':
				fVerifyBlockChain(blockchain);
			    break;
			case '4':
                fHelicopterMoney(blockchain, coinbase, userbase, rewardValue, buffer);
                break;
            case '5':
                fPrintBlocksOfBlockchain(blockchain);
                break;
            case '6':
		if (blockchain == NULL){
			puts("Vous devez créer une blockchain pour l'exporter");
		}
		else {
			if (fCreateJson(blockchain)){
			    printf("blockchain.json a été créé.\n");
			}
			else {
				puts("Erreur : blockchain.json non crée");
			}
		}
                break;
            case '7':
                signal(SIGINT, INThandler);
                while (!out){
                    fMine(blockchain, userbase, rewardValue, buffer, coinbase);
                    if (nbCycles%nbCyclesToHalve == 0){
                        rewardValue = rewardValue / 2;
                    }
                    if (rewardValue == 0){
                        printf("Fin de la phase d'inflation.\n");
                        printf("La valeur de la récompense à atteint 0.\n");
                        printf("Masse monétaire : %ld\n",fMoneyMass());
                        out = 1;
                    }
                    int n = rand() % 300;
                    for (int i = 0; i < n; i++){
                        if (fRandomTx(userbase, buffer, maxAmountRandom)){
                            perror("Error while making random transaction.");
                            exit(EXIT_FAILURE);
                        };
                    }
                    printf("Cycle n°%d, masse monétaire : %ld, reward actuelle: %d\n",nbCycles, fMoneyMass(), rewardValue);
                    nbCycles++;
                }
                break;
            case '8':
                fViewDetailedUserbase(userbase);
                break;
            case '9':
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
                //mem leaks fix?
                if(buffer != NULL){
                    fDestroyBuffer(buffer);
                }
                exit(EXIT_SUCCESS);
			default:
				puts("Option non valide ou non implémentée");
				break;
		}
		printf("Masse monétaire : %ld\n", fMoneyMass());
    }
}
