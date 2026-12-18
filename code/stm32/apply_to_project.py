#!/usr/bin/env python3
"""Intègre le firmware « Intrusion sur le réseau du chapiteau » dans le projet CubeMX EscameGame.

    python3 apply_to_project.py  CHEMIN/VERS/EscameGame

- copie les fichiers de Core/Inc et Core/Src du firmware dans le projet ;
- fait 4 petites modifications dans des zones « USER CODE » (main.c, stm32u5xx_it.c, CMakeLists.txt) ;
- sauvegarde chaque fichier modifié en <fichier>.avant_intrusion (une seule fois) ;
- peut être relancé sans danger (rien n'est fait deux fois).
"""
import re
import shutil
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
NEW_SOURCES = ["app.c", "escape_logic.c", "gfx.c", "imu.c", "serial_link.c", "tft_st7735.c", "ui.c"]


def backup(p: Path):
    b = p.with_name(p.name + ".avant_intrusion")
    if not b.exists():
        shutil.copy2(p, b)


def edit(p: Path, fn, what: str):
    raw = p.read_bytes().decode("utf-8")
    crlf = "\r\n" in raw                       # fichiers Windows : on garde leurs fins de ligne
    t = raw.replace("\r\n", "\n")
    n = fn(t)
    if n is None:
        print(f"  deja fait : {what}")
        return
    if n == t:
        sys.exit(f"ECHEC : {what} - le texte attendu n'a pas ete trouve dans {p}. Faites cette modification a la main (voir README.md).")
    backup(p)
    if crlf:
        n = n.replace("\n", "\r\n")
    p.write_bytes(n.encode("utf-8"))
    print(f"  modifie   : {what}")


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    prj = Path(sys.argv[1]).resolve()
    if not (prj / "Core/Src/main.c").exists() or not (prj / "CMakeLists.txt").exists():
        sys.exit(f"{prj} ne ressemble pas au projet EscameGame (Core/Src/main.c ou CMakeLists.txt introuvable)")

    print("Copie des fichiers :")
    for sub in ("Inc", "Src"):
        for f in sorted((HERE / "Core" / sub).iterdir()):
            dst = prj / "Core" / sub / f.name
            if not dst.exists() or dst.read_bytes() != f.read_bytes():
                shutil.copy2(f, dst)
                print(f"  copie     : Core/{sub}/{f.name}")

    print("Modifications :")
    main_c = prj / "Core/Src/main.c"

    def m1(t):
        if '#include "app.h"' in t:
            return None
        return t.replace("/* USER CODE BEGIN Includes */", '/* USER CODE BEGIN Includes */\n#include "app.h"', 1)
    edit(main_c, m1, 'main.c : #include "app.h"')

    def m2(t):
        if "app_init();" in t:
            return None
        return t.replace("  /* USER CODE BEGIN 2 */", "  /* USER CODE BEGIN 2 */\n  app_init();", 1)
    edit(main_c, m2, "main.c : app_init() avant la boucle")

    def m3(t):
        if "app_loop();" in t:
            return None
        a = t.index("/* USER CODE BEGIN 3 */")
        b = t.index("/* USER CODE END 3 */")
        block = t[a:b]
        new = "/* USER CODE BEGIN 3 */\n\n    app_loop();\n\n  }\n  "   # la LED verte clignote desormais dans app_loop()
        # on remplace tout le contenu du bloc (l'ancien clignotement avec HAL_Delay) ; l'accolade fermante de while est dans le bloc
        if "HAL_Delay(500)" not in block:
            return t.replace("/* USER CODE BEGIN 3 */", "/* USER CODE BEGIN 3 */\n    app_loop();", 1)
        return t[:a] + new + t[b:]
    edit(main_c, m3, "main.c : app_loop() dans la boucle (remplace le clignotement bloquant)")

    it_c = prj / "Core/Src/stm32u5xx_it.c"

    def m4(t):
        if "app_systick_1ms" in t:
            return None
        if '#include "app.h"' not in t:
            t = t.replace("/* USER CODE BEGIN Includes */", '/* USER CODE BEGIN Includes */\n#include "app.h"', 1)
        return t.replace("/* USER CODE BEGIN SysTick_IRQn 1 */", "/* USER CODE BEGIN SysTick_IRQn 1 */\n  app_systick_1ms();", 1)
    edit(it_c, m4, "stm32u5xx_it.c : app_systick_1ms() dans SysTick_Handler")

    cm = prj / "CMakeLists.txt"

    def m5(t):
        if "Core/Src/app.c" in t:
            return None
        lines = "".join(f"    Core/Src/{s}\n" for s in NEW_SOURCES)
        return t.replace("    # Add user sources here\n", "    # Add user sources here\n" + lines, 1)
    edit(cm, m5, "CMakeLists.txt : nouveaux fichiers .c")

    print("\nTermine. Compilez comme d'habitude (cmake --build build/Debug). Lisez README.md pour le câblage.")


if __name__ == "__main__":
    main()
