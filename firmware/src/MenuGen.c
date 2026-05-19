// Tp3  manipulation MenuGen avec PEC12
// C. HUBER  10/02/2015 pour SLO2 2014-2015
// Fichier MenuGen.c
// Gestion du menu  du générateur
// Traitement cyclique à 10 ms

#include <stdint.h>                   
#include <stdbool.h>
#include "MenuGen.h"
#include "DefMenuGen.h"
#include "Generateur.h"
#include "GesPec12.h"
#include "Mc32DriverLcd.h"
#include "bsp.h"
#include "Mc32Debounce.h"
#include "GesBtn.h"
#include "Mc32gestI2cSeeprom.h"
#include "Mc32_I2cUtilCCS.h"

const char MenuFormes[4][21] = { "Sinus     ", "Triangle  ", "DentDeScie", "Carre     " };
const char MenuPtr[2] = { '*', '?'};
const char MenuPtrRemote[2] = { '#', ' '};

S_MenuState MenuState = {0};
uint8_t saveScreenDisplayDelay;

// Initialisation du menu et des paramètres
void MENU_Initialize(S_ParamGen *pParam)
{
    S_ParamGen pParamRead ;
    
    I2C_ReadSEEPROM(&pParamRead,0x00,sizeof(pParamRead));
    
    if(pParamRead.Magic == MAGIC
       && (pParamRead.Frequence >= 20 && pParamRead.Frequence <= 2000)
       && (pParamRead.Amplitude >= 0 && pParamRead.Amplitude <= 10000)
       && (pParamRead.Offset >= -5000 && pParamRead.Offset <= 5000))
    {
        *pParam = pParamRead;
    } else {
        pParam->Forme = 0;
        pParam->Frequence = 60;
        pParam->Amplitude = 5000;
        pParam->Offset = 0;
        pParam->Magic = MAGIC;
    }
    
    MenuState.MenuPreviousScreen = 1;   //pour le premier affichage du menu
    MenuState.PreviousUsbState = 1; //au cas où on start la carte directement en remote
    saveScreenDisplayDelay = 200;
    
}

// Execution du menu, appel cyclique depuis l'application
void MENU_Execute(S_ParamGen *pParam, bool local)
{
    static S_ParamGen pParamScnd = {0};
  
    /*******GESTION PREMIèRE COLONNE REMOTE OU LOCALE*******/
    if(MenuState.PreviousUsbState != local){
        MenuState.PreviousUsbState = local;
        
        MenuState.MenuScreen = 0;
        MenuState.MenuPreviousScreen = 1;
        saveScreenDisplayDelay = 201;
        
        Pec12ClearAll();
        BtnClearAll();
        
        lcd_bl_on();
    }
    
    /****************QUAND ON CHANGE DE MENU***************/
    if(MenuState.MenuScreen != MenuState.MenuPreviousScreen){
        if(saveScreenDisplayDelay <= 200)
            saveScreenDisplayDelay ++;
                
        switch(MenuState.MenuScreen){
            case 0 :    //settings menu
                if(saveScreenDisplayDelay > 200){
                    lcd_gotoxy(1,1);
                    printf_lcd ("%cForme = %s",MenuPtrRemote[(uint8_t)local],MenuFormes[pParam->Forme]);
                    lcd_gotoxy(1,2);
                    printf_lcd ("%cFreq [Hz] =  %-6d",MenuPtrRemote[(uint8_t)local],pParam->Frequence);
                    lcd_gotoxy(1,3);
                    printf_lcd ("%cAmpl [mV] = %-5d",MenuPtrRemote[(uint8_t)local],pParam->Amplitude);
                    lcd_gotoxy(1,4);
                    printf_lcd ("%cOffset [mV] = %-5d",MenuPtrRemote[(uint8_t)local],pParam->Offset);   
                    MenuState.MenuPreviousScreen = MenuState.MenuScreen;
                    MenuState.UpdatePtrFlag = (1*(uint8_t)local);
                    pParamScnd = *pParam;
                }
                break;
                
            case 1 :    //save menu(appui long)
                lcd_ClearLine(1);
                printf_lcd ("\n   Sauvegarde ?     ");
                lcd_gotoxy(1,3);
                printf_lcd ("   (appui long)     ");
                lcd_ClearLine(4);
                MenuState.MenuPreviousScreen = MenuState.MenuScreen;
                break;
                
            case 2 :    //save ANNULEE!
                printf_lcd ("\n Sauvegarde ANNULEE!" );
                lcd_ClearLine(3);
                saveScreenDisplayDelay = 0;
                MenuState.MenuPreviousScreen = MenuState.MenuScreen;
                MenuState.MenuScreen = 0;
                break;
                
            case 3 :    //Save OK
                I2C_WriteSEEPROM(pParam,0x00,sizeof(*pParam));//execute sauvegarde dans flash externe
                if(!local){
                    lcd_ClearLine(1);
                    lcd_ClearLine(4);
                }
                lcd_ClearLine(3);
                printf_lcd ("\n  Sauvegarde OK !   ");
                saveScreenDisplayDelay = 0;
                MenuState.MenuPreviousScreen = MenuState.MenuScreen;
                MenuState.MenuScreen = 0;
                break;
                
            default :
                
                break;
        }
    }
    
    if(local){  /***************************LOCAL****************************/
        
        /*******GESTION INACTIVITé AVEC BACKLIGHT********/
        if((BtnNoActivity() && Pec12NoActivity()) > MenuState.Previousactivity){   //passer à l'état inactif
            lcd_bl_off();
            MenuState.Previousactivity = 1;
        } else if ((BtnNoActivity() && Pec12NoActivity()) < MenuState.Previousactivity){ //passer à l'état actif
            lcd_bl_on();
            MenuState.Previousactivity = 0;
        }
    
        /********GESTION DE L APPUIE SIMPLE SUR LE PEC12*********/
        if(Pec12IsOK()){
            Pec12ClearOK();
            if(MenuState.MenuScreen == 1){
                MenuState.MenuScreen ++;
            } else if (MenuState.MenuPreviousScreen == 0) {
                MenuState.Ptrstate ++ ;
                MenuState.UpdatePtrFlag = 1;

                if(pParamScnd.Frequence != pParam->Frequence){
                    GENSIG_UpdatePeriode(&pParamScnd);
                } else {
                    GENSIG_UpdateSignal(&pParamScnd);
                }

                *pParam = pParamScnd;
            }
        }

        /*********GESTION DU ESCAPE AVEC LE PEC12*********/
        if(Pec12IsESC()){
            Pec12ClearESC();
            if(MenuState.MenuScreen == 1){
                MenuState.MenuScreen ++;
            } else if (MenuState.MenuPreviousScreen == 0) {
                pParamScnd = *pParam;
                if(MenuState.Ptrstate){
                    MenuState.UpdatePtrFlag = 1;
                    MenuState.UpdateScreenWithBackup = 1;
                }
                Pec12ClearPlus();
                Pec12ClearMinus();
            }
        }

        /********GESTION DE L'AFFICHAGE DES VALEURS ********/
        if(MenuState.Ptrstate){ //edit mod
            switch (MenuState.LineAddr){
                case 0:                                 //ligne forme
                    if(Pec12IsPlus()){
                        Pec12ClearPlus();
                        if(pParamScnd.Forme < SignalCarre)
                          pParamScnd.Forme ++;  
                    } else if (Pec12IsMinus()){
                        Pec12ClearMinus();
                        if(pParamScnd.Forme > SignalSinus)
                            pParamScnd.Forme--;
                    } 
                    lcd_gotoxy(10,(MenuState.LineAddr + 1));
                    printf_lcd ("%s",MenuFormes[pParamScnd.Forme]);
                    break;

                case 1:                                 //ligne Frequence
                    if(Pec12IsPlus()){
                        Pec12ClearPlus();
                        pParamScnd.Frequence += 20;
                        if(pParamScnd.Frequence > 2000)
                            pParamScnd.Frequence = 20;
                    } else if (Pec12IsMinus()){
                        Pec12ClearMinus();
                        pParamScnd.Frequence -= 20;
                        if(pParamScnd.Frequence < 20)
                            pParamScnd.Frequence = 2000;   
                    } 
                    lcd_gotoxy(15,(MenuState.LineAddr + 1));
                    printf_lcd ("%-4d",pParamScnd.Frequence);
                    break;

                case 2:                                 //ligne Amplitude
                    if(Pec12IsPlus()){
                        Pec12ClearPlus();
                        pParamScnd.Amplitude += 100;
                        if(pParamScnd.Amplitude > 10000)
                            pParamScnd.Amplitude = 0;
                    } else if (Pec12IsMinus()){
                        Pec12ClearMinus();
                        pParamScnd.Amplitude -= 100;
                        if(pParamScnd.Amplitude < 0)
                            pParamScnd.Amplitude = 10000; 
                    } 
                    lcd_gotoxy(14,(MenuState.LineAddr + 1));
                    printf_lcd ("%-5d",pParamScnd.Amplitude);
                    break;

                case 3:                                 //ligne Offset
                    if(Pec12IsPlus()){
                        Pec12ClearPlus();
                        if(pParamScnd.Offset < 5000)
                            pParamScnd.Offset += 100;
                    } else if (Pec12IsMinus()){
                        Pec12ClearMinus();
                        if(pParamScnd.Offset > -5000)
                            pParamScnd.Offset -= 100;
                    } 
                    lcd_gotoxy(16,(MenuState.LineAddr + 1));
                    printf_lcd ("%-5d",pParamScnd.Offset);
                    break;

                default:

                    break;
            }

            if(MenuState.UpdateScreenWithBackup){
                MenuState.Ptrstate = 0;
                MenuState.UpdateScreenWithBackup = 0;
            }

        } else {     
            /*********LECTURE DU BTN S9 POUR GERER LA SAUVEGARDE********/
            if(BtnIsOK()){
                BtnClearOK();
                if(MenuState.MenuScreen < 2)
                    MenuState.MenuScreen ++;
            } else if(BtnIsESC()){
                BtnClearESC();
                if(MenuState.MenuScreen == 1){
                    MENU_DemandeSave();//on sauvegarde
                } 
            }

            /******GESTION DU POINTEUR POUR NAVIGUER DANS LE MENU***********/
            if(Pec12IsPlus()){
                Pec12ClearPlus();
                if(MenuState.MenuScreen == 1){
                    MenuState.MenuScreen ++;
                } else if (MenuState.MenuPreviousScreen == 0) {
                    lcd_gotoxy(1,(MenuState.LineAddr + 1));
                    printf_lcd (" ");
                    MenuState.LineAddr ++;
                    MenuState.UpdatePtrFlag = 1;
                }
            } else if (Pec12IsMinus()){
                Pec12ClearMinus();
                if(MenuState.MenuScreen == 1){
                    MenuState.MenuScreen ++;
                } else if (MenuState.MenuPreviousScreen == 0) {
                    lcd_gotoxy(1,(MenuState.LineAddr + 1));
                    printf_lcd (" ");
                    MenuState.LineAddr --;
                    MenuState.UpdatePtrFlag = 1;
                }
            }
        }
    } else {    /***************************REMOTE****************************/
        if(saveScreenDisplayDelay > 200){
            if(pParamScnd.Forme != pParam->Forme){
                lcd_gotoxy(10,1);
                printf_lcd ("%s",MenuFormes[pParam->Forme]);
                MenuState.UpdateSignalRemoteFlag = 1;
            }
            if(pParamScnd.Frequence != pParam->Frequence){ 
                lcd_gotoxy(15,2);
                printf_lcd ("%-4d",pParam->Frequence);
                MenuState.UpdatePeriodRemoteFlag = 1;
            }
            if(pParamScnd.Amplitude != pParam->Amplitude){ 
                lcd_gotoxy(14,3);
                printf_lcd ("%-5d",pParam->Amplitude);
                MenuState.UpdateSignalRemoteFlag = 1;
            }
            if(pParamScnd.Offset != pParam->Offset){ 
                lcd_gotoxy(16,4);
                printf_lcd ("%-5d",pParam->Offset);
                MenuState.UpdateSignalRemoteFlag = 1;
            }   
            if(MenuState.UpdateSignalRemoteFlag){
                MenuState.UpdateSignalRemoteFlag = 0;
                GENSIG_UpdateSignal(pParam);
            }
            if(MenuState.UpdatePeriodRemoteFlag){
                MenuState.UpdatePeriodRemoteFlag = 0;
                GENSIG_UpdatePeriode(pParam);
            }

            pParamScnd = *pParam;
        }
    }
    /*****MISE à JOUR DE L'APPARENCE DU POINTEUR ***********/
    if(MenuState.UpdatePtrFlag){
        lcd_gotoxy(1,(MenuState.LineAddr + 1));
        lcd_putc((uint8_t)MenuPtr[MenuState.Ptrstate]); 
        MenuState.UpdatePtrFlag = 0;
    }
}

void MENU_DemandeSave(void)
{
    MenuState.MenuScreen = 3;   
    //pour qu'au prochain tour on aille dans l'état de sauvegarde 
    //(voir case 3 Ligne.114) c'est là bas qu'on sauve
}