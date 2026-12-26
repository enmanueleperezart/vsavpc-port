# Cambios respecto a cps2recomp

Base: [cps2recomp](https://github.com/tmcleroy/cps2recomp), commit `99c83e0e88da1361a5b1d3e1e72e96bd45f5782d` (22 de
diciembre de 2026). Modificado del 22 al 24 de diciembre de 2026. Las rutas son dentro de `src/`; `vs/` abrevia
`games/vampire_savior/src/`.

**Menús al estilo de Darkstalkers 3** — nuevos: `port/console.*`, `port/console_dark.cpp`, `runtime/console.h`,
`runtime/console_dark.h`, `runtime/console_letters.h`, `vs/console.cpp`. Modificados: `port/main.cpp`, `port/port.h`,
`port/frontend_sdl.cpp`, `port/controls.h`, `port/hud.cpp`, `port/bindings.h`, `machine/machine.*`, `runtime/game.h`,
`vs/game.cpp`, `vs/board.cpp`, `vs/cheats.cpp`, `port/i18n_*.h`.

**App sin lanzador** — nuevos: `port/standalone.*`; las carpetas `mac/` y `pc/`; `build.mk`.

**Selección de personaje** — celdas inferiores unidas (`vs/console_grid.cpp`); los personajes ocultos con el Arrange
(`vs/choosing.cpp`).

**Color Edit** — pantalla nueva y selector de personaje (`fight/colour_editor.cpp`, `model/model.*`, `vs/model.cpp`).

**Sombras, mallas y barras transparentes** — nuevos: `video/see_through.h`, `vs/see_through.cpp`. Modificados: `video/video.*`,
`video/native_render.*`, `video/records.h`, `port/gpu_picture.cpp`; en Ring Out, `fight/battle.*` y `vs/battle.cpp`.

**Aviso de la primera vez** — `src/port/first_run.h`, `src/port/standalone.cpp`: dice los archivos exactos con su versión y, si no son los
correctos, qué les pasa.

**Icono de tu ROM** — `src/port/rom_icon.*`: al leer la ROM, el programa se hace el icono con los retratos del propio juego. En el
código solo está dónde leerlos (`rom_icon_recipe.h`). Al compilar con ROMs, los scripts lo ponen también en la app.

**Linux** — `linux/` (compilación, icono y acceso directo) y `.github/workflows/compilar.yml`.

**Icono** — `mac/icon.icns`, `pc/icon.ico`, `assets/icon/` (también el de la ventana y el menú técnico). Dibujo original en
pixel art hecho para estos ports, no sale de ningún juego; está a su tamaño real en `src/assets/icon/icon-128.png`.

**Volumen de música y efectos** — `sound/driver.*`, `sound/qsound.*`, `machine/machine.*`.

**Carga en segundo plano en Color Edit** — cada personaje se prepara en una máquina aparte sin parar la música, y sus sonidos de
entrada suenan cuando aparece (`runtime/spare.*`, `machine/machine.*`, `vs/model.cpp`).

**1.1** — título del modo de demostración completo (borrar los avisos de moneda con espacios lo dejaba detenido y sin su capa
roja); copyright en el título; el arranque de la placa no se muestra; sin destellos entre menús y juego; la voz «Down!» en Team
Battle; Survival termina sin la frase del rival; mallas de la barra de Dark Force y de los medidores; nombres de la música.

**1.2** — la demostración ya no muestra el aviso de violencia ni el de «Winners don't use drugs» (`vs/console.cpp`).

**1.3** — la dirección web de Capcom en las peleas de la demostración, como en Marvel vs. Capcom (`vs/console.cpp`,
`port/console_dark.cpp`); sin puntos en el borde del medidor del jugador 1 (`vs/see_through.cpp`, `video/see_through.h`).

**1.4** — en Ball Battle el marcador ya no pierde trozos con la forma de quien salta por delante, y sus barras se ven con su
color: se dibuja aparte y entero (`machine/machine.*`, `video/video.*`, `video/native_render.cpp`, `video/records.h`,
`port/main.cpp`); el modo respeta el ajuste WIDESCREEN del jugador, y en 4:3 la cámara se acerca a la jugada (`fight/court.cpp`,
`fight/battle.cpp`).

**1.5** — la pelota de Ball Battle pasa por detrás del primer plano de cada escenario, como los personajes (`machine/machine.*`,
`video/records.h`, `video/video.h`, `video/native_render.cpp`, `fight/court.*`, `vs/court.cpp`, `vs/console.cpp`,
`port/main.cpp`), y tiene un dibujo propio al estilo del juego: roja con un murciélago dorado, en llamas tras un golpe fuerte, y
redonda en pantalla (`fight/ball_art.h`, nuevo; `runtime/game.h`, `port/hud.cpp`).

**1.6** — Ring Out ya no se reinicia al sacar al rival. Al pasar al ganador al escenario siguiente se copiaban también sus
punteros a objetos de la partida anterior (`vs/battle.cpp`); el ganador salta en cuanto puede, aunque lo hayan golpeado justo
antes (`fight/battle.cpp`); y la máquina usa con Huitzil el paso de salto de Arrange, que tiene los suyos (`vs/computer.cpp`).

**1.7** — Team Battle: los compañeros que esperan se ven con su cara y una barra de vida, en lugar de su nombre y un porcentaje;
las caras son las del propio marcador, leídas de la ROM, en los colores de cada jugador, y bajan un poco mientras está el medidor
del Dark Force (`runtime/console.h`, `runtime/console_dark.h`, `fight/battle.*`, `vs/console.cpp`, `port/console_dark.cpp`). Al
terminar vuelve a su propia pantalla, sobre START y con los mismos equipos (`port/console.*`).

**1.8** — Team Battle: cada personaje llama a su compañero con una voz suya, por el canal de su lado; antes B.B. Hood, Lilith y
Pyron daban un efecto, y Huitzil, Donovan y Dee nada (`vs/livetag.cpp`, `vs/battle.cpp`, `fight/battle.*`). El que entra trae
sus cuatro paletas, y no solo la primera: el aliento de Sasquatch o el fuego de Pyron ya no salen con los colores del que se va
(`vs/livetag.cpp`). Cuando gana la máquina ya no asoma la frase del ganador (`vs/console.cpp`).

**1.9** — las barras de los compañeros en Team Battle son como la grande: de cristal, con el mismo verde que pulsa, el blanco de
lo que se puede recuperar y el rojo de lo perdido, tomados de la paleta del marcador en cada momento (`runtime/console.h`,
`runtime/console_dark.h`, `runtime/console_letters.h`, `vs/console.cpp`).

**1.10** — las barras de los compañeros de Team Battle siguen en pantalla cuando se acaba el tiempo o cae el último, hasta que
cambia la imagen; en Knock Out no pasan a las del combate siguiente antes de que empiece (`fight/battle.*`,
`port/console_dark.cpp`). Tras un empate ya no asoma la pantalla siguiente del juego (`vs/console.cpp`).

**1.11** — Versus: tras la frase del ganador se vuelve directamente al selector aunque nadie pulse nada; antes asomaba el mapa con
el próximo rival del modo Arcade (`vs/console.cpp`).

**1.12** — Versus: sin la cuenta de CONTINUE sobre la frase del ganador, y un empate vuelve también directamente al selector, sin
CONTINUE ni demostración (`vs/console.cpp`, `runtime/console.h`, `port/console.cpp`). Tras el GAME OVER de Arcade ya no sale el
aviso de violencia, que se colaba ahí (`vs/console.cpp`).

En la misma versión, Color Edit: cada personaje se presenta con su voz de Team Battle y no con los efectos de su entrada; cambiar de
uno a otro es inmediato, porque los demás se preparan mientras se ve la lista, y ya no asoma un cuadro con el nuevo fuera de su
sitio (`vs/model.cpp`); sin las filas MOTION y RANDOM (`fight/colour_editor.cpp`, `fight/colours.h`).

**1.13** — Color Edit: las voces suenan siempre. El sonido del cursor dura casi un segundo y la placa descarta lo que se le pide
mientras tanto; ahora se corta al llegar la voz (`vs/model.cpp`).

**25 de diciembre de 2026, noche** — GitHub publica las versiones en Releases (`.github/workflows/compilar.yml`, `.github/release.md`).

**26 de diciembre de 2026** — compila otra vez en Windows: dos nombres de `video/see_through.h` son palabras reservadas de sus cabeceras.
