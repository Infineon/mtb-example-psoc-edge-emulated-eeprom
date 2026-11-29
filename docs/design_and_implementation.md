[Click here](../README.md) to view the README.

## Design and implementation

The design of this application is minimalistic to get started with code examples on PSOC&trade; Edge MCU devices. All PSOC&trade; Edge E84/E846 MCU applications have a dual-CPU three-project structure to develop code for the CM33 and CM55 cores. The CM33 core has two separate projects for the secure processing environment (SPE) and non-secure processing environment (NSPE). A project folder consists of various subfolders, each denoting a specific aspect of the project. The three project folders are as follows:

**Table 1. Application projects**

Project | Description
--------|------------------------
*proj_cm33_s* | Project for CM33 secure processing environment (SPE)
*proj_cm33_ns* | Project for CM33 non-secure processing environment (NSPE)
*proj_cm55* | CM55 project

<br>

In this code example, at device reset, the secure boot process starts from the ROM boot with the secure enclave (SE) as the root of trust (RoT). From the secure enclave, the boot flow is passed on to the system CPU subsystem where the secure CM33 application starts. After all necessary secure configurations, the flow is passed on to the non-secure CM33 application. Resource initialization for this example is performed by this CM33 non-secure project. It configures the system clocks, pins, clock to peripheral connections, and other platform resources. 

Once clocks and system resources are initialized, the CM33 non-secure application configures the retarget-io middleware to use the debug UART. The debug UART prints the application title on the terminal emulator. After that it emulates the Em_EEPROM block in NVM (RRAM) using Em_EEPROM middleware followed by read operation to verify the validity of the stored data in Em_EEPROM. If valid, the counter is incremented by one and the new value of the counter is written back to the Em_EEPROM. Otherwise, the expected valid data is written to the Em_EEPROM. The firmware then reads the value in the Em_EEPROM and prints it to a terminal window via debug UART. Once the whole operation is successful, it enables the CM55 core using the `Cy_SysEnableCM55()` function and the CM55 core is subsequently put into DeepSleep mode. Every time the device is reset or power is cycled, the counter is incremented and printed on the serial terminal. The counter is restricted to 99 and it rollovers to 00 once it reaches to 99.

The firmware includes the declaration of the EEPROM storage and details of the EEPROM configuration and context structures. In this example, EEPROM storage can be declared in either the user NVM or in the section of the NVM dedicated for Em_EEPROM. If the data is written to the user NVM, use a blocking write. This is because a write to and read/execute from the same NVM sector at the same time while using non-blocking writes may cause a HardFault exception. Either blocking or non-blocking write will work for the Em_EEPROM NVM because it is in a different NVM sector. 

The example can choose either the user NVM or a dedicated EEPROM area in the NVM for EEPROM emulation. Set the value of `USER_NVM` or `EMULATED_EEPROM_NVM` as `1` to emulate EEPROM in the user NVM or dedicated EEPROM region of NVM respectively. The example uses the user NVM for EEPROM emulation by default as there is no dedicated EEPROM region available in PSOC&trade; Edge MCU.

See the [API reference quick start guide](https://infineon.github.io/emeeprom/html/group__group__emeeprom.html#section_em_eeprom_quick_start) section for step-by-step instructions on how to enable the emulated EEPROM middleware library.

<br>