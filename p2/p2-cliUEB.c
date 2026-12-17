/**************************************************************************/
/*                                                                        */
/* L'aplicació UEB amb sockets TCP/IP                                     */
/* Fitxer cliUEB.c que implementa la interfície aplicació-usuari          */
/* d'un client de l'aplicació UEB, sobre la capa d'aplicació de           */
/* (la part client de) UEB (fent crides a la interfície de la part        */
/* client de la capa UEB).                                                */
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

#include "p2-aUEBc.h"
#include "p2-aDNSc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>

/* Definició de constants, p.e., XYZ                                      */

/* #define XYZ       1500                                                 */

#define MAX_TEXTRES 200 /* longitud màxima de TextRes (incloent '\0')     */
#define MAX_IP 16 /* longitud màxima d'una @IP en text (amb '\0')         */
#define MAX_ESQ 16 /* longitud màxima de l'esquema (amb '\0')             */
#define MAX_HOST 256 /* longitud màxima d'un nom DNS (amb '\0')           */
#define MAX_FITX 10000 /* longitud màxima del nom d'un fitxer (amb '\0')  */
#define MAX_CONT 9999 /* longitud màxima del contingut d'un fitxer rebut  */
#define MAX_LINIA 10300 /* longitud màxima d'una línia escrita per teclat */
#define PORT_TIPIC 4567 /* #port TCP "típic" d'un servidor UEB            */
#define ESQUEMA "pueb"  /* esquema (protocol) dels doc id                 */

/* Declaració de funcions INTERNES, és a dir, funcions que es fan servir  */
/* només en aquest fitxer, p.e., int FuncioInterna(arg1, arg2...);        */
/* Les seves definicions es troben al final del fitxer però les seves     */
/* declaracions es troben a l'inici del fitxer (i així les funcions       */
/* són conegudes des de l'inici fins al final del fitxer).                */

/* int FuncioInterna(arg1, arg2...);                                      */

int desferURI(const char *uri, char *esq, char *nom_host, int *port, char *nom_fitx);
int LlegeixLinia(const char *pregunta, char *linia, int mida);
void AbocaASCII(const char *fitx, int n);
int DesaFitxer(const char *nom_fitx, const char *fitx, int n, char *TextRes);
void CreaCarpetes(const char *cami);
double MsDesde(const struct timeval *t0);

int main(int argc,char *argv[])
{
 /* Declaració de variables, p.e., int n;                                 */
    
    char linia[MAX_LINIA], ordre[20], uri[MAX_LINIA];
    char esq[MAX_ESQ], nom_host[MAX_HOST], nom_fitx[MAX_FITX];
    char ip[MAX_IP], ipCon[MAX_IP] = "";
    char iploc[MAX_IP], iprem[MAX_IP];
    char fitx[MAX_CONT];
    char TextRes[MAX_TEXTRES];
    int port, portCon = 0, portloc, portrem;
    int SckCon = -1;
    int res, n;
    struct timeval t0;
    signal(SIGPIPE, SIG_IGN);

 /* Expressions, estructures de control, crides a funcions, etc.          */

    while (1) {
        res = LlegeixLinia("Vols fer una peticio UEB? (obtenir / sortir): ", linia, sizeof(linia));
        if (res == -1) break;
        if (res == -2) {
            printf("La linia es massa llarga\n");
            continue;
        }
        if (sscanf(linia, "%19s", ordre) != 1) continue;
        if (strcmp(ordre, "sortir") == 0 || strcmp(ordre, "s") == 0) break;
        if (strcmp(ordre, "obtenir") != 0 && strcmp(ordre, "o") != 0) {
            printf("Ordre desconeguda: %s\n", ordre);
            continue;
        }
        res = LlegeixLinia("Doc id (pueb://nom_o_IP[:port]/fitxer): ", linia, sizeof(linia));
        if (res == -1) break;
        if (res == -2) {
            printf("El doc id es massa llarg\n");
            continue;
        }
        if (sscanf(linia, "%s", uri) != 1) continue;
        gettimeofday(&t0, NULL);
        if (desferURI(uri, esq, nom_host, &port, nom_fitx) == -1) {
            printf("Doc id incorrecte: ha de tenir la forma pueb://nom_o_IP[:port]/fitxer\n");
            continue;
        }
        if (strcmp(esq, ESQUEMA) != 0) {
            printf("Esquema '%s' no suportat (s'esperava %s)\n", esq, ESQUEMA);
            continue;
        }
        if (port == 0) port = PORT_TIPIC;
        if (DNSc_ResolDNSaIP(nom_host, ip, TextRes) == -1) {
            printf("Error DNS: %s\n", TextRes);
            continue;
        }
        if (SckCon != -1 && (strcmp(ip, ipCon) != 0 || port != portCon)) {
            printf("Servidor diferent: es tanca la connexio amb %s:%d\n", ipCon, portCon);
            UEBc_TancaConnexio(SckCon, TextRes);
            SckCon = -1;
        }
        if (SckCon == -1) {
            SckCon = UEBc_DemanaConnexio(ip, port, TextRes);
            if (SckCon == -1) {
                printf("Error: %s\n", TextRes);
                continue;
            }
            printf("%s\n", TextRes);
            strcpy(ipCon, ip);
            portCon = port;
        }
        if (UEBc_TrobaAdrSckConnexio(SckCon, iploc, &portloc, iprem, &portrem, TextRes) == -1) {
            printf("Error: %s\n", TextRes);
            UEBc_TancaConnexio(SckCon, TextRes);
            SckCon = -1;
            continue;
        }
        printf("Obtenir %s\n", uri);
        printf("  Servidor: %s:%d   Fitxer: %s\n", ip, port, nom_fitx);
        printf("  Socket C: %s:%d   Socket S: %s:%d\n", iploc, portloc, iprem, portrem);
        res = UEBc_ObteFitxer(SckCon, nom_fitx, fitx, &n, TextRes);
        if (res == 0) {
            printf("  %s\n", TextRes);
            AbocaASCII(fitx, n);
            printf("  Temps de resposta: %.3f ms\n", MsDesde(&t0));

            if (DesaFitxer(nom_fitx, fitx, n, TextRes) == 0)
                printf("  %s\n", TextRes);
            else
                printf("  Error: %s\n", TextRes);
        }
        else if (res == 1) {
            printf("  El servidor no ha pogut servir la peticio (%s)\n", TextRes);
            printf("  Temps de resposta: %.3f ms\n", MsDesde(&t0));
        }
        else {
            printf("  Error: %s\n", TextRes);
            UEBc_TancaConnexio(SckCon, TextRes);
            SckCon = -1;
        }
    }
    if (SckCon != -1) {
        if (UEBc_TancaConnexio(SckCon, TextRes) == -1)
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

/* Desfà l'URI "uri" en les seves parts: l'esquema (protocol) "esq", el   */
/* nom DNS (o l'@IP) "nom_host", el número de port "port" i el nom del    */
/* fitxer "nom_fitxer".                                                   */
/*                                                                        */
/* L'URI ha de tenir la forma "esq://nom_host:port/nom_fitxer" o bé       */
/* sense el número de port "esq://nom_host/nom_fitxer", i llavors port    */
/* s'emplena amb el valor 0.                                              */
/*                                                                        */
/* "uri", "esq", "nom_host" i "nom_fitxer" són "strings" de C (vector de  */
/* chars imprimibles acabat en '\0') d'una longitud suficient.            */
/*                                                                        */
/* Retorna:                                                               */
/*  el nombre de parts de l'URI que s'han assignat, 4 si l'URI tenia      */
/*  número de port o 3 si no en tenia.                                    */
/*  -1 en la resta de casos.                                              */
int desferURI(const char *uri, char *esq, char *nom_host, int *port, char *nom_fitx)
{
	const char *p, *host, *cami, *dospunts;
    int len_esq, len_host, i, nparts;
    long valor;
    int port_llegit;
    p = strstr(uri, "://");
    if (p == NULL) return -1;
    len_esq = (int)(p - uri);
    if (len_esq < 1 || len_esq >= MAX_ESQ) return -1;
    host = p + 3;
    cami = strchr(host, '/');
    if (cami == NULL) return -1;
    if (strlen(cami) >= MAX_FITX) return -1;
    dospunts = memchr(host, ':', (size_t)(cami - host));
    if (dospunts == NULL) {
        len_host = (int)(cami - host);
        port_llegit = 0;
        nparts = 3;
    }
    else {
        int ndig = (int)(cami - (dospunts + 1));
        if (ndig < 1 || ndig > 5) return -1;
        valor = 0;
        for (i = 1; i <= ndig; i++) {
            if (!isdigit((unsigned char)dospunts[i])) return -1;
            valor = valor * 10 + (dospunts[i] - '0');
        }
        if (valor > 65535) return -1;
        len_host = (int)(dospunts - host);
        port_llegit = (int)valor;
        nparts = 4;
    }
    if (len_host < 1 || len_host >= MAX_HOST) return -1;
    memcpy(esq, uri, (size_t)len_esq);
    esq[len_esq] = '\0';
    memcpy(nom_host, host, (size_t)len_host);
    nom_host[len_host] = '\0';
    strcpy(nom_fitx, cami);
    *port = port_llegit;
    return nparts;
}

/* Mostra "pregunta" i llegeix per teclat una línia sencera a "linia" (que té */
/* una mida de "mida" chars), sense el '\n' final. Si la línia és més llarga  */
/* que el vector, es descarta la resta.                                       */
/*                                                                            */
/* Retorna:                                                                   */
/*   0 si tot va bé;                                                          */
/*  -1 si s'ha acabat l'entrada (p.e., l'usuari ha premut Ctrl+D);            */
/*  -2 si la línia era massa llarga.                                          */
int LlegeixLinia(const char *pregunta, char *linia, int mida)
{
    int c, len;
    printf("%s", pregunta);
    fflush(stdout);
    if (fgets(linia, mida, stdin) == NULL) return -1;
    len = (int)strlen(linia);
    if (len > 0 && linia[len - 1] == '\n') {
        linia[len - 1] = '\0';
        return 0;
    }
    if (len < mida - 1) return 0;
    while ((c = getchar()) != '\n' && c != EOF);
    return -2;
}

/* "Aboca" per pantalla els "n" bytes de "fitx" en ASCII: els chars imprimibles */
/* i els salts de línia es mostren tal qual, i la resta de bytes (p.e., els     */
/* d'una imatge) es mostren com a punts, perquè no embrutin el terminal.        */
void AbocaASCII(const char *fitx, int n)
{
    int i;
    unsigned char c;
    printf("--- inici del fitxer (%d bytes) ---\n", n);
    for (i = 0; i < n; i++) {
        c = (unsigned char)fitx[i];
        if (c == '\n' || c == '\t' || (c >= 32 && c < 127))
            putchar(c);
        else if (c != '\r')
            putchar('.');
    }
    printf("\n--- fi del fitxer ---\n");
}

/* Desa els "n" bytes de "fitx" en un fitxer amb el mateix nom que "nom_fitx", */
/* però dins la carpeta on s'executa el C (el "/" inicial es treu). Si el nom   */
/* inclou carpetes, les crea. Escriu un text descriptiu a "TextRes".            */
/*                                                                              */
/* Retorna: 0 si tot va bé; -1 si no es pot desar.                              */
int DesaFitxer(const char *nom_fitx, const char *fitx, int n, char *TextRes)
{
    FILE *fp;
    const char *cami = nom_fitx + 1;
    if (cami[0] == '\0') {
        snprintf(TextRes, MAX_TEXTRES, "No es pot desar: el fitxer es diu /");
        return -1;
    }
    if (cami[0] == '/' || strstr(cami, "..") != NULL) {
        snprintf(TextRes, MAX_TEXTRES, "No es desa: el nom conte // al principi o ..");
        return -1;
    }
    CreaCarpetes(cami);
    fp = fopen(cami, "wb");
    if (fp == NULL) {
        snprintf(TextRes, MAX_TEXTRES, "No s'ha pogut desar %.120s: %s", cami, strerror(errno));
        return -1;
    }
    if (n > 0 && fwrite(fitx, 1, (size_t)n, fp) != (size_t)n) {
        fclose(fp);
        snprintf(TextRes, MAX_TEXTRES, "Error escrivint %.120s", cami);
        return -1;
    }
    fclose(fp);
    snprintf(TextRes, MAX_TEXTRES, "Fitxer desat com a %.120s (%d bytes)", cami, n);
    return 0;
}

/* Crea les carpetes que hi ha al camí relatiu "cami" (p.e., per a           */
/* "imatges/px.png" crea "imatges"). Si ja existeixen, no fa res.            */
void CreaCarpetes(const char *cami)
{
    char tmp[MAX_FITX];
    int i;
    snprintf(tmp, sizeof(tmp), "%s", cami);
    for (i = 1; tmp[i] != '\0'; i++) {
        if (tmp[i] == '/') {
            tmp[i] = '\0';
            mkdir(tmp, 0755);
            tmp[i] = '/';
        }
    }
}

/* Retorna els milisegons que han passat des de l'instant "t0" (MS4).        */
double MsDesde(const struct timeval *t0)
{
    struct timeval ara;
    gettimeofday(&ara, NULL);
    return (ara.tv_sec - t0->tv_sec) * 1000.0 + (ara.tv_usec - t0->tv_usec) / 1000.0;
}