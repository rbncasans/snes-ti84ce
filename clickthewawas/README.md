# click the wawas para TI-84 Plus CE

Port no oficial, hecho por fans, de *click the wawas* (modos **clásico** y **endless**, y la pelea contra **Catface**) para la TI-84 Plus CE / TI-84 Plus CE Python Edition.

## Créditos

- **Juego original:** *click the wawas*, de **aidenkp11** (Scratch / TurboWarp, publicado en Game Jolt e itch.io). El autor permite hacer remixes y ports del juego.
- **Port para calculadora:** EduCaal y Claude.
- Información del juego sacada de la [wiki de click the wawas](https://click-the-wawas.fandom.com/wiki/Click_the_wawas_Wiki).

Los wawas, Petrovich y Catface salen de las imágenes de `assets/` (las pasó EduCaal); `tools/make_sprites.py` las convierte en `src/sprites.c`. El resto se dibuja con primitivas de `graphx`. Si cambias una imagen, vuelve a ejecutar `python3 tools/make_sprites.py` (necesita Pillow).

## Cómo jugar

| Tecla | Acción |
|---|---|
| Flechas | Moverse / mover el cursor |
| `[2nd]` (o `[alpha]`) | Clic, disparar, atacar, saltar |
| `[enter]` | Aceptar |
| `[clear]` | Volver al menú |

En el menú principal hay tres botones: **PLAY**, **OPTIONS** y **EXIT**.

- **PLAY**
  - **Modo clásico:** los 12 stages seguidos. Si pierdes sale el *GAME OVER* y puedes reintentar el stage o volver al menú.
  - **Modo endless:** minijuegos al azar con 3 vidas; cada ronda hay medio segundo menos (hasta el 55 % del tiempo). Al perder las 3 vidas se guarda el récord en la variable `WAWASAV`. *revenge part two* no sale, como en el original.
- **OPTIONS**
  - **FUNNY:** activa o desactiva el modo Funny. Con él todo (wawas, Petrovich, el jugador, los fondos…) cambia de color sin parar como una luz de discoteca, y además cambian algunos minijuegos: 20 wawas en *click the wawas*, wawas más rápidos en *spike the wawas*, 12 wawas en *shoot the wawa*, los wawas huyen de ti en *we r in space!!!*, 3 luces en *rob the wawa*, dos Petrovich en el stage 12 y Catface se convierte en *Gamer Catface*.
  - **CRÉDITOS**

## Pelea contra Catface

Es secreta: en *click the wawas* deja que se acabe el tiempo con **exactamente 6 wawas** sin clicar y empieza la pelea (en el modo clásico y en el endless). Está basada en la [página de Catface de la wiki](https://click-the-wawas.fandom.com/wiki/Catface).

Juegas como un wawa con **200 de vida** (en número, arriba a la derecha) y atacas disparando: mantén `[2nd]` y el disparo apunta solo. Catface también tiene **200 de vida**. Lanza bolas rojas (directas, en anillos, en espiral y cayendo del techo; cada una quita 10) y se teletransporta entre ataques. Las bolas verdes te curan 10. Cuando le quedan **50** de vida grita, se regenera entera y en la segunda fase añade bolas que explotan (quitan 20). En modo Funny es *Gamer Catface*: dos ataques a la vez y un ataque de francotirador en la segunda fase. Si la ganas en el modo clásico, cuenta como superado el stage 1.

## Los 12 stages

1. **click the wawas!!** – haz clic en los 15 wawas, que están todos en pantalla a la vez (30 segundos).
2. **spike the wawas** – toca con el triángulo a los 8 wawas que rebotan.
3. **shoot the wawa** – apunta con el cursor y dispara a los 6 wawas (20 s).
4. **we r in space!!!** – flota con inercia por el espacio y toca a todos los wawas.
5. **catch the wawas!!!** – atrapa 15 wawas que caen con la cesta.
6. **theyre taking revenge....** – los wawas te atacan; golpéalos con `[2nd]` (5 vidas).
7. **dont touch the red wawas!!!** – llega a la bandera sin tocar los wawas rojos.
8. **survive the dogs for 30 seconds** – juegas como un wawa y esquivas a los perros (Petrovich en pequeño) durante 30 segundos.
9. **crush th wawas before they get to the end!!!!** – baja la prensa para aplastar 15 wawas.
10. **gameboy** – plataformas en verde Game Boy: salta y toca a todos los wawas.
11. **rob the wawa** – esquiva las luces, roba el wawa del pedestal y vuelve a la puerta esquivando el cañón.
12. **the wawas are taking revenge again!??!?!** – 18 wawas de 6 tipos y, al final, el jefe **Petrovich**.

Al terminar aparece la pantalla de *Congratulations, you won!*… y un cactus.

## Compilar

Hace falta el [CE C Toolchain](https://github.com/CE-Programming/toolchain):

```sh
cd clickthewawas
make
```

Se genera `bin/WAWAS.8xp`, que se pasa a la calculadora con TI Connect CE o TiLP. Necesita las librerías de C de la CE (`clibs.8xg`) instaladas en la calculadora.

GitHub Actions también lo compila en cada push (workflow *Compilar click the wawas*) y deja el `.8xp` como artefacto descargable.
