#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <limits.h>
#include <getopt.h>
#include "myfinger.h"                     
#define PATH_UTMP "/var/run/utmp"     /* file binario contenente gli utenti loggati e alcuni dati per il comando finger */ 
#define PATH_PASSWD "/etc/passwd"     /* file text contenente altri dati per il comando finger; anche utenti non loggati e realname */
#define PATH_PLAN ".plan"             /* il file serve per finger long format plus; se non esiste no Plan */
#define PATH_PROJECT ".project"       /* il file serve per finger long format; se non esiste No mail */

int n_user;                             // numero di user da includere neell'output 
short ut = 7;                           // ut_type da considerare                               

char user[256];                              // stringa della lista degli user 
int opt_l ,opt_m, opt_p, opt_s;
int l1, l2, l3;                         /* tre tipi di stampa: solo uno sarà attivato = 1 */
int header = 0;                             /* = 0 stampa titoli di testa solo all'inizio, = 1 no */
int find_pw, find_ut;                       /* = 0 se lo user non è stato trovato nei rispettivi file */
int nologin;                                /* = 0 non esiste username */
int len;
int ore, minuti, secondi;
struct utmp *put;                           // put puntatore al record del file utmp
struct passwd *pw;                          // pw puntatore al record del file passwd
time_t tlog;
double idle_time;
DATI *dut;                                  // dut puntatore alla struttura dei DATI UTENTE per la stampa
char nome[32];
char utente[32];
char *token;
char gecos[80];
char str_name[32];
char str_gecos[32];
char directory[32];
char namefile[32];
char plan[128];
FILE *pf;
char ad[128];
char dest[32];

/*-------------------------------------------------------------------------------------------------------------------------------*/
      
void user_command (int argc, char *argv[]) {
    /* concatena la stringa user con tutti gli utenti indicati nel comando finger */
    int k;
    strcpy(user,"");                // inizializza la stringa user
    strcat(user, argv[optind]);     // inserisce il primo user    
    for (k = optind + 1;k < argc; k++) {
        strcat(user,",");
        strcat(user, argv[k]);    
    }
    n_user = argc - optind;     // numero di user nella linea di comando
}
    // creo una lista di tutti gli user che devo stampare (dal comando)

/*-------------------------------------------------------------------------------------------------------------------------------*/

void user_utmp() {      
    /* concatena la stringa con tutti gli utenti loggati in utmp e calcola n_user */
    int  l = 0;                     // uso per mettere la virgola nella lista
    strcpy(user,"");                // inizializza la stringa user
    while (((put = getutent()) != 0)){
        if (put->ut_type == ut){    // se ut = 7 (utente)
            if (l > 0 ) {
                strcat(user,",");}
            strncpy(utente, put->ut_user,32); 
            strcat(user, utente);
        l++;
        }
    n_user = l;        
    }
}
    // creo una lista di user che prendo da utmp

/*-------------------------------------------------------------------------------------------------------------------------------*/  

/* gecos è una lista delimitata da "," che contiene 4 o 5 campi: i primi 4 servono per finger */

void leggi_gecos() {
    int ind = 0;
    char *token;
    char *rest = gecos;

    // Inizializza tutti i campi a stringa vuota
    strcpy(dut->name, "");
    strcpy(dut->office, "");
    strcpy(dut->office_phone, "");
    strcpy(dut->home_phone, "");

    // metti i dati corrispondenti
    while ((token = strsep(&rest, ",")) != NULL && ind < 4) {
        switch (ind) {
            case 0:
                strcpy(dut->name, token);
                break;
            case 1:
                strcpy(dut->office, token);
                break;
            case 2:
                strcpy(dut->office_phone, token);
                break;
            case 3:
                strcpy(dut->home_phone, token);
                break;
            default:
                break;
        }
        ind++;
    }
}

/*-------------------------------------------------------------------------------------------------------------------------------*/

void dati_stampa(){
    /* - legge i dati che servono per predisporre gli output del comando myfinger 
     * - trova se esiste il record corrispondente a username o realname e trasferisce i dati nella struct 
     *   dati_user; se nome = realname viene aggiornato user[i]che serve per la successiva ricerca di dati nel file utmp
     * - cerca in utmp il record corrispondente, se esiste (se no "no such user"), ed estrae i dati necessari */

    find_pw = 0;
    find_ut = 0;
    nologin = 0;
    len = strlen(nome);
    setpwent();

    strcpy(dest,"/home/");
    strcat(dest,nome);
    strcpy(directory, dest);
    strcpy(dut->directory, directory);          // creo il path directory
    
    while (((pw = getpwent())!= 0)){            /* estraggo i dati dal file passwd */
        memcpy(str_name, pw->pw_name, len);     // confronto dei nomi 
        memcpy(str_gecos,pw->pw_gecos,len);     // confronto nel gecos
        
        if ((memcmp(str_name, nome, len) == 0) || (memcmp(str_gecos, nome, len) == 0)){ // se nome corrisponde o è nel gecos
            find_pw = 1;        /* trovato l'username o il realname */
            strcpy (nome, pw->pw_name);
            strcpy(dut->login, pw->pw_name);
            strcpy(dut->shell, pw->pw_shell); 
            strcpy(gecos, pw->pw_gecos); 
            leggi_gecos();      /* estrai i dati dalla lista gecos */
            break;
            } 
        }
    setpwent();

    // caso di no nome specificato (utmp) 

    setutent();
    while ((put = getutent())!= 0){      /* estraggo i dati dal file utmp */
        long int tempo;
        if (put->ut_type != ut) continue;
        if (memcmp(put->ut_user, nome, len) == 0) {
            find_ut = 1;                 /* trovato l'username in utmp */
            strncpy(dut->tty, put->ut_line, 5);
            tempo = put->ut_tv.tv_sec;
            dut->login_time = tempo;
            strncpy(dut->host, put->ut_host, 32);
            break;            
            } 
     }
    setutent();
}

/*-------------------------------------------------------------------------------------------------------------------------------*/

void stampa(){
   /* elabora e stampa gli output */

    // inizializzazione di tutti i dati per il tempo
    char buf_log [20];
    char buf_idle [22]; 
    struct tm *logti;   /* login time struct tm */
    time_t start, end;  /* star login time, end current time */
    end = time(NULL);   /* calendar time time_t */
    logti = localtime (&dut->login_time);        /* struct tm del login time */
    start = mktime(logti);     /* local login time */
    idle_time = difftime(end, start); /* differenza in secondi end - start: double */ 
    ore = idle_time / 3600;
    minuti = (idle_time - ore * 3600) / 60;
    secondi = idle_time - ore * 3600 - minuti * 60;
    strftime(buf_log,12,"%b %d %H:%M",logti);           // costruisco la stringa del tempo (short)
    char ll_time[25];
    strftime(ll_time,25,"%a %b %d %H:%M (%Z)",logti);   // costruisco la stringa del tempo (long)
      
    switch(l1){

    case 1: /* inizializzazione stampa SHORT format l1 */

        if (header == 0) {      /* titoli di testa */
            printf ("Login\t Name\t         Tty\tIdle    Login Time          Office  Office Phone\n");
            header = 1;
        }
        if (find_ut == 0 || find_pw == 0){      /* username non trovato */
            printf ("finger:%.10s: no such user.\n", nome);
            break;
        }
        if (nologin == 1){       /* username trovato in passwd ma non in utmp, non loggato */
            printf ("%-.10s %-.10s          *          *   No login      (:%-.8s) %-.12s\n", dut->login, dut->name, dut->office, dut->office_phone);
            break;
        }
        /* stampa SHORT standard */
        if (ore > 0) sprintf (buf_idle,"%.2d:%.2d",ore, minuti);
        if (ore == 0) sprintf (buf_idle,"%2d:%2d",minuti,secondi);
        strftime(buf_log, 20, "%b %d %H:%M",logti);
        printf("%-5s\t %-7s\t %-5s  %-7s %-7s %-6s %-7s %-10s\n", 
               dut->login, 
               dut->name, 
               dut->tty, 
               buf_idle, 
               buf_log, 
               dut->host, 
               dut->office, 
               dut->office_phone);
        break;

    case 0: /* stampa con LONG format l2 e l2 plus (con plan) */  

        if (find_ut == 0 || find_pw == 0){      /* username non trovato */
            printf ("finger:%.10s: no such user.\n", nome);
            break;
        }
        if (nologin == 1){       /* username trovato in passwd ma non in utmp, non loggato */
            printf("Login: %-15s  \t\t\tName: %-15s\n", dut->login, dut->name);
            printf("Directory: %-15s  \t\t\tShell: %-15s\n", directory, dut->shell);
            printf("Office: %s, %s \t\t\t\tHome Phone: %-16s\n", dut->office, dut->office_phone, dut->home_phone);
            printf("On since %-22s on %s from %s\n", ll_time, dut->tty, dut->host);
            printf("Never logged in\n");
            printf("No mail\n");        
            printf("No Plan\n");
            break;
        }
        /* stampa LONG standard */
        if (ore > 0) sprintf(buf_idle, "%2d hours %2d minutes", ore, minuti);
        if (ore == 0) sprintf(buf_idle, "%2d minutes %2d seconds", minuti, secondi);
        printf("Login: %-15s  \t\t\tName: %-15s\n", dut->login, dut->name);                                         /* riga 1 */
        printf("Directory: %-15s  \t\t\tShell: %-15s\n", directory, dut->shell);                                    /* riga 2 */
        printf("Office: %s, %s \t\t\t\tHome Phone: %-16s\n", dut->office, dut->office_phone, dut->home_phone);      /* riga 3 */
        printf("On since %-22s on %s from %s\n", ll_time, dut->tty, dut->host);                                     /* riga 4 */
        printf(" %-20s idle\n", buf_idle);                                                                          /* riga 5 */
        printf("No mail\n");
        strcpy(namefile, strcat(dut->directory, "/.plan"));
        pf = fopen(namefile, "r");
        if (pf == NULL) {
            printf("No Plan\n\n");
        } else {
            fscanf(pf, "%127s", ad); // Read up to 127 characters to avoid buffer overflow
            strncpy(plan, ad, 128);
            printf("Plan:  %-32s\n", plan);
            fclose(pf);
        }
        break;
        
        default:
        return;
    }
}

/*-------------------------------------------------------------------------------------------------------------------------------*/

int main (int argc, char *argv[]){
    int car;
    l1 = l2 = l3 = 0;
    opt_l = opt_m = opt_p = opt_s = 0;
    dut = malloc(sizeof(DATI));                 // dati utente

    while ((car = getopt(argc, argv, "lmps"))!= -1) {        /* "lmps" sono i caratteri legittimi */

        if (car == 'l') opt_l = 1;           /* è stata inserita l'opzione l */
        if (car == 'm') opt_m = 1;           /* è stata inserita l'opzione m */
        if (car == 'p') opt_p = 1;           /* è stata inserita l'opzione p */
        if (car == 's') opt_s = 1;           /* è stata inserita l'opzione s */   
    }
        if (opt_l == 1 && opt_p == 0){
            l2 = 1;
            }               
        if (opt_l == 1 && opt_p == 1){ 
            l3 = 1;
            }               
        if (opt_l == 0){ 
            l1 = 1; 
            }                             
                                    /* optind è l'indice di argv successivo all'ultima opzione */
    n_user = argc - optind;         /* n_user è quindi il numero di username  indicati nel comando myfinger */
   
/* dopo aver interpretato le opzioni della linea di comando, si procede alla predisposizione di tutti i dati 
 * che serviranno per l'elaborazione dell'output */

    if (n_user != 0) user_command(argc, argv);      /* genera il vettore user contenente gli utenti indicati nel command) */ 
    
    else {user_utmp();}                              /* inserisce nel vettore user tutti gli utenti loggati in utmp */      
    
    /* con il vettore user si procede, per ciascun utente richiesto, alla lettura dei dati da utmp e passwd e alla loro stampa */
    int i;
    setpwent();                         // apro passwd
    setutent();                         // apro utmp
    int shift = 0;
    for (i = 0; i < n_user; i++) {
        token = strtok(user + shift, ",");
        strcpy(nome, token);
        shift += strlen(nome) + 1;
        dati_stampa (); /* per ogni utente la funzione cerca nei file passwd e utmp i dati per la stampa */
        stampa ();
        }
    endpwent();                         // chiudo passwd
    endutent();                         // chiudo utmp
    free(dut);                          // libero dati utente

    return (0);
}
