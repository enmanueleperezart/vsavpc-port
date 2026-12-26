# Vampire Savior PC

Port no oficial para **Mac**, **Windows** y **Linux** de *Vampire Savior Arrange*, la versión de recreativa con los personajes de toda la
serie, con menús de consola al estilo de *Darkstalkers 3* de PlayStation. Es una versión modificada de
**[cps2recomp](https://github.com/tmcleroy/cps2recomp), de Tommy McLeroy**, y juega el
**[Vampire Savior Arrange](https://arcadepatches.com/vsav-arrange/) de Steve Gordon (strygo)**: el trabajo de recompilar el juego
y el de crear el Arrange son suyos ([créditos](#créditos)).

**Este proyecto no incluye el juego.** Necesitas tu propia copia de las ROMs y no se ofrece ayuda para conseguirlas.

**[Descargar para Mac, Windows o Linux](https://github.com/enmanueleperezart/vsavpc-port/releases/latest)**, sin compilar nada. Ahí mismo dice qué archivos pide y cómo se abre.

## Qué añade esta versión

- **Menús como los de PlayStation**, con el fondo de la pantalla de versus, las letras, el murciélago y los sonidos leídos de
  tu ROM. El primer START mete la moneda y muestra el título original; el segundo abre el menú.
- **Modos**: Arcade, Versus (normal, Ring Out y Ball Battle), Team Battle de 2 o 3 con relevos, Survival, Training y Color Edit.
- **Color Edit** con la pantalla de selección de *Darkstalkers 3*: los 19 personajes, incluida Dee. Lo que guardas se usa en las peleas.
- **Selección de personaje** con las celdas de Huitzil, Dee y Donovan unidas a las demás.
- **Dark Talbain, Oboro Bishamon y Shadow** sin código: Option → Game → Hidden Characters.
- **Sombras negras transparentes** (65 %), transparencias reales donde el juego dibujaba mallas de puntos y barras de vida
  translúcidas con su pulso.
- **Pausa** con menú propio, volumen de música y efectos por separado, VSync y pantalla ancha 16:9 opcional.
- **Una sola app**, sin lanzador: la primera vez pide la ROM y la recuerda.

El resto de funciones de cps2recomp (guardado de partidas, filtros...) sigue en el menú técnico, con la tecla **Esc**.

## Lo que necesitas

| Archivo | Qué es | Para qué |
| --- | --- | --- |
| `vsavs01.zip` | Vampire Savior Arrange (USA) rc7: [cómo crearlo](#cómo-crear-vsavs01zip) | Jugar y compilar |
| `vsavj.zip` | Vampire Savior, Japan 970519 | Compilar |
| `vsav.zip` | Vampire Savior, Euro 970519 | Compilar |

Una app ya compilada solo pide `vsavs01.zip`. La revisión importa: esta versión está hecha para la **rc7 USA**.

### Cómo crear vsavs01.zip

Lo crea el kit de su autor a partir de tus propios archivos. Este proyecto no incluye ninguno de ellos.

| Archivo | Qué es |
| --- | --- |
| `vsav-arrange-rc7-kit.zip` | El kit, revisión **rc7**, de [arcadepatches.com/vsav-arrange](https://arcadepatches.com/vsav-arrange/) |
| `vsavj.zip` | Vampire Savior, **Japan 970519** |
| `vsav2.zip` | Vampire Savior 2, **Japan 970913** |
| Una imagen ISO | Tu disco de *Vampire: Darkstalkers Collection*, de PlayStation 2, **japonés** |

1. Descomprime el kit y abre una terminal en su carpeta. Hace falta Python 3.
2. Ejecuta `python3 apply.py` (en Windows, `py -3.13 apply.py`).
3. Elige **Build or update**, indica las carpetas donde tienes la ISO y las ROMs, y marca la salida **USA** (`vsavs01`).
4. El archivo `INSTALL.txt` de la carpeta de salida dice dónde ha quedado `vsavs01.zip`.

**La clave** (`vsavj.key`, 20 bytes) ya va dentro de `vsavs01.zip`: no hay que elegirla aparte. Si el tuyo no la trae, el juego lo
dice y puedes elegir `vsavj.key` suelta. La página del kit no dice si las ROMs que le das deben traer la suya; si te la pide, son
`vsavj.key` y `vsav2.key`.

Si tu `vsavj.zip` no trae los gráficos y el sonido, deja `vsav.zip` (Euro 970519) en la misma carpeta: son los que comparten. No uses
`vsavs02` (la japonesa) ni las versiones para FBNeo (`vsavaru`, `vsavarj`): el juego no las reconoce. Si la página ofrece ya un kit
posterior al rc7, su resultado puede no servir en esta versión.

## Las carpetas

```
mac/    crea la app de Mac        (build_mac.sh, icono, Info.plist)
pc/     crea la versión Windows   (build_windows.bat, build_windows.sh, icono)
linux/  crea la versión Linux     (build_linux.sh, icono, acceso directo)
rom/    aquí van tus ROMs para compilar (nunca se suben a Git)
src/    el código
build/  el resultado (aparece al compilar)
```

Pon la carpeta en una ruta **sin espacios**, como `~/vsavpc` o `C:\vsavpc`.

## Versión Mac

Necesitas macOS 10.15 o posterior, las Command Line Tools de Apple (`xcode-select --install`) y
[CMake](https://cmake.org/download/) 3.28 o posterior. No hace falta Homebrew: SDL se descarga y se compila solo.

```sh
cd ~/vsavpc
cp ~/Downloads/vsavs01.zip ~/Downloads/vsavj.zip ~/Downloads/vsav.zip rom/
sh mac/build_mac.sh
open "build/mac/Vampire Savior.app"
```

Puedes arrastrar la app a Aplicaciones. La primera vez que se abre pide la ROM: elige `vsavs01.zip`.

| Opción | Para qué |
| --- | --- |
| `--sin-rom` | Compila sin usar tus ROMs. La app no contiene nada del juego: es la que se puede compartir |
| `--universal` | Una app para Mac Intel y Apple Silicon a la vez |
| `--limpiar` | Borra lo compilado y empieza de cero |

La app no está firmada por un desarrollador registrado. En otro Mac, la primera vez hay que permitirla en Ajustes del
Sistema → Privacidad y seguridad → **Abrir igualmente** (o con clic derecho → Abrir en versiones antiguas de macOS).

## Versión Windows

Necesitas Windows 10 u 11 de 64 bits y [MSYS2](https://www.msys2.org) instalado en `C:\msys64`.

1. Copia `vsavs01.zip`, `vsavj.zip` y `vsav.zip` en `rom\`.
2. Haz doble clic en `pc\build_windows.bat`. Instala el compilador la primera vez y luego crea el juego.
3. El resultado queda en `build\pc\Vampire Savior\`, con un `.zip` al lado. Guarda juntos el `.exe` y sus `.dll`.

Para la versión que se puede compartir, desde una consola: `pc\build_windows.bat --sin-rom`.

## Versión Linux

Para PC de 64 bits con un escritorio normal (X11 o Wayland). En Ubuntu 24.04, Debian 13 o posteriores, `--paquetes` instala lo
necesario:

```sh
cd ~/vsavpc
cp ~/Downloads/vsavs01.zip ~/Downloads/vsavj.zip ~/Downloads/vsav.zip rom/
sh linux/build_linux.sh --paquetes
"build/linux/Vampire Savior/Vampire Savior"
```

En otras distribuciones instala antes un compilador de C++, CMake 3.28 o posterior, Python 3, curl, pkg-config y las
bibliotecas de desarrollo de zlib, X11, Wayland, EGL, ALSA, PulseAudio, udev y D-Bus. SDL se descarga y se compila solo.

`--sin-rom` y `--limpiar` funcionan como en Mac. La carpeta trae `acceso-directo.sh`, que pone el juego en el menú de
aplicaciones. La versión que compila GitHub funciona en distribuciones con glibc 2.39 o posterior.

## Compilar en GitHub

Con el proyecto en GitHub: pestaña **Actions** → **Compilar** → **Run workflow**. GitHub compila las tres versiones con
`--sin-rom` y las deja como descargas al final de esa página. No necesita las ROMs.

Si además escribes un número en **Versión**, como `1.0.0`, las publica en **Releases** cuando las tres hayan salido bien. El texto que
las acompaña está en `.github/release.md`.

## Controles

| | Teclado (jugador 1) | Mando (tipo Xbox) |
| --- | --- | --- |
| Mover | Flechas | Cruceta o stick |
| Puños débil, medio y fuerte | A, S, D | X, Y, RB |
| Patadas débil, media y fuerte | Z, X, C | A, B, RT |
| START | 1 | Start |
| Moneda (no hace falta) | 5 | Back |
| Menú técnico | Esc o F1 | Clic del stick izquierdo |

Se cambian en Option → Key Config, donde también se asignan Dark Force y tres puños o patadas a un solo botón. El jugador 2 no tiene teclas hasta que se le asignan ahí. En los menús, patada media
vuelve atrás. En la pelea, START pausa;
con el puño débil pulsado, START es la burla.

## El icono

El proyecto trae un icono propio. Cuando el juego lee tu ROM, se hace otro con los retratos del propio juego:

- **Si compilas con tus ROMs**, la app, el `.exe` o la carpeta de Linux ya salen con él.
- **En la versión sin ROMs**, cambia el de la ventana y el del Dock o la barra de tareas mientras juegas, y en Linux también el
  del menú de aplicaciones. El archivo de la app conserva el general.

Ese icono lleva dibujos del juego: no lo compartas.

## Dónde se guarda todo

Ajustes, colores editados, partidas y la copia de tus ROMs:

- **Mac:** `~/Library/Application Support/Vampire Savior PC/`
- **Windows:** `%APPDATA%\Vampire Savior PC\`
- **Linux:** `~/.local/share/Vampire Savior PC/`

Para llevarlo en un USB, crea un archivo vacío `portable.txt` junto a la app: todo irá a una carpeta `user` a su lado.

## Límites conocidos

- Las opciones de Dark Force del *Darkstalkers 3* de PlayStation (D.F. Change y D.F. Power) no están: el Arrange no las tiene.
- En la prueba de sonido hay ocho melodías llamadas «Extra Tune»: el juego las tiene, pero no se ha visto dónde suenan.
- El juego en línea de cps2recomp sigue en el menú técnico, pero en esta versión no se ha probado.

## Al compartir

- La versión normal lleva dentro código traducido de tu ROM: **es para uso propio**. Comparte solo la de `--sin-rom`.
- No compartas las ROMs ni la carpeta `src/work/`. El `.gitignore` ya las excluye de Git.
- La licencia GPL-3.0 obliga a acompañar el programa con su código fuente (o un enlace a él) y a conservar estos créditos.

## Créditos

**cps2recomp — [Tommy McLeroy (tmcleroy)](https://github.com/tmcleroy) y sus colaboradores**
([proyecto](https://github.com/tmcleroy/cps2recomp), [colaboradores](https://github.com/tmcleroy/cps2recomp/graphs/contributors)).
Son los autores de la recompilación en la que se basa este port: el traductor del código del juego a C++, la máquina CPS-2
que lo ejecuta, el port de *Vampire Savior*, los modos Ring Out, Ball Battle y por equipos, el modo entrenamiento, el visor de modelos y el editor de colores
original. Si te gusta, apoya el proyecto original.

**Vampire Savior Arrange — [Steve Gordon (strygo)](https://arcadepatches.com/vsav-arrange/)**. Es el autor del juego que se
ejecuta aquí: llevó a la placa el Vampire Savior arreglado de la recopilación de PlayStation 2, con Donovan, Huitzil, Pyron y Dee.
Los archivos se crean con su kit; aquí solo se incluyen sumas de comprobación.

El trabajo de cps2recomp se apoya a su vez en:

- **MAME**: el cifrado de CPS-2, descifrado por **Andreas Naive** y **Nicola Salmoria** (con Paul Leaman y Charles
  MacDonald), y los datos del hardware de sus drivers.
- **superctr** y **Valley Bell**: el modelo del chip de sonido QSound.
- **jotego** ([jtcores](https://github.com/jotego/jtcores)) y **Loïc "WydD" Petit**: los tiempos reales de la placa.
- **SDL 3** (Sam Lantinga), **libarchive**, **FAAC**, **Switchres**, **ymfm** (Aaron Giles), **LZMA SDK** (Igor Pavlov),
  **stb** (Sean Barrett), **dr_libs** (David Reid), **minih264/minimp4** (Lieff) y el resto de
  [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

**Esta versión**: enmanueleperezart (idea, diseño y pruebas), con código escrito con ayuda de [Claude](https://claude.ai), de Anthropic.
[CAMBIOS.md](CAMBIOS.md) detalla lo que se ha modificado.

**El juego original** es de Capcom.

## Licencia

[GPL-3.0](LICENSE), la misma de cps2recomp. Los autores de los proyectos anteriores no han revisado ni respaldan esta
versión: sus fallos no son culpa suya. **No informes a cps2recomp de errores de esta versión** sin comprobar antes que
también ocurren en la original.

Proyecto de aficionados sin relación con Capcom. *Vampire Savior*, *Darkstalkers* y sus personajes son marcas de Capcom Co., Ltd.
