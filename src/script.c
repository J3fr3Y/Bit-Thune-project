#include <stdbool.h>
#include <openssl/bn.h>

/** \brief Enumération des OPCodes
* Repris de la consigne :
* OPDUP : Duplique le sommet de la pile et l'empile
* OPEQ : dépile deux fois en récupérant les valeurs et renvoie true si elle elle égales, false sinon.
* OPHASH : hash le sommet de pile, dépile, et empile le résultat
* OPVER : vérifie la signature. Cette étape est simplifiée : <tx sign X> et <pubKey Y> VER renvoie true si X = Y, faux sinon
*/
enum EscriptOpCodes{
	OPDUP,
	OPEQ,
	OPHASH,
	OPVER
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



/** \brief élément de structure
 * isOpCode nous permet de déterminer si l'élément est un OPCode, ou une donnée. L'execution du script variera selon ce paramètre.
 * notre pointeur void pointe vers l'élément.
 * *next contiens l'élément suivant.
 *
 * La file d'execution du script (page 8 consigne) sera un simple pointeur vers un élément se terminant par NULL.
 * Il faudra donc libérer l'élément derrière le pointeur d'instruction à chaque nouvelle lecture
*/
typedef struct scriptStackElement_struct{
	bool isOpCode;
	void *element;
	struct scriptStackElement_struct *next;
} ScriptStackElement;

/** \brief la pile d'execution du script.
 * Attention : puisque c'est une pile, l'execution commence au dernier élément
 * il faudra le modifier si on en rajoute un nouveau à la liste
*/
typedef struct scriptStack_struct{
	unsigned int stackSize;
	struct ScriptStackElement tail;
} ScriptStack;
