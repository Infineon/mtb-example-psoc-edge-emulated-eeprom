/*******************************************************************************
* File Name        : main.c
*
* Description      : This source file contains the main routine for non-secure
*                    application running on CM33 CPU.
*
* Related Document : See README.md
*
********************************************************************************
 * (c) 2023-2026, Infineon Technologies AG, or an affiliate of Infineon
 * Technologies AG. All rights reserved.
 * This software, associated documentation and materials ("Software") is
 * owned by Infineon Technologies AG or one of its affiliates ("Infineon")
 * and is protected by and subject to worldwide patent protection, worldwide
 * copyright laws, and international treaty provisions. Therefore, you may use
 * this Software only as provided in the license agreement accompanying the
 * software package from which you obtained this Software. If no license
 * agreement applies, then any use, reproduction, modification, translation, or
 * compilation of this Software is prohibited without the express written
 * permission of Infineon.
 *
 * Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE
 * IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
 * INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF
 * THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A
 * SPECIFIC USE/PURPOSE OR MERCHANTABILITY.
 * Infineon reserves the right to make changes to the Software without notice.
 * You are responsible for properly designing, programming, and testing the
 * functionality and safety of your intended application of the Software, as
 * well as complying with any legal requirements related to its use. Infineon
 * does not guarantee that the Software will be free from intrusion, data theft
 * or loss, or other breaches ("Security Breaches"), and Infineon shall have
 * no liability arising out of any Security Breaches. Unless otherwise
 * explicitly approved by Infineon, the Software may not be used in any
 * application where a failure of the Product or any consequences of the use
 * thereof can reasonably be expected to result in personal injury.
*******************************************************************************/

/*******************************************************************************
* Header Files
*******************************************************************************/

#include "cybsp.h"
#include "retarget_io_init.h"
#include "cy_em_eeprom.h"


/*******************************************************************************
* Macros
*******************************************************************************/

/* Logical Size of Emulated EEPROM in bytes. */
#define LOGICAL_EEPROM_SIZE              (15U)
#define LOGICAL_EEPROM_START             (0U)

/* Location of reset counter in Em_EEPROM. */
#define RESET_COUNT_LOCATION             (13U)
/* Size of reset counter in bytes. */
#define RESET_COUNT_SIZE                 (2U)

/* ASCII '9' */
#define ASCII_NINE                       '9'

/* ASCII '0' */
#define ASCII_ZERO                       '0'

/* ASCII 'P' */
#define ASCII_P                          'P'

/* EEPROM Configuration details. All the sizes mentioned are in bytes.
 * For details on how to configure these values refer to cy_em_eeprom.h. The
 * library documentation is provided in Em EEPROM API Reference Manual. The user
 * access it from ModusToolbox IDE Quick Panel > Documentation>
 * Cypress Em_EEPROM middleware API reference manual.
 */
#define EEPROM_SIZE                      (256U)
#define BLOCKING_WRITE                   (1U)
#define REDUNDANT_COPY                   (1U)
#define WEAR_LEVELLING_FACTOR            (2U)
#define SIMPLE_MODE                      (0U)
#define CY_EM_EEPROM_NVM_SIZEOF_ROW      (16U)

/* Set the macro NVM_REGION_TO_USE to either USER_NVM or
 * EMULATED_EEPROM_NVM to specify the region of the NVM used for
 * emulated EEPROM.
 */
#define USER_NVM                         (1U)
#define EMULATED_EEPROM_NVM              (0U)

#if CY_EM_EEPROM_SIZE
/* CY_EM_EEPROM_SIZE to determine whether the target has a dedicated EEPROM region or not */
#define NVM_REGION_TO_USE                EMULATED_EEPROM_NVM
#else
#define NVM_REGION_TO_USE                USER_NVM
#endif

#if defined(CY_EM_EEPROM_EEPROM_DATA_LEN)
#undef CY_EM_EEPROM_EEPROM_DATA_LEN
/* Defines the maximum data length that can be stored in one NVM row */
#define CY_EM_EEPROM_EEPROM_DATA_LEN(simple_mode) \
                (CY_EM_EEPROM_NVM_SIZEOF_ROW / (2UL - (simple_mode)))
#endif /* defined(CY_EM_EEPROM_EEPROM_DATA_LEN) */

#if defined(CY_EM_EEPROM_GET_NUM_ROWS_IN_EEPROM)
#undef CY_EM_EEPROM_GET_NUM_ROWS_IN_EEPROM
/* The number of NVM rows required to create an Em_EEPROM of data_size */
#define CY_EM_EEPROM_GET_NUM_ROWS_IN_EEPROM(data_size, simple_mode) \
                ((((data_size) - 1UL) / (CY_EM_EEPROM_EEPROM_DATA_LEN(simple_mode))) + 1UL)
#endif /* defined(CY_EM_EEPROM_GET_NUM_ROWS_IN_EEPROM) */

#if defined(CY_EM_EEPROM_GET_NUM_DATA)
#undef CY_EM_EEPROM_GET_NUM_DATA
/* Defines the size of NVM without wear leveling and redundant copy overhead */
#define CY_EM_EEPROM_GET_NUM_DATA(data_size, simple_mode) \
                (CY_EM_EEPROM_GET_NUM_ROWS_IN_EEPROM(data_size, simple_mode) * \
                CY_EM_EEPROM_NVM_SIZEOF_ROW)
#endif /* defined(CY_EM_EEPROM_GET_NUM_DATA) */

#if defined(CY_EM_EEPROM_GET_PHYSICAL_SIZE)
#undef CY_EM_EEPROM_GET_PHYSICAL_SIZE
/* Returns the size of NVM allocated for Em_EEPROM including wear leveling and a redundant copy overhead */
#define CY_EM_EEPROM_GET_PHYSICAL_SIZE(data_size, simple_mode, wear_leveling, redundant_copy) \
                (CY_EM_EEPROM_GET_NUM_DATA(data_size, simple_mode) * \
                ((((1UL - (simple_mode)) * (wear_leveling)) * ((redundant_copy) + 1UL)) + (simple_mode)))
#endif /* defined(CY_EM_EEPROM_GET_PHYSICAL_SIZE) */


#define LED_TOGGLE_DELAY_MS              (500U)   /* LED toggle delay */


/* The timeout value in microseconds used to wait for CM55 core to be booted */
#define CM55_BOOT_WAIT_TIME_USEC         (10U)

#if ((USER_NVM) == (NVM_REGION_TO_USE)) /* In case of USER_NVM as Em_EEPROM use directly RRAM address */
#define CY_RRAM_ADDRESS                  (CYMEM_CM33_0_user_nvm_START) 
#endif

/* App boot address for CM55 project */
#define CM55_APP_BOOT_ADDR          (CYMEM_CM33_0_m55_nvm_START + \
                                     CYBSP_MCUBOOT_HEADER_SIZE)

/*******************************************************************************
* Global Variables
*******************************************************************************/
/* EEPROM configuration and context structure. */
cy_stc_eeprom_config_t em_eeprom_config =
{
    .eepromSize         = EEPROM_SIZE,
    .simpleMode         = SIMPLE_MODE,
    .wearLevelingFactor = WEAR_LEVELLING_FACTOR,
    .redundantCopy      = REDUNDANT_COPY,
    .blockingWrite      = BLOCKING_WRITE,
};

cy_stc_eeprom_context_t em_eeprom_context;

#if ((EMULATED_EEPROM_NVM) == (NVM_REGION_TO_USE))
CY_SECTION(".cy_em_eeprom") \
        CY_ALIGN(CY_EM_EEPROM_FLASH_SIZEOF_ROW) \
        uint8_t eeprom_storage[CY_EM_EEPROM_GET_PHYSICAL_SIZE(EEPROM_SIZE, SIMPLE_MODE, WEAR_LEVELLING_FACTOR, REDUNDANT_COPY)] = {0U};
#else
uint8_t *eeprom_storage = (uint8_t *)CY_RRAM_ADDRESS;
#endif /* #if(NVM_REGION_TO_USE) */


/* RAM arrays for holding EEPROM read and write data respectively. */
uint8_t eeprom_read_array[LOGICAL_EEPROM_SIZE];
uint8_t eeprom_write_array[LOGICAL_EEPROM_SIZE] = {'P', 'o', 'w', 'e', 'r', ' ', 'C', 'y', 'c', 'l', 'e', '#', ' ', '0', '0'};


/*******************************************************************************
* Function Name: process_error
********************************************************************************
* Summary:
*  This function processes unrecoverable errors such as any component
*  initialization errors etc. In case of such error USER LED1 remains ON
*  followed by the error message displayed on the debug terminal. It asserts
*  and halt the processor in the debug state.
*
* Parameters:
*  status: Contains the status.
*  message: Contains the message to be printed on the serial terminal.
*
* Return:
*  void
*
*******************************************************************************/
static void process_error(uint32_t status, char *message)
{
    if (status)
    {
        if (MTB_EM_EEPROM_REDUNDANT_COPY_USED != status)
        {
            /* On failure, turn the User LED1 ON */
            Cy_GPIO_Write(CYBSP_USER_LED1_PORT, CYBSP_USER_LED1_PIN, CYBSP_LED_STATE_ON);

            if (NULL != message)
            {
                printf("%s", message);
            }

            CY_ASSERT(0);
        }
        else
        {
            printf("%s","Main copy is corrupted. Redundant copy in Emulated EEPROM is used \r\n");
        }
    }
}


/*******************************************************************************
* Function Name: main
********************************************************************************
* Summary:
*  This is the main function of the CM33 non-secure application.
*  This function configures and initializes debug UART,
*  emulates EEPROM, reads the EEPROM content, increments it by one and writes
*  the new content back to EEPROM.
*
* Parameters:
*  none
*
* Return:
*  int
*
*******************************************************************************/
int main(void)
{
    cy_rslt_t result = CY_RSLT_SUCCESS;
    int count;

    /* Initialize the device and board peripherals. */
    result = cybsp_init();

    /* Board initialization failed. Stop program execution. */
    if (CY_RSLT_SUCCESS != result)
    {
        handle_app_error();
    }

    /* Enable global interrupts */
    __enable_irq();

    /* Initialize retarget-io middleware */
    init_retarget_io();

    /* \x1b[2J\x1b[;H - ANSI ESC sequence for clear screen. */
    printf("\x1b[2J\x1b[;H");

    printf("****************** "
           "PSOC Edge MCU: Emulated EEPROM "
           "****************** \r\n\n");

    /* Initialize the flash start address in EEPROM configuration structure. */
    em_eeprom_config.userFlashStartAddr = (uint32_t)eeprom_storage;

    result = Cy_Em_EEPROM_Init(&em_eeprom_config, &em_eeprom_context);
    process_error(result, "Emulated EEPROM initialization failed.\r\n");


    /* Read 15 bytes out of EEPROM memory. */
    result = Cy_Em_EEPROM_Read(LOGICAL_EEPROM_START, eeprom_read_array,
            LOGICAL_EEPROM_SIZE, &em_eeprom_context);
    process_error(result, "Emulated EEPROM read failed.\r\n");

    /* If first byte of EEPROM is not 'P', then write the data for initializing
     * the EEPROM content.
     */
    if (ASCII_P != eeprom_read_array[0])
    {
        /* Erase Emulated EEPROM */
        result = Cy_Em_EEPROM_Erase(&em_eeprom_context);
        process_error(result, "Emulated EEPROM erase failed.\r\n");
        
        /* Write initial data to EEPROM. */
        result = Cy_Em_EEPROM_Write(LOGICAL_EEPROM_START,
                                    eeprom_write_array,
                                    LOGICAL_EEPROM_SIZE,
                                    &em_eeprom_context);
        process_error(result, "Emulated EEPROM write failed.\r\n");
    }
    else
    {
        /* The EEPROM content is valid. Increment Counter by 1. */
        eeprom_read_array[RESET_COUNT_LOCATION + 1]++;

        /* Counter is in ASCII, so handle overflow. */
        if (ASCII_NINE < eeprom_read_array[RESET_COUNT_LOCATION + 1])
        {
            /* Set lower digit to zero. */
            eeprom_read_array[RESET_COUNT_LOCATION + 1] = ASCII_ZERO;
            /* Increment upper digit. */
            eeprom_read_array[RESET_COUNT_LOCATION]++;

            /* only increment to 99 and then rollover to 00. */
            if (ASCII_NINE < eeprom_read_array[RESET_COUNT_LOCATION])
            {
                eeprom_read_array[RESET_COUNT_LOCATION] = ASCII_ZERO;
                eeprom_read_array[RESET_COUNT_LOCATION + 1] = ASCII_ZERO;
            }
        }

        /* Only update the two count values in the EEPROM. */
        result = Cy_Em_EEPROM_Write(RESET_COUNT_LOCATION,
                                   &eeprom_read_array[RESET_COUNT_LOCATION],
                                   RESET_COUNT_SIZE,
                                   &em_eeprom_context);
        process_error(result, "Emulated EEPROM write failed.\r\n");
    }

    /* Read contents of EEPROM after write. */
    result = Cy_Em_EEPROM_Read(LOGICAL_EEPROM_START,
                               eeprom_read_array, LOGICAL_EEPROM_SIZE,
                               &em_eeprom_context);
    process_error(result, "Emulated EEPROM read failed.\r\n" );

    for (count = 0; count < LOGICAL_EEPROM_SIZE; count++)
    {
        printf("%c",eeprom_read_array[count]);
    }
    printf("\r\n");

    /* Enable CM55. */
    /* CM55_APP_BOOT_ADDR must be updated if CM55 memory layout is changed.*/
    Cy_SysEnableCM55(MXCM55, CM55_APP_BOOT_ADDR, CM55_BOOT_WAIT_TIME_USEC);

    for (;;)
    {
        Cy_GPIO_Inv(CYBSP_USER_LED1_PORT, CYBSP_USER_LED1_PIN);
        Cy_SysLib_Delay(LED_TOGGLE_DELAY_MS);
    }
}


/* [] END OF FILE */
