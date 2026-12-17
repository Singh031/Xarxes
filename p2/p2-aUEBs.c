/**************************************************************************/
/*                                                                        */
/* L'aplicació UEB amb sockets TCP/IP                                     */
/* Fitxer aUEB.c que implementa la capa d'aplicació de UEB, sobre la      */
/* cap de transport TCP (fent crides a la "nova" interfície de la         */
/* capa TCP o "nova" interfície de sockets TCP), en la part servidora.    */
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

#include "p2-tTCP.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/time.h>

/* Definició de constants, p.e., XYZ                                      */

/* #define XYZ       1500                                                 */

#define MAX_TEXTRES 200 /* longitud màxima de TextRes (incloent '\0')     */
#define MAX_INFO1 9999 /* longitud màxima del camp info1 d'un missatge    */
#define LON_CAP 7     /* longitud de la capçalera PUEB: tipus(3)+long1(4) */

/* Declaració de funcions INTERNES, és a dir, funcions que es fan servir  */
/* només en aquest fitxer, p.e., int FuncioInterna(arg1, arg2...);        */
/* Les seves definicions es troben al final del fitxer però les seves     */
/* declaracions es troben a l'inici del fitxer (i així les funcions       */
/* són conegudes des de l'inici fins al final del fitxer).                */

/* int FuncioInterna(arg1, arg2...);                                      */

int ConstiEnvMis(int SckCon, const char *tipus, const char *info1, int long1);
int RepiDesconstMis(int SckCon, char *tipus, char *info1, int *long1);
int RepiExactes(int SckCon, char *bytes, int n);
void TextErrorSock(char *TextRes, const char *crida);
int EnviaERR(int SckCon, const char *info);

/* Definició de funcions EXTERNES, és a dir, funcions que es criden des   */
/* d'altres fitxers, p.e., int UEBs_FuncioExterna(arg1, arg2...) { }      */
/* En termes de capes de l'aplicació, aquest conjunt de funcions externes */
/* formen la interfície de la capa UEB, en la part client.                */

/* Descripció de la funció, dels arguments, valors de retorn, etc.        */
/* int UEBs_FuncioExterna(arg1, arg2...)
{
	
} */

/* Inicia el S UEB: crea un nou socket TCP "servidor" a una @IP local     */
/* qualsevol i al #port TCP “portTCPser”. Escriu l'identificador del      */
/* socket creat a "SckEsc".                                               */
/* Escriu un text que descriu el resultat de la funció a "TextRes".       */
/*                                                                        */
/* "TextRes" és un "string" de C (vector de chars imprimibles acabat en   */
/* '\0') d'una longitud màxima de 200 chars (incloent '\0').              */
/*                                                                        */
/* Retorna:                                                               */
/*  0 si tot va bé;                                                       */
/* -1 si hi ha un error en la interfície de sockets.                      */
int UEBs_IniciaServ(int *SckEsc, int portTCPser, char *TextRes)
{
	int sck;
    sck = TCP_CreaSockServidor("0.0.0.0", portTCPser);
    if (sck == -1) {
        TextErrorSock(TextRes, "TCP_CreaSockServidor");
        return -1;
    }
    *SckEsc = sck;
    snprintf(TextRes, MAX_TEXTRES, "Servidor UEB iniciat al port TCP %d", portTCPser);
    return 0;
}

/* Accepta una connexió d'un C UEB que arriba a través del socket TCP     */
/* "servidor" d'identificador "SckEsc".                                   */
/* Escriu un text que descriu el resultat de la funció a "TextRes".       */
/*                                                                        */
/* "TextRes" és un "string" de C (vector de chars imprimibles acabat en   */
/* '\0') d'una longitud màxima de 200 chars (incloent '\0').              */
/*                                                                        */
/* Retorna:                                                               */
/*  l'identificador del socket TCP connectat si tot va bé;                */
/* -1 si hi ha un error a la interfície de sockets.                       */
int UEBs_AcceptaConnexio(int SckEsc, char *TextRes)
{
	char iprem[16];
    int portrem, scon;
    scon = TCP_AcceptaConnexio(SckEsc, iprem, &portrem);
    if (scon == -1) {
        TextErrorSock(TextRes, "TCP_AcceptaConnexio");
        return -1;
    }
    snprintf(TextRes, MAX_TEXTRES, "Connexio acceptada del client %s:%d", iprem, portrem);
    return scon;
}

/* Serveix una petició UEB d'un C a través de la connexió TCP             */
/* d'identificador "SckCon". A "TipusPeticio" hi escriu el tipus de       */
/* petició (p.e., OBT) i a "NomFitx" el nom del fitxer de la petició.     */
/* Escriu un text que descriu el resultat de la funció a "TextRes".       */
/*                                                                        */
/* "TipusPeticio" és un "string" de C (vector de chars imprimibles acabat */
/* en '\0') d'una longitud de 4 chars (incloent '\0').                    */
/* "NomFitx" és un "string" de C (vector de chars imprimibles acabat en   */
/* '\0') d'una longitud <= 10000 chars (incloent '\0').                   */
/* "TextRes" és un "string" de C (vector de chars imprimibles acabat en   */
/* '\0') d'una longitud màxima de 200 chars (incloent '\0').              */
/*                                                                        */
/* Retorna:                                                               */
/*  0 si el fitxer existeix al servidor;                                  */
/*  1 la petició és ERRònia (p.e., el fitxer no existeix);                */
/* -1 si hi ha un error a la interfície de sockets;                       */
/* -2 si protocol és incorrecte (longitud camps, tipus de peticio, etc.); */
/* -3 si l'altra part tanca la connexió;                                  */
/* -4 si hi ha problemes amb el fitxer de la petició (p.e., nomfitxer no  */
/*  comença per /, fitxer no es pot llegir, fitxer massa gran, etc.).     */
int UEBs_ServeixPeticio(int SckCon, char *TipusPeticio, char *NomFitx, char *TextRes)
{
	char tipus[4];
    char info1[MAX_INFO1 + 1];
    char fitxer[MAX_INFO1 + 1];
    const char *msgErr = "1 fitxer no trobat";
    int long1, res, fd, n, e;
    struct timeval t0, t1;
    double temps;
    TipusPeticio[0] = '\0';
    NomFitx[0] = '\0';
    res = RepiDesconstMis(SckCon, tipus, info1, &long1);
    if (res == -1) {
        TextErrorSock(TextRes, "TCP_Rep");
        return -1;
    }
    if (res == -2) {
        snprintf(TextRes, MAX_TEXTRES, "Missatge PUEB incorrecte (tipus o longitud)");
        return -2;
    }
    if (res == -3) {
        snprintf(TextRes, MAX_TEXTRES, "El client ha tancat la connexio");
        return -3;
    }
    strcpy(TipusPeticio, tipus);
    if (strcmp(tipus, "OBT") != 0) {
        snprintf(TextRes, MAX_TEXTRES, "Tipus de peticio %s incorrecte (s'esperava OBT)", tipus);
        return -2;
    }
    memcpy(NomFitx, info1, long1);
    NomFitx[long1] = '\0';
    if (long1 == 0 || NomFitx[0] != '/') {
        if (EnviaERR(SckCon, "2 el nom del fitxer ha de comencar per /") == -1) {
            TextErrorSock(TextRes, "TCP_Envia");
            return -1;
        }
        snprintf(TextRes, MAX_TEXTRES, "Peticio erronia: el nom del fitxer no comenca per /");
        return 1;
    }
    if (NomFitx[1] == '/' || strstr(NomFitx, "..") != NULL) {
        if (EnviaERR(SckCon, msgErr) == -1) {
            TextErrorSock(TextRes, "TCP_Envia");
            return -1;
        }
        snprintf(TextRes, MAX_TEXTRES, "Nom de fitxer no permes (conte .. o comenca per //): %.100s", NomFitx);
        return 1;
    }
    fd = open(NomFitx + 1, O_RDONLY);
    if (fd == -1) {
        e = errno;
        if (e == ENOENT || e == ENOTDIR) {
            res = EnviaERR(SckCon, msgErr);
            if (res == -1) {
                TextErrorSock(TextRes, "TCP_Envia");
                return -1;
            }
            snprintf(TextRes, MAX_TEXTRES, "Fitxer %s no trobat", NomFitx);
            return 1;
        }
        snprintf(TextRes, MAX_TEXTRES, "No es pot obrir %s: %s", NomFitx, strerror(e));
        return -4;
    }
    n = read(fd, fitxer, MAX_INFO1 + 1);
    e = errno;
    close(fd);
    if (n == -1) {
        snprintf(TextRes, MAX_TEXTRES, "No es pot llegir %s: %s", NomFitx, strerror(e));
        return -4;
    }
    if (n > MAX_INFO1) {
        if (EnviaERR(SckCon, "3 fitxer massa gran") == -1) {
            TextErrorSock(TextRes, "TCP_Envia");
            return -1;
        }
        snprintf(TextRes, MAX_TEXTRES, "Fitxer %.100s massa gran (maxim %d bytes)", NomFitx, MAX_INFO1);
        return 1;
    }
    gettimeofday(&t0, NULL);
    res = ConstiEnvMis(SckCon, "COR", fitxer, n);
    gettimeofday(&t1, NULL);
    if (res == -1) {
        TextErrorSock(TextRes, "TCP_Envia");
        return -1;
    }
    if (res == -2) {
        snprintf(TextRes, MAX_TEXTRES, "Error construint el missatge COR");
        return -2;
    }
    temps = (t1.tv_sec - t0.tv_sec) * 1000.0 + (t1.tv_usec - t0.tv_usec) / 1000.0;
    if (temps > 0.0)
        snprintf(TextRes, MAX_TEXTRES, "Fitxer %.80s servit (%d bytes) en %.3f ms, vef %.2f Mbit/s",
                 NomFitx, n, temps, (n * 8.0) / (temps * 1000.0));
    else
        snprintf(TextRes, MAX_TEXTRES, "Fitxer %.80s servit (%d bytes) en menys d'1 microsegon", NomFitx, n);

    return 0;
}

/* Tanca la connexió TCP d'identificador "SckCon".                        */
/* Escriu un text que descriu el resultat de la funció a "TextRes".       */
/*                                                                        */
/* "TextRes" és un "string" de C (vector de chars imprimibles acabat en   */
/* '\0') d'una longitud màxima de 200 chars (incloent '\0').              */
/*                                                                        */
/* Retorna:                                                               */
/*   0 si tot va bé;                                                      */
/*  -1 si hi ha un error a la interfície de sockets.                      */
int UEBs_TancaConnexio(int SckCon, char *TextRes)
{
	if (TCP_TancaSock(SckCon) == -1) {
        TextErrorSock(TextRes, "TCP_TancaSock");
        return -1;
    }
    snprintf(TextRes, MAX_TEXTRES, "Connexio tancada");
    return 0;
}

/* Donat el socket TCP “connectat” d’identificador “SckCon”, troba        */
/* l’adreça del socket local, omplint “IPloc” i “portTCPloc” amb          */
/* respectivament, la seva @IP i #port TCP, i troba l'adreça del socket   */
/* remot amb qui està connectat, omplint “IPrem” i  “portTCPrem” amb      */
/* respectivament, la seva @IP i #port TCP.                               */
/* Escriu un text que descriu el resultat de la funció a "TextRes".       */
/*                                                                        */
/* "IPloc" i "IPrem" són "strings" de C (vector de chars imprimibles      */
/* acabats en '\0') d'una longitud màxima de 16 chars (incloent '\0').    */
/* "TextRes" és un "string" de C (vector de chars imprimibles acabat en   */
/* '\0') d'una longitud màxima de 200 chars (incloent '\0').              */
/*                                                                        */
/* Retorna:                                                               */
/*   0 si tot va bé;                                                      */
/*  -1 si hi ha un error a la interfície de sockets.                      */
int UEBs_TrobaAdrSckConnexio(int SckCon, char *IPloc, int *portTCPloc, char *IPrem, int *portTCPrem, char *TextRes)
{
    if (TCP_TrobaAdrSockLoc(SckCon, IPloc, portTCPloc) == -1) {
        TextErrorSock(TextRes, "TCP_TrobaAdrSockLoc");
        return -1;
    }
    if (TCP_TrobaAdrSockRem(SckCon, IPrem, portTCPrem) == -1) {
        TextErrorSock(TextRes, "TCP_TrobaAdrSockRem");
        return -1;
    }
    snprintf(TextRes, MAX_TEXTRES, "Adreces dels sockets trobades");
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

/* "Construeix" un missatge de PUEB a partir dels seus camps tipus,       */
/* long1 i info1, escrits, respectivament a "tipus", "long1" i "info1"    */
/* (que té una longitud de "long1" bytes), i l'envia a través del         */
/* socket TCP “connectat” d’identificador “SckCon”.                       */
/*                                                                        */
/* "tipus" és un "string" de C (vector de chars imprimibles acabat en     */
/* '\0') d'una longitud de 4 chars (incloent '\0').                       */
/* "info1" és un vector de chars (bytes) qualsevol (recordeu que en C,    */
/* un char és un enter de 8 bits) d'una longitud <= 9999 bytes.           */
/*                                                                        */
/* Retorna:                                                               */
/*  0 si tot va bé;                                                       */
/* -1 si hi ha un error a la interfície de sockets;                       */
/* -2 si protocol és incorrecte (longitud camps, tipus de peticio).       */
int ConstiEnvMis(int SckCon, const char *tipus, const char *info1, int long1)
{
	char mis[LON_CAP + MAX_INFO1];
    char lon[5];
    int total, enviats, n;
    if (strcmp(tipus, "OBT") != 0 && strcmp(tipus, "COR") != 0 && strcmp(tipus, "ERR") != 0)
        return -2;
    if (long1 < 0 || long1 > MAX_INFO1)
        return -2;
    memcpy(mis, tipus, 3);
    snprintf(lon, sizeof(lon), "%.4d", long1);
    memcpy(mis + 3, lon, 4);
    memcpy(mis + LON_CAP, info1, long1);
    total = LON_CAP + long1;
    enviats = 0;
    while (enviats < total) {
        n = TCP_Envia(SckCon, mis + enviats, total - enviats);
        if (n == -1) return -1;
        enviats += n;
    }
    return 0;
}

/* Rep a través del socket TCP “connectat” d’identificador “SckCon” un    */
/* missatge de PUEB i el "desconstrueix", és a dir, obté els seus camps   */
/* tipus, long1 i info1, que escriu, respectivament a "tipus", "long1"    */
/* i "info1" (que té una longitud de "long1" bytes).                      */
/*                                                                        */
/* "tipus" és un "string" de C (vector de chars imprimibles acabat en     */
/* '\0') d'una longitud de 4 chars (incloent '\0').                       */
/* "info1" és un vector de chars (bytes) qualsevol (recordeu que en C,    */
/* un char és un enter de 8 bits) d'una longitud <= 9999 bytes.           */
/*                                                                        */
/* Retorna:                                                               */
/*  0 si tot va bé,                                                       */
/* -1 si hi ha un error a la interfície de sockets;                       */
/* -2 si protocol és incorrecte (longitud camps, tipus de peticio);       */
/* -3 si l'altra part tanca la connexió.                                  */
int RepiDesconstMis(int SckCon, char *tipus, char *info1, int *long1)
{
	char lon[5];
    int res, i;
    res = RepiExactes(SckCon, tipus, 3);
    if (res != 0) return res;
    tipus[3] = '\0';
    if (strcmp(tipus, "OBT") != 0 && strcmp(tipus, "COR") != 0 && strcmp(tipus, "ERR") != 0)
        return -2;
    res = RepiExactes(SckCon, lon, 4);
    if (res != 0) return res;
    for (i = 0; i < 4; i++)
        if (lon[i] < '0' || lon[i] > '9') return -2;
    lon[4] = '\0';
    *long1 = atoi(lon);
    res = RepiExactes(SckCon, info1, *long1);
    if (res != 0) return res;
    return 0;
}

/* Rep exactament "n" bytes pel socket TCP connectat "SckCon" i els escriu */
/* a "bytes". Repeteix TCP_Rep fins tenir-los tots, perquè TCP és orientat */
/* a flux: un TCP_Rep pot retornar menys bytes dels demanats.              */
/*                                                                        */
/* Retorna:                                                               */
/*   0 si ha rebut els n bytes;                                           */
/*  -1 si hi ha un error a la interfície de sockets;                      */
/*  -3 si l'altra part tanca la connexió.                                 */
int RepiExactes(int SckCon, char *bytes, int n)
{
    int rebuts = 0, r;
    while (rebuts < n) {
        r = TCP_Rep(SckCon, bytes + rebuts, n - rebuts);
        if (r == -1) return -1;
        if (r == 0) return -3;
        rebuts += r;
    }
    return 0;
}

/* Escriu a "TextRes" un text "crida(): text de l'S.O. (errno = codi)" que */
/* descriu l'error de la darrera crida de sockets.                         */
void TextErrorSock(char *TextRes, const char *crida)
{
    int codi;
    char *text;
    text = T_ObteTextRes(&codi);
    snprintf(TextRes, MAX_TEXTRES, "%s(): %s (errno = %d)", crida, text, codi);
}

/* MS3: envia un missatge PUEB ERR amb "info" a info1 (p.e., "1 fitxer no       */
/* trobat": un codi, un espai i un text). Retorna el mateix que ConstiEnvMis.   */
int EnviaERR(int SckCon, const char *info)
{
    return ConstiEnvMis(SckCon, "ERR", info, (int)strlen(info));
}