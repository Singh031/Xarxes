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
#include <stdarg.h>
#include <time.h>
#include <errno.h>
#include <ctype.h>
#include <unistd.h>

/* Definició de constants, p.e., XYZ                                      */

/* #define XYZ       1500                                                 */

#define MAX_TEXTRES 200 /* longitud màxima de TextRes (incloent '\0')     */
#define MAX_NOMFITX 10000 /* longitud màxima de NomFitx (incloent '\0')   */
#define MAX_IP 16 /* longitud màxima d'una @IP en text (amb '\0')         */
#define MAX_ARREL 1024 /* longitud màxima del camí de la carpeta arrel    */
#define MAX_NOMNET 200 /* longitud màxima d'un nom de fitxer "netejat"    */

FILE *fLog = NULL; 

/* Declaració de funcions INTERNES, és a dir, funcions que es fan servir  */
/* només en aquest fitxer, p.e., int FuncioInterna(arg1, arg2...);        */
/* Les seves definicions es troben al final del fitxer però les seves     */
/* declaracions es troben a l'inici del fitxer (i així les funcions       */
/* són conegudes des de l'inici fins al final del fitxer).                */

/* int FuncioInterna(arg1, arg2...);                                      */

int LlegeixCfg(const char *nomcfg, int *port, char *arrel);
void Log(const char *format, ...);
void Neteja(const char *origen, char *desti, int mida);

int main(int argc,char *argv[])
{
 /* Declaració de variables, p.e., int n;                                 */
 
    int portTCP, SckEsc, SckCon, res;
    char TextRes[MAX_TEXTRES], textNet[MAX_TEXTRES];
    char TipusPeticio[4];
    char NomFitx[MAX_NOMFITX], nomNet[MAX_NOMNET];
    char IPloc[MAX_IP], IPrem[MAX_IP];
    char arrel[MAX_ARREL];
    int portloc, portrem;

 /* Expressions, estructures de control, crides a funcions, etc.          */
 
    signal(SIGPIPE, SIG_IGN);
    res = LlegeixCfg("serUEB.cfg", &portTCP, arrel);
    if (res == -1)
        res = LlegeixCfg("p2-serUEB.cfg", &portTCP, arrel);
    if (res == -1) {
        printf("Error: no s'ha pogut llegir un numportTCP valid de serUEB.cfg ni de p2-serUEB.cfg\n");
        return 1;
    }
    if (res == -2) {
        printf("Error: l'Arrel del fitxer de configuracio ha de ser un cami absolut (comencar per /)\n");
        return 1;
    }
    fLog = fopen("serUEB.log", "a");
    if (fLog == NULL)
        printf("Avis: no es pot obrir serUEB.log (%s); el S funcionara sense log\n", strerror(errno));
    if (arrel[0] != '\0') {
        if (chdir(arrel) == -1) {
            printf("Error: no es pot entrar a la carpeta arrel %s: %s\n", arrel, strerror(errno));
            Log("ERROR: no es pot entrar a la carpeta arrel %s: %s", arrel, strerror(errno));
            return 1;
        }
        printf("Arrel del lloc UEB: %s\n", arrel);
        Log("Arrel del lloc UEB: %s", arrel);
    }
    else {
        printf("Arrel del lloc UEB: la carpeta on s'executa el servidor\n");
        Log("Arrel del lloc UEB: la carpeta on s'executa el servidor");
    }
    if (UEBs_IniciaServ(&SckEsc, portTCP, TextRes) == -1) {
        printf("Error: %s\n", TextRes);
        Log("ERROR: %s", TextRes);
        return 1;
    }
    printf("%s\n", TextRes);
    Log("%s", TextRes);
    while (1) {
        SckCon = UEBs_AcceptaConnexio(SckEsc, TextRes);
        if (SckCon == -1) {
            printf("Error: %s\n", TextRes);
            Log("ERROR: %s", TextRes);
            return 1;
        }
        printf("%s\n", TextRes);
        Log("%s", TextRes);
        if (UEBs_TrobaAdrSckConnexio(SckCon, IPloc, &portloc, IPrem, &portrem, TextRes) == -1) {
            printf("Error: %s\n", TextRes);
            Log("ERROR: %s", TextRes);
            UEBs_TancaConnexio(SckCon, TextRes);
            continue;
        }
        do {
            res = UEBs_ServeixPeticio(SckCon, TipusPeticio, NomFitx, TextRes);

            Neteja(NomFitx, nomNet, sizeof(nomNet));
            Neteja(TextRes, textNet, sizeof(textNet));

            if (res == 0 || res == 1 || res == -4) {
                printf("Peticio: obtenir %s\n", nomNet);
                printf("  Client: %s:%d   Servidor: %s:%d\n", IPrem, portrem, IPloc, portloc);
                printf("  %s%s\n", (res == -4) ? "Error: " : "Resultat: ", textNet);
                Log("obtenir %s; C %s:%d; S %s:%d; %s%s", nomNet, IPrem, portrem, IPloc, portloc,
                    (res == -4) ? "ERROR: " : "", textNet);
            }
            else if (res == -3) {
                printf("%s\n", textNet);
                Log("%s", textNet);
            }
            else {
                printf("Error: %s\n", textNet);
                Log("ERROR: %s", textNet);
            }
        } while (res == 0 || res == 1);

        if (UEBs_TancaConnexio(SckCon, TextRes) == -1) {
            printf("Error: %s\n", TextRes);
            Log("ERROR: %s", TextRes);
        }
        else {
            printf("%s\n", TextRes);
            Log("%s", TextRes);
        }
    }
    return 0;
}

/* Llegeix el fitxer de configuració "nomcfg", format per línies "opcio valor". */
/* Busca la línia "numportTCP P" i, si hi és, la línia "Arrel A" (MS1). Les      */
/* altres línies (comentaris, etc.) s'ignoren.                                  */
/*                                                                              */
/* Escriu a "port" el #port TCP P i a "arrel" el camí A ("" si no hi ha l'Arrel). */
/*                                                                              */
/* Retorna:                                                                     */
/*   0 si tot va bé;                                                            */
/*  -1 si el fitxer no es pot obrir o no hi ha un numportTCP vàlid (1..65535);   */
/*  -2 si l'Arrel no és un camí absolut (no comença per "/").                   */
int LlegeixCfg(const char *nomcfg, int *port, char *arrel)
{
    FILE *fp;
    char linia[MAX_ARREL + 100], opcio[50], *valor;
    int pos, len, p = -1;
    arrel[0] = '\0';
    fp = fopen(nomcfg, "r");
    if (fp == NULL) return -1;
    while (fgets(linia, sizeof(linia), fp) != NULL) {
        pos = 0;
        if (sscanf(linia, "%49s%n", opcio, &pos) != 1) continue;
        valor = linia + pos;
        while (*valor == ' ' || *valor == '\t') valor++;
        len = (int)strlen(valor);
        while (len > 0 && isspace((unsigned char)valor[len - 1])) valor[--len] = '\0';
        if (valor[0] == '\0') continue;
        if (strcmp(opcio, "numportTCP") == 0)
            p = atoi(valor);
        else if (strcmp(opcio, "Arrel") == 0)
            snprintf(arrel, MAX_ARREL, "%s", valor);
    }
    fclose(fp);
    if (p < 1 || p > 65535) return -1;
    if (arrel[0] != '\0' && arrel[0] != '/') return -2;
    *port = p;
    return 0;
}

/* MS2: escriu una línia al fitxer de log "serUEB.log" amb la data i l'hora,   */
/* amb els mateixos arguments que printf(). Si no hi ha log obert, no fa res.  */
void Log(const char *format, ...)
{
    va_list ap;
    time_t t;
    char data[30];
    if (fLog == NULL) return;
    t = time(NULL);
    strftime(data, sizeof(data), "%Y-%m-%d %H:%M:%S", localtime(&t));
    fprintf(fLog, "[%s] ", data);
    va_start(ap, format);
    vfprintf(fLog, format, ap);
    va_end(ap);
    fprintf(fLog, "\n");
    fflush(fLog);
}

/* Copia "origen" a "desti" (de "mida" chars) canviant per '?' els bytes que   */
/* no són imprimibles. Serveix perquè un client no pugui "falsificar" línies   */
/* del log ni de la pantalla enviant salts de línia o codis de control al nom. */
void Neteja(const char *origen, char *desti, int mida)
{
    int i;
    for (i = 0; origen[i] != '\0' && i < mida - 1; i++)
        desti[i] = ((unsigned char)origen[i] >= 32 && (unsigned char)origen[i] < 127) ? origen[i] : '?';
    desti[i] = '\0';
}