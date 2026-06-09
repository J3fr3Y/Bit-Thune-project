#include <stdbool.h>
#include <openssl/bn.h>
#include <stdio.h>
#include <string.h>
#include "Sha256/sha256_utils.h"
#include "transaction.h"

#define HASH_HEX_SIZE (SHA256_BLOCK_SIZE * 2 + 1)
#define SIG 14
#define PUBKEY 15
#define HPUBKEY 16

/** \brief élément de structure
 * isOpCode nous permet de déterminer si l'élément est un OPCode, ou une donnée. L'execution du script variera selon ce paramètre.
 * notre pointeur void pointe vers l'élément.
 * *next contiens l'élément suivant.
 *
 * La file d'execution du script (page 8 consigne) sera un simple pointeur vers un élément se terminant par NULL.
 * Il faudra donc libérer l'élément derrière le pointeur d'instruction à chaque nouvelle lecture
*/
typedef struct scriptStackElement_struct{
	int type;
	char* element;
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

typedef struct s_opCode OpCode;

struct s_opCode {
	int type;
	char* value;
	OpCode* next;
};

typedef struct s_opList {
	OpCode* first;
	OpCode* last;
} OpList;

OpList* fCreateListOp() {
	OpList* opList = malloc(sizeof(OpList));
	if (opList == NULL) {
		perror("malloc");
		exit(EXIT_FAILURE);
	}
	opList->first = NULL;
	opList->last = NULL;
	return opList;
}

 void fAddOperation(OpList* opList, int code, char* value) {
	OpCode* op = malloc(sizeof(OpCode));
	if (op == NULL) {
		perror("malloc");
		exit(EXIT_FAILURE);
	}
	op->type = code;
	op->value = malloc(strlen(value)+1);
	strcpy(op->value, value);
	op->next = NULL;
	if (opList->first == NULL) {
		opList->first = op;
		opList->last = op;
	} else {
		opList->last->next = op;
		opList->last = op;
	}
}

void fDestroyOpList(OpList* opList) {
	free(opList);
	opList = NULL;
}

ScriptStackElement* fGetStackTop(ScriptStack* stack){
    return stack->top;
}
/** \brief permet la création d'un ScriptStack
 * Le ScriptStack créé contiens pour élément tail NULL et pour taille 0;
 * TOUJOURS vérifier que ScriptStack ne soit pas lui-même NULL lorsqu'appelé
 */
ScriptStack* fScriptStackCreate(){
	ScriptStack * newScriptStack = malloc(sizeof(ScriptStack));
	newScriptStack->size = 0;
	newScriptStack->top = NULL;
	return newScriptStack;
}

/** \brief permet l'ajout d'un élément à un ScriptStack
 * ScriptStack n'a pas de connaissance si il s'agit d'une instruction ou de données.
*/
static ScriptStack* fScriptStackAddElement(ScriptStack * stackToAdd, int type, char* elementToAdd){
	ScriptStackElement* elt = malloc(sizeof(ScriptStackElement));
	elt->next = stackToAdd->top;
	elt->element = malloc(strlen(elementToAdd) + 1);
	strcpy(elt->element, elementToAdd);
	elt->type = type;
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
	// free(poppedElement->element);
	// free(poppedElement);
	return poppedElement;
}

void fDestroyStack(ScriptStack* stack) {
	while (stack->size > 0) {

		fScriptStackPop(stack);
	}
	free(stack);
	stack = NULL;
}

static bool isOperation(OpCode* elt) {
	return elt->type >= DUP && elt->type <= VER;
}

static void fApplyDUP(ScriptStack* stack) {
	if (stack == NULL) {
		perror("stack is NULL");
		return;
	}
	fScriptStackAddElement(stack, DUP, stack->top->element);
}

static void fApplyEQ(ScriptStack* stack) {
	if (stack == NULL) {
		perror("stack is NULL");
		return;
	}
	ScriptStackElement* elt1 = fScriptStackPop(stack);
	ScriptStackElement* elt2 = fScriptStackPop(stack);
	if (strcmp(elt1->element, elt2->element)) {
		fScriptStackAddElement(stack,elt2->type, elt2->element);
		fScriptStackAddElement(stack,elt1->type, elt1->element);
	}
}

static void fApplyHASH(ScriptStack* stack) {
	if (stack == NULL) {
		perror("stack is NULL");
		return;
	}
	char* temp = malloc(sizeof(char)*(HASH_HEX_SIZE));
	temp[HASH_HEX_SIZE-1] = '\0'; //+1 already taken into account for HASH_HEX_SIZE
	sha256ofString((BYTE*)stack->top->element, temp);
	fScriptStackPop(stack);
	fScriptStackAddElement(stack, HASH, temp);
	free(temp);
}

static void fApplyVER(ScriptStack* stack) {
	if (stack == NULL) {
		perror("stack is NULL");
		return;
	}
	ScriptStackElement* elt1 = fScriptStackPop(stack);
	ScriptStackElement* elt2 = fScriptStackPop(stack);
	printf("%s | %s\n", elt1->element, elt2->element);
	printf("%d | %d\n", elt1->type, elt2->type);
	if ((elt1->type == PUBKEY && elt2->type == SIG) && !strcmp(elt1->element, elt2->element)) {
		fScriptStackAddElement(stack, 1, "");
	} else {
		fScriptStackAddElement(stack, 0, "");
	}
}

void fApplyOperationList(ScriptStack* stack, OpList* opList) {
	while (opList != NULL) {
	    if (opList->first == NULL) {
			return;
		}
    	OpCode* toFree = opList->first;
    	opList->first = opList->first->next;
    	if (opList->first == NULL) {
			opList->last = NULL;
		}
		if (isOperation(toFree)) { //Traitement avant de free
			switch (toFree->type) {
				case DUP :
				    printf("DUP\n");
					fApplyDUP(stack);
					break;
				case EQ :
				    printf("EQ\n");
					fApplyEQ(stack);
					break;
				case HASH :
				    printf("HASH\n");
					fApplyHASH(stack);
					break;
				case VER :
				    printf("VER\n");
				    fApplyVER(stack); //Ne marche pas encore
					break;
			}
		} else {
			fScriptStackAddElement(stack, toFree->type, toFree->value);
		}
		free(toFree->value);
		free(toFree);
	}
}

char* fGetValueStack(ScriptStackElement* elt){
    return elt->element;
}

int fGetTypeStack(ScriptStackElement* elt){
    if (elt == NULL){
        printf("Type Stack NULL\n");
        return -1;
    }
    return elt->type;
}

void fPrintStackState(ScriptStack* stack) {
    ScriptStackElement* backup = stack->top;
	printf("Stack : top [\n");
	for (unsigned int i=0; i<stack->size; i++) {
	    printf("%d - %s\n",stack->top->type, stack->top->element);
	    stack->top = stack->top->next;
	}
	stack->top = backup;
	printf("] down\n\n");
}

ScriptStackElement* fCopyElementStack(ScriptStackElement* elt) {
    if (elt == NULL) {
		return NULL;
	}
    ScriptStackElement* copy = malloc(sizeof(ScriptStackElement));
	copy->element = malloc(strlen(elt->element)+1);
	strcpy(copy->element, elt->element);
    copy->next = fCopyElementStack(elt->next);
    copy->type = elt->type;
    return copy;
}
