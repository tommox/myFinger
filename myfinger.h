#include <utmp.h>
/* viene importata la struct utmp, con i relativi fields, del file /var/run/utmp 
 * e vengono definite le funzioni setutent, endutent, getutent e utmpname che servono per la lettura del file */

#include <pwd.h>
/* viene importata la struct passwd, con i relativi fields, del file /etc/passwd 
 * e vengono definite le funzioni setpwent, endpwent, getpwent e getpwnam che servono per la lettura del file */

#include <time.h> 
/* vengono definite le variabili, la struct tm e le varie funzioni per manipolare date e tempi */

typedef struct utente {
    char login[32];         /* login name; in utmp e passwd */
    char name[32];          /* real name: in passwd gecos */
    char tty[32];           /* tty device: in utmp */
    char host[32];          /* host name */
    long int login_time;    /* login time: in utmp serve come base di calcolo per la stampa di login time e idle time */               
    char office[6];         /* codice ufficio: in passwd gecos*/
    char office_phone[9];   /* telefono ufficio: in passwd gecos */
    char directory[32];     /* directory dello user: in passwd */
    char shell[16];         /* shell usata: in passwd */
    char home_phone[16];    /* telefono casa: in passwd */
  
} DATI;

/* la struct DATI contiene tutti i dati estratti a partire dai file utmp e passwd, 
 * che contribuiscono, direttamente o dopo elaborazione, all'output per il singolo utente */

