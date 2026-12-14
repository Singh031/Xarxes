/**************************************************************************/
/*                                                                        */
/* L'aplicació UEB amb sockets TCP/IP                                     */
/* Fitxer serUEB.c que implementa la interfície aplicació-administrador   */
/* d'un servidor de l'aplicació UEB, sobre la capa d'aplicació de         */
/* (la part servidora de) UEB (fent crides a la interfície de la part     */
/* servidora de la capa UEB).                                             */
/*                                                                        */
/* Autors:                                                                */
/* Data:                                                                  */
/*                                                                        */
/**************************************************************************/

/* Inclusió de llibreries, p.e. #include <stdio.h> o #include "meu.h"     */
/*  (si les funcions externes es cridessin entre elles, faria falta fer   */
/*   un #include del propi fitxer capçalera)                              */

/* #include <stdio.h>                                                     */
/* #include "meu.h"                                                       */

#include "p2-aUEBs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

/* Definició de constants, p.e., XYZ                                      */

/* #define XYZ       1500                                                 */

#define MAX_TEXTRES 200 /* longitud màxima de TextRes (incloent '\0')     */
#define MAX_NOMFITX 10000 /* longitud màxima de NomFitx (incloent '\0')   */
#define MAX_IP 16 /* longitud màxima d'una @IP en text (amb '\0')         */

/* Declaració de funcions INTERNES, és a dir, funcions que es fan servir  */
/* només en aquest fitxer, p.e., int FuncioInterna(arg1, arg2...);        */
/* Les seves definicions es troben al final del fitxer però les seves     */
/* declaracions es troben a l'inici del fitxer (i així les funcions       */
/* són conegudes des de l'inici fins al final del fitxer).                */

/* int FuncioInterna(arg1, arg2...);                                      */

int LlegeixPortCfg(const char *nomcfg);

int main(int argc,char *argv[])
{
 /* Declaració de variables, p.e., int n;                                 */
 
    int portTCP, SckEsc, SckCon, res;
    char TextRes[MAX_TEXTRES];
    char TipusPeticio[4];
    char NomFitx[MAX_NOMFITX];
    char IPloc[MAX_IP], IPrem[MAX_IP];
    int portloc, portrem;

 /* Expressions, estructures de control, crides a funcions, etc.          */
 
    signal(SIGPIPE, SIG_IGN);
    portTCP = LlegeixPortCfg("serUEB.cfg");
    if (portTCP == -1)
        portTCP = LlegeixPortCfg("p2-serUEB.cfg");
    if (portTCP == -1) {
        printf("Error: no s'ha pogut llegir un numportTCP valid de serUEB.cfg ni de p2-serUEB.cfg\n");
        return 1;
    }
    if (UEBs_IniciaServ(&SckEsc, portTCP, TextRes) == -1) {
        printf("Error: %s\n", TextRes);
        return 1;
    }
    printf("%s\n", TextRes);
    while (1) {
        SckCon = UEBs_AcceptaConnexio(SckEsc, TextRes);
        if (SckCon == -1) {
            printf("Error: %s\n", TextRes);
            return 1;
        }
        printf("%s\n", TextRes);
        if (UEBs_TrobaAdrSckConnexio(SckCon, IPloc, &portloc, IPrem, &portrem, TextRes) == -1) {
            printf("Error: %s\n", TextRes);
            UEBs_TancaConnexio(SckCon, TextRes);
            continue;
        }
        do {
            res = UEBs_ServeixPeticio(SckCon, TipusPeticio, NomFitx, TextRes);
            if (res == 0 || res == 1 || res == -4) {
                printf("Peticio: obtenir %s\n", NomFitx);
                printf("  Client: %s:%d   Servidor: %s:%d\n", IPrem, portrem, IPloc, portloc);
                printf("  %s%s\n", (res == -4) ? "Error: " : "Resultat: ", TextRes);
            }
            else if (res == -3) {
                printf("%s\n", TextRes);
            }
            else {
                printf("Error: %s\n", TextRes);
            }
        } while (res == 0 || res == 1);
        if (UEBs_TancaConnexio(SckCon, TextRes) == -1)
            printf("Error: %s\n", TextRes);
        else
            printf("%s\n", TextRes);
    }
    return 0;
}

/* Definició de funcions INTERNES, és a dir, funcions que es fan servir   */
/* només en aquest fitxer, p.e., int FuncioInterna(arg1, arg2...) { }     */
/* Les seves definicions es troben al final del fitxer però les seves     */
/* declaracions es troben a l'inici del fitxer (i així les funcions       */
/* són conegudes des de l'inici fins al final del fitxer).                */

/* Descripció de la funció, dels arguments, valors de retorn, etc.        */
/* int FuncioInterna(arg1, arg2...)
{
	
} */

/* Llegeix el fitxer de configuració "nomcfg", format per línies "opcio valor", */
/* i busca la línia "numportTCP P".                                            */
/*                                                                             */
/* Retorna:                                                                    */
/*  el valor P (un #port TCP entre 1 i 65535) si tot va bé;                    */
/* -1 si el fitxer no es pot obrir, no hi ha l'opció numportTCP o el valor no   */
/*  és vàlid.                                                                  */
int LlegeixPortCfg(const char *nomcfg)
{
    FILE *fp;
    char linia[100], opcio[50], valor[50];
    int port = -1;
    fp = fopen(nomcfg, "r");
    if (fp == NULL) return -1;
    while (fgets(linia, sizeof(linia), fp) != NULL) {
        if (sscanf(linia, "%49s %49s", opcio, valor) == 2 && strcmp(opcio, "numportTCP") == 0) {
            port = atoi(valor);
            break;
        }
    }
    fclose(fp);
    if (port < 1 || port > 65535) return -1;
    return port;
}