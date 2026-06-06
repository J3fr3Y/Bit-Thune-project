#include <stdbool.h>
#include <transaction.h>
#include <openssl/bn.h>

/** \brief Enumération des OPCodes
* Repris de la consigne :
* OPDUP : Duplique le sommet de la pile et l'empile
* OPEQ : dépile deux fois en récupérant les valeurs et renvoie true si elle elle égales, false sinon.
* OPHASH : hash le sommet de pile, dépile, et empile le résultat
* OPVER : vérifie la signature. Cette étape est simplifiée : <tx sign X> et <pubKey Y> VER renvoie true si X = Y, faux sinon
*/
enum EscriptOpCodes{
	DUP,
	EQ,
	HASH,
	VER
};

enum EscriptDataTypes{
	HPUBKEYX,
	TXSIGNX,
	PUBKEYX
};


/** \brief Les données pour le script
 * Etype contiens le type de donnée
 * BIGNUM est une valeur.
 * D'après la documentation d'openssl, BIGNUM est de taille variable, donc il devrait pouvoir contenir une clé, un hash, ou un TX.
*/

typedef struct scriptData_struct{
	enum EscriptDataTypes type; 	
	BIGNUM *value;
} ScriptData;

/** \brief pour la facilité de lecture
 * Un script sera simplement une liste d'éléments, dont le dernier sera NULL
*/
typedef ScriptData ScriptInstructionList;

/** \brief élément de structure
 * isOpCode nous permet de déterminer si l'élément est un OPCode, ou une donnée. L'execution du script variera selon ce paramètre.
 * notre pointeur void pointe vers l'élément.
 * *next contiens l'élément suivant.
 *
 * La file d'execution du script (page 8 consigne) sera un simple pointeur vers un élément se terminant par NULL.
 * Il faudra donc libérer l'élément derrière le pointeur d'instruction à chaque nouvelle lecture
*/
typedef struct scriptStackElement_struct{
	void *element;
	struct scriptStackElement_struct *next;
} ScriptStackElement;

/** \brief la pile d'execution du script.
 * Attention : puisque c'est une pile, l'execution commence au dernier élément
 * il faudra le modifier si on en rajoute un nouveau à la liste
*/
typedef struct scriptStack_struct{
	unsigned int size;
	ScriptStackElement *top;
} ScriptStack;

typedef struct s_opCode {
	enum EscriptOpCodes operation;
	OpCode* next;
} OpCode;

typedef struct s_opList {
	OpCode* first;
	OpCode* last;
} OpList;



static OpList* fCreateListOp() {
	OpList* opList = malloc(sizeof(OpList));
	if (OpList == NULL) {
		perror("malloc");
		exit(EXIT_FAILURE);
	}
	opList->first = NULL;
	opList->last = NULL;
	return opList;
}

static void fAddOperation(OpList* opList, EscriptOpCodes code) {
	OpCode* op = malloc(sizeof(OpCode));
	if (op == NULL) {
		perror("malloc");
		exit(EXIT_FAILURE);
	}
	op->operation = code;
	op->next = NULL;
	if (opList->tete == NULL) {
		opList->first = op;
		opList->last = op;
	} else {
		opList->last->next = op;
		opList->last = op;
	}
}

static void fDestroyOpList(OpList* opList) {
	free(opList);
	opList = NULL;
}

/** \brief permet la création d'un ScriptStack
 * Le ScriptStack créé contiens pour élément tail NULL et pour taille 0;
 * TOUJOURS vérifier que ScriptStack ne soit pas lui-même NULL lorsqu'appelé
 */
ScriptStack* fScriptStackCreate(){
	ScriptStack * newScriptStack = (ScriptStack *) malloc(sizeof(ScriptStack));
	newScriptStack->size = 0;
	newScriptStack->top = NULL;
	return newScriptStack;
}

/** \brief permet l'ajout d'un élément à un ScriptStack
 * ScriptStack n'a pas de connaissance si il s'agit d'une instruction ou de données.
*/
static ScriptStack* fScriptStackAddElement(ScriptStack * restrict stackToAdd, void* elementToAdd){
	ScriptStackElement* elt = malloc(sizeof(ScriptStackElement));
	elt->next = stackToAdd->top;
	elt->element = elementToAdd;
	stackToAdd->top = elt;
	stackToAdd->size++;
	return stackToAdd;
}

/** \brief retourne **et retire** le dernier élément de la pile.
 * ATTENTION : la stack ne doit pas être vide lorsque l'on fait un pop. C'est à l'appelant de vérifier cela avant.
*/
static ScriptStackElement* fScriptStackPop(ScriptStack * restrict stackToPop){
		ScriptStackElement * poppedElement = stackToPop->top;
		stackToPop->top = stackToPop->top->next;
		stackToPop->size--;
		free(poppedElement);
		return poppedElement;
}

void fDestroyStack(ScriptStack* stack) {
	while (stack->top != NULL) {
		fScriptStackPop(stack);
	}
	free(stack);
	stack = NULL;
}

static bool isOperation(void* elt) {
	if (elt == OPDUP || elt == OPEQ || elt == OPHASH || elt == OPVER) {
		return true;
	}
	return false;
}

static void fApplyDUP(ScriptStack* stack) {
	if (stack == NULL) {
		perror("stack is NULL")
		return;
	}
	ScriptStackElement* elt = stack->top;
	fScriptStackAddElement(stack, elt->element);
}

static void fApplyEQ(ScriptStack* stack) {
	if (stack == NULL) {
		perror("stack is NULL")
		return;
	}
	ScriptStackElement* elt1 = fScriptStackPop(stack);
	ScriptStackElement* elt2 = fScriptStackPop(stack);
	ScriptStackElement* elt = malloc(sizeof(ScriptStackElement));
	if (elt1 == elt2) {
		fScriptStackAddElement(stack, 1); //true == 1
	} else {
		fScriptStackAddElement(stack, 0); //false == 0
	}
}

static void fApplyHASH(ScriptStack* stack) {
	if (stack == NULL) {
		perror("stack is NULL")
		return;
	}
	char* temp = malloc(sizeof(char)*(HASH_HEX_SIZE));
	temp[HASH_HEX_SIZE*2] = '\0';
	void sha256ofString(BYTE * str, stack->top);
}


static void fApplyVER(ScriptStack* stack) {
	if (stack == NULL) {
		perror("stack is NULL")
		return;
	}
	ScriptStackElement* elt1 = fScriptStackPop(stack);
	ScriptStackElement* elt2 = fScriptStackPop(stack);
	ScriptStackElement* elt = malloc(sizeof(ScriptStackElement));	//Crash assuré car elt n'a pas de user TODO : en relier un
	if (((elt1 == TXSIGNX && elt2 == PUBKEYX) || (elt2 == TXSIGNX && elt1 == PUBKEYX)) && elt1->user == elt2->user) {
		fScriptStackAddElement(stack, 1);
	} else {
		fScriptStackAddElement(stack, 0);
	}
}

static void fApplyOperationList(ScriptStack* stack, OpList* opList) {
	void* popElt;
	while (opList != NULL) {
		if (opList->first == NULL) {
			free(opList);
			return;
		}
    	OpCode* toFree = opList->first;
    	opList->first = opList->first->next;
    	if (opList->first == NULL) {
			opList->last = NULL;
		}
		if (isOperation(toFree)) { //Traitement avant de free
			switch (toFree) {
				case OPDUP :
					fApplyDUP(stack);
					break;
				case OPEQ :
					fApplyEQ(stack);
					break;
				case OPHASH :
					fApplyHASH(stack);
					break;
				case OPVER :
					fApplyVER(stack); //Ne marche pas encore
					break;
			}
		} else {
			fScriptStackAddElement(stack, toFree); //toFree == instruction constante -> peut-être a caste
		}
		free(toFree);
	}
}


void fLockUTXO(UTXO* utxo) {
	OpList* opList = fCreateListOp();
	ScriptStack* stack = fGetStackUTXO(utxo);
	User* owner = fGetOwnerUTXO(utxo);
	char* temp = malloc(sizeof(char)*(HASH_HEX_SIZE));
	temp[HASH_HEX_SIZE] = '\0';
	void sha256ofString(temp, fGetPrivateKey(owner)); //PROBLEM : on doit scripter le UTXO avec la privateKey (lire consignes)
	fAddOperation(opList, temp);
	fAddOperation(opList, fGetPublicKey(owner));
	fAddOperation(opList, DUP);
	fAddOperation(opList, HASH);
	fApplyOperationList(stack, opList);
}

static ScriptStackElement* fCopyElementList(ScriptStackElement* elt) {
    if (elt == NULL) {
		return NULL;
	}
    ScriptStackElement* copy = malloc(sizeof(ScriptStackElement));
    copy->element = elt->element;
    copy->next = fCopyElementList(elt->next);
    return copy;
}

void fTryUnlockUTXO(UTXO* utxo) {
	OpList* OpList = fCreateListOp();
	User* owner = fGetOwnerUTXO(utxo);
	char* temp = malloc(sizeof(char)*(HASH_HEX_SIZE));
	temp[HASH_HEX_SIZE] = '\0';
	void sha256ofString(temp, fGetPublicKey(owner));
	ScriptStack* stack = fGetStackUTXO(utxo);
	ScriptStack* copy = malloc(sizeof(ScriptStack));
	copy->size = stack->size;
	copy->top = fCopyElementList(stack->top); //Copie trèèès profonde

	fAddOperation(opList, temp);
	fAddOperation(opList, EQ);
	fAddOperation(opList, VER);
	fApplyOperationList(stack, opList);
	if (stack->top == 1) {
		fSetStackUTXO(utxo, copy);
		fDestroyStack(stack);
	} else {
		fDestroyStack(copy);
	}
	fDestroyOpList(opList);
}

bool fIsScriptedUTXO(UTXO* utxo) {
	if (fGetStackTop(fGetStack(utxo)) == 1) {
		return true;
	} else {
		return false;
	}
}
