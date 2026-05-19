/*******************************************************************************
  MPLAB Harmony Application Source File
  
  Company:
    Microchip Technology Inc.
  
  File Name:
    app_gen.c

  Summary:
    This file contains the source code for the MPLAB Harmony application.

  Description:
    This file contains the source code for the MPLAB Harmony application.  It 
    implements the logic of the application's state machine and it may call 
    API routines of other MPLAB Harmony modules in the system, such as drivers,
    system services, and middleware.  However, it does not call any of the
    system interfaces (such as the "Initialize" and "Tasks" functions) of any of
    the modules in the system or make any assumptions about when those functions
    are called.  That is the responsibility of the configuration-specific system
    files.
 *******************************************************************************/

// DOM-IGNORE-BEGIN
/*******************************************************************************
Copyright (c) 2013-2014 released Microchip Technology Inc.  All rights reserved.

Microchip licenses to you the right to use, modify, copy and distribute
Software only when embedded on a Microchip microcontroller or digital signal
controller that is integrated into your product or third party product
(pursuant to the sublicense terms in the accompanying license agreement).

You should refer to the license agreement accompanying this Software for
additional information regarding your rights and obligations.

SOFTWARE AND DOCUMENTATION ARE PROVIDED "AS IS" WITHOUT WARRANTY OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING WITHOUT LIMITATION, ANY WARRANTY OF
MERCHANTABILITY, TITLE, NON-INFRINGEMENT AND FITNESS FOR A PARTICULAR PURPOSE.
IN NO EVENT SHALL MICROCHIP OR ITS LICENSORS BE LIABLE OR OBLIGATED UNDER
CONTRACT, NEGLIGENCE, STRICT LIABILITY, CONTRIBUTION, BREACH OF WARRANTY, OR
OTHER LEGAL EQUITABLE THEORY ANY DIRECT OR INDIRECT DAMAGES OR EXPENSES
INCLUDING BUT NOT LIMITED TO ANY INCIDENTAL, SPECIAL, INDIRECT, PUNITIVE OR
CONSEQUENTIAL DAMAGES, LOST PROFITS OR LOST DATA, COST OF PROCUREMENT OF
SUBSTITUTE GOODS, TECHNOLOGY, SERVICES, OR ANY CLAIMS BY THIRD PARTIES
(INCLUDING BUT NOT LIMITED TO ANY DEFENSE THEREOF), OR OTHER SIMILAR COSTS.
 *******************************************************************************/
// DOM-IGNORE-END


// *****************************************************************************
// *****************************************************************************
// Section: Included Files 
// *****************************************************************************
// *****************************************************************************

#include "app_gen.h"
#include "Mc32DriverLcd.h"
#include "Mc32gestSpiDac.h"
#include "MenuGen.h"
#include "GesPec12.h"
#include "Generateur.h"
#include "GesBtn.h"
#include "Mc32gestI2cSeeprom.h"
#include "Mc32_I2cUtilCCS.h"


// *****************************************************************************
// *****************************************************************************
// Section: Global Data Definitions
// *****************************************************************************
// *****************************************************************************

// *****************************************************************************
/* Application Data

  Summary:
    Holds application data

  Description:
    This structure holds the application's data.

  Remarks:
    This structure should be initialized by the APP_Initialize function.
    
    Application strings and buffers are be defined outside this structure.
*/

APP_GEN_DATA app_genData;

S_ParamGen LocalParamGen, RemoteParamGen;

// *****************************************************************************
// *****************************************************************************
// Section: Application Callback Functions
// *****************************************************************************
// *****************************************************************************

/* TODO:  Add any necessary callback functions.
*/

// *****************************************************************************
// *****************************************************************************
// Section: Application Local Functions
// *****************************************************************************
// *****************************************************************************


/* TODO:  Add any necessary local functions.
*/
//fonction permettant d'allumée ou d'éteindre toutes les leds 
void LedsSetState (bool state){
	LED0_W = state; //LED_D6  (Led0) = 0 (allumee) || 1 (eteinte)
	LED1_W = state; //LED_D10 (Led1) = 0 (allumee) || 1 (eteinte)
	LED2_W = state; //LED_D7  (Led2) = 0 (allumee) || 1 (eteinte)
	LED3_W = state; //LED_D11 (Led3) = 0 (allumee) || 1 (eteinte)
	LED4_W = state; //LED_D8  (Led4) = 0 (allumee) || 1 (eteinte)
	LED5_W = state; //LED_D12 (Led5) = 0 (allumee) || 1 (eteinte)
	LED6_W = state; //LED_D9  (Led6) = 0 (allumee) || 1 (eteinte)
	LED7_W = state; //LED_D13 (Led7) = 0 (allumee) || 1 (eteinte)
}

//fonction permettant de mettre à jour l'état de App_Gen depuis l'autre App
 void APP_GEN_UpdateState ( APP_GEN_STATES NewState )
{
    app_genData.state = NewState;
}

 //fonction pour mettre à jour le flag de l'état USB de App_Gen 
 //depuis l'autre App pour savoir si l'USB est configurer ou pas
 void APP_GEN_UpdateUsbState(bool UsbIsConfigured)
 {
     app_genData.usbStat = UsbIsConfigured;
 }
 
 //fonction pour lire le flag de configuration de l'USB stocké dans l'App_Gen
 bool APP_GEN_GetUsbState (void)
 {
     return app_genData.usbStat;
 }

 //fonction permetant à l'App d'écrire les datas reçu dans une structure local à App_Gen
 bool APP_GEN_GetUsbReadMessage(uint8_t * BufferToRead, bool *SaveToDo){
     bool CheckTram;
     CheckTram = GetMessage((int8_t*)BufferToRead, &RemoteParamGen, SaveToDo);
     return CheckTram;
 }
 
 //fonction permetant à l'App de récupéré les datas d'une structure local à App_Gen pour les envoyé par USB
 void APP_GEN_SetUsbWriteMessage(uint8_t * BufferToWrite, bool *SaveToDo){
     SendMessage((int8_t*)BufferToWrite, &RemoteParamGen, *SaveToDo); //Mise en forme de l'envoi du message
 }

// *****************************************************************************
// *****************************************************************************
// Section: Application Initialization and State Machine Functions
// *****************************************************************************
// *****************************************************************************

/*******************************************************************************
  Function:
    void APP_GEN_Initialize ( void )

  Remarks:
    See prototype in app_gen.h.
 */

void APP_GEN_Initialize ( void )
{
    /* Place the App state machine in its initial state. */
    app_genData.state = APP_GEN_STATE_INIT;

    
    /* TODO: Initialize your application's state machine and other
     * parameters.
     */
}


/******************************************************************************
  Function:
    void APP_GEN_Tasks ( void )

  Remarks:
    See prototype in app_gen.h.
 */

void APP_GEN_Tasks ( void )
{
    /* Check the application's current state. */
    switch ( app_genData.state )
    {
        /* Application's initial state. */
        case APP_GEN_STATE_INIT:
        {
            // Init SPI DAC
            SPI_InitLTC2604();

            // Initialisation PEC12
            Pec12Init();
            // Initialisation des Boutons
            BtnInit();
            
            // initialisation de l'I2C avec l'EEPROM
            I2C_InitMCP79411(); 

            // Initialisation du menu
            MENU_Initialize(&LocalParamGen);
            // Synchronise les paramètres 
            RemoteParamGen = LocalParamGen;

            // Initialisation du generateur
            GENSIG_Initialize(&LocalParamGen);
            
            // Init du lcd
            lcd_init();
            lcd_bl_on();
            printf_lcd("tp4 UsbGen <2026>");
            lcd_gotoxy(1,2);
            printf_lcd("Ferreiro");
            lcd_gotoxy(1,3);
            printf_lcd("Mlynek");
            
            //Eteindre toutes les LEDS
            LedsSetState(1); 

            // Active les timers 
            DRV_TMR0_Start();
            DRV_TMR1_Start();
            
            //passer à l'etat wait
            APP_GEN_UpdateState(APP_GEN_STATE_WAIT);
            break;
        }

        case APP_GEN_STATE_SERVICE_TASKS:
        {
            BSP_LEDToggle(BSP_LED_2);
            // Execution du menu 
            if (APP_GEN_GetUsbState()) { 
                MENU_Execute(&RemoteParamGen,false); 
            } else { 
                MENU_Execute(&LocalParamGen,true); 
            } 
            
            APP_GEN_UpdateState(APP_GEN_STATE_WAIT);
            break;
        }
        
        case APP_GEN_STATE_WAIT :
          // nothing to do
        break;

        /* TODO: implement your application state machine.*/
        

        /* The default state should never be executed. */
        default:
        {
            /* TODO: Handle error in application's state machine. */
            break;
        }
    }
}
 

/*******************************************************************************
 End of File
 */
