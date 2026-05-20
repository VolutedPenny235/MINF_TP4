// Mc32Gest_SerComm.C
// fonction d'émission et de réception des message
// transmis en USB CDC
// Canevas TP4 SLO2 2015-2015


#include "app.h"
#include "Mc32gest_SerComm.h"
#include "DefMenuGen.h"

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

const char ParamGenFormes[4] = {'S', 'T', 'D', 'C'};

// Fonction de reception  d'un  message
// Met à jour les paramètres du generateur a partir du message recu
// Format du message
//  !S=TF=2000A=10000O=+5000W=0#
//  !S=PF=2000A=10000O=-5000100W=1#

bool GetMessage(int8_t *USBReadBuffer, S_ParamGen *pParam, bool *SaveTodo)
{
    S_ParamGen localValues = {0}; //Valeures temporaires 
    localValues.Magic = MAGIC;  //obligatoir sinon erreur lors de memcpy()
    
    //Vérifie si la trame commence par '!'
    if (USBReadBuffer[0] != '!')
    {
        return false;
    }
    
    //Check la fin de la trame
    if (strchr((const char *)USBReadBuffer, '#') == NULL)
    {
        return false;
    }

    //Recherche des positions (pointeurs)
    char *S_PosVal = strstr((char*)USBReadBuffer, "S=");
    char *F_PosVal = strstr((char*)USBReadBuffer, "F=");
    char *A_PosVal = strstr((char*)USBReadBuffer, "A=");
    char *O_PosVal = strstr((char*)USBReadBuffer, "O=");
    char *W_PosVal = strstr((char*)USBReadBuffer, "W=");
    
    // Vérification si trame conforme
    if (!S_PosVal || !F_PosVal || !A_PosVal || !O_PosVal || !W_PosVal)
    {
        return false;
    }

    //Forme du signal
    char Sinwave_char = *(S_PosVal + START_MSG_POS);

    switch (Sinwave_char)
    {
        case 'T':
            localValues.Forme = SignalTriangle;
            break;

        case 'S':
            localValues.Forme = SignalSinus;
            break;

        case 'C':
            localValues.Forme = SignalCarre;
            break;

        case 'D':
            localValues.Forme = SignalDentDeScie;
            break;

        default:
            return false; //Annule si valeure invalide
    }

    //Fréquence
    localValues.Frequence = atoi(F_PosVal + START_MSG_POS);
    if(localValues.Frequence < 20 && localValues.Frequence > 2000)
    {
        return false;
    }

    //Amplitude
    localValues.Amplitude = atoi(A_PosVal + START_MSG_POS);
    if(localValues.Amplitude < 0 && localValues.Amplitude > 10000)
    {
        return false;
    }
    
    //Offset
    localValues.Offset = atoi(O_PosVal + START_MSG_POS);
    if(localValues.Offset < -5000 && localValues.Offset > 5000)
    {
        return false;
    }
    
    memcpy(pParam, &localValues, sizeof(localValues));  //où , quoi , combien

    // --- Sauvegarde ---
    *SaveTodo = atoi(W_PosVal + START_MSG_POS);

    return true;
}  // GetMessage => si false trame invalide => si true message lu correctement


// Fonction d'envoi d'un  message
// Rempli le tampon d'émission pour USB en fonction des paramètres du générateur
// Format du message
// !S=TF=2000A=10000O=+5000D=25WP=0#
// !S=TF=2000A=10000O=+5000D=25WP=1#    // ack sauvegarde

void SendMessage(int8_t *USBSendBuffer, S_ParamGen *pParam, bool Saved )
{
   //Gestion de la mise en forme de la trame
    sprintf((char*) USBSendBuffer, "!S=%cF=%dA=%dO=%+dWP=%d#", ParamGenFormes[pParam->Forme], pParam->Frequence, pParam->Amplitude, pParam->Offset, Saved);
   
} // SendMessage
