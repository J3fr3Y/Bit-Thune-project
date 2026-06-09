#include "blockchain.h"
#include "user.h"
#include "transaction.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>

const int diffculty = 4;
const int initialReward = 50000;
const int numberOfUsers = 100;
const int maxAmountRandom = 50000;
int rewardValue = 50000;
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

    char input = '+';
    while (1){
        printf("========================\n");
        printf("0. Création blockchain + helicopter money\n");
        printf("1. Création de la blockchain, la genesis ainsi que les utilisateurs\n");
        printf("2. Création d'une transaction manuelle\n");
        printf("3. Lancer les tests sur la blockchain\n");
        printf("4. Activer l'helicopter money\n"); //Remplacer ça par Afficher un porte feuille utilisateur par son adresse
        printf("5. Afficher les blocks de la blockchain\n");
        printf("6. Exporter la blockchain vers un fichier .json (faire cycles avant)\n");
        printf("7. Démarrage des cycles\n");
        printf("8. Voir UTXO des utilisateurs\n");
        printf("9. Quitter l'application\n");
        printf("========================\n");
		scanf(" %c", &input);
		printf("\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n");
		switch(input){
		    case '0':
				printf("Création du genesis.\t");
    			genesis = fCreateGenesis(coinbase, buffer);
                printf("OK\nCréation de la blockchain.\t");
				blockchain = fCreateBlockchain(diffculty, rewardValue, genesis);
				printf("OK\nCréation des utilisateurs.\t");
				userbase = fCreateUserbase(numberOfUsers);
				printf("OK\nLancement de l'helicopter money.\t");
				fHelicopterMoney(blockchain, coinbase, userbase, initialReward, buffer);
				printf("OK\nVisualisation des wallets.\n");
				fViewUserbase(userbase);
				printf("Lancement des tests de la blockchain.\n");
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
			case '4':   //On demande quelle adresse de user il veut
                        //Du coup un utilisera fGetUserAdress(userX) pour monter l'adresse
                        //Puis fDemoWalletByAddress(address, userbase) Attention flashlight on verra
                char input = '+';
                int choice = -1;
                printf("Quel utilisateur voulez vous observer ?\n");
                while (choice > numberOfUsers || choice < 0){
                    scanf("%c", &input);
                    choice = atoi(&input);
                    if (choice > numberOfUsers || choice < 0){
                        printf("Erreur, veuillez réessayer avec un nombre compris entre 0 et %d.\n", numberOfUsers);
                    }
                }
                char* address = fGetUserAdress(fGetUser(userbase, choice));
                fDemoWalletByAddress(address, userbase);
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
            				printf("Une erreur est survenue lors de la création de blockchain.json\n");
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
                if(buffer != NULL){
                    fDestroyBuffer(buffer);
                }
                printf("Libération de la blockchain terminée, le programme va maintenant s'arrêter.\n");
                exit(EXIT_SUCCESS);
			default:
				puts("Option non valide ou non implémentée");
				break;
		}
		printf("Masse monétaire : %ld\n", fMoneyMass());
    }
}
