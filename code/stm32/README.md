# Firmware de la boîte STM32

> ✏️ **À ajouter par Yali** : placer ici les sources du firmware de la boîte STM32 (fichiers `.c` / `.h`, le fichier `.ioc` de STM32CubeMX, le `CMakeLists.txt` ou le projet STM32CubeIDE), **sans** les dossiers générés (`build/`, `Debug/`, `Drivers/` et `Middlewares/` fournis par ST : ils se régénèrent avec CubeMX).

À indiquer dans cette page :
- la carte utilisée et sa référence exacte ;
- comment compiler et flasher (STM32CubeIDE, CMake + arm-none-eabi-gcc, STM32CubeProgrammer) ;
- le **protocole série** entre la carte et le Raspberry Pi (format des lignes, débit, commandes reconnues) ; côté Pi, il est lu par [`../pi/stm32_mqtt_bridge.py`](../pi/stm32_mqtt_bridge.py) (une ligne `T <sous-topic> <message>` devient `cirque/stm32/<sous-topic>`) ;
- le câblage : voir [le CR de Yali](../../cr-individuels/CR-Yali.md), partie 3.

Documentation de l'épreuve : [enigmes/10-stm32-trames-messages](../../enigmes/10-stm32-trames-messages/README.md).
