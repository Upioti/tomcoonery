<p align="center"><img src="docs/lineup.png" alt="El mapache trabajando en una laptop, acampando, pescando, bailando, durmiendo, flotando con un paraguas y escondido en una caja" width="100%"></p>

# Tomcoonery

Un mapache se muda a tu escritorio. Camina por encima de tus ventanas, se echa siestas en ellas, se sube cuando las arrastras y se cae cuando minimizas la ventana en la que está parado. También se lleva cosas. Las guarda en su madriguera.

[English](README.md)

**[Descargar para Windows](https://github.com/dani-uiu/tomcoonery/releases/latest)** · un solo archivo de 230 KB, sin instalador, Windows 10 y 11

**Mac** · macOS 10.13 o más nuevo, Apple silicon e Intel. [Compílalo](#compilar) con un solo comando.

## Lo que hace

- Camina, trepa y sube a otras ventanas colgado de un globo. Si mueves la ventana donde está, se va de paseo en ella. Si la mueves muy rápido, sale volando.
- Duerme, se estira, estornuda, barre, trabaja en una laptop diminuta, acampa con bombones y pesca desde la orilla de una ventana.
- Toca en la parte de arriba de una ventana para ver si hay alguien. A veces le contestan.
- Persigue su propia cola y luego necesita un momento.
- Trae cosas que encontró y te las enseña antes de guardarlas. A veces es un calcetín. A veces es un sombrero, y se va directo a su clóset.
- Está pendiente de tu cursor. Si lo dejas quieto cerca de él un rato, de pronto encuentra algo que barrer. Si lo dejas a su alcance, a lo mejor se le avienta. Si le haces boop demasiadas veces, intenta robártelo.
- Algunas cosas pasan muy de vez en cuando. No vamos a decir cuáles.

Se hace a un lado cuando un juego, un video o una presentación ocupa toda la pantalla.

## Cómo jugar con él

| | |
|---|---|
| **Clic** | Boop. |
| **Arrastrar** | Lo levantas del pescuezo. Suéltalo a medio columpio para lanzarlo. |
| **Sobar** | Pasa el cursor de un lado a otro encima de él para acariciarlo. |
| **Clic derecho** | Su menú: visitar la madriguera, aventarle un antojito, mandarlo a casa, sonido. En Mac, clic con dos dedos o Control-clic. |
| **Ícono de la bandeja** | Abre la madriguera. Con clic derecho, su menú. En Mac vive en la barra de menús. |

Sobre los antojitos: las fresas y las donas no dan problema. Los mapaches lavan su comida antes de comérsela. El algodón de azúcar es casi puro aire con azúcar. Ya aprenderá.

## La madriguera

<p align="center"><img src="docs/burrow.png" alt="Corte de la madriguera: un clóset de sombreros, una sala con el mapache, un escondite de cosas encontradas y los ajustes" width="100%"></p>

Su casa, y donde cambias las cosas. Haz clic en cualquier cosa para probársela.

- **Clóset**: 15 sombreros y 6 cosas para el cuello. Empiezas con unos cuantos; el resto los encuentra él cuando sale a hurgar.
- **Escondite**: 24 cosas que puede encontrar en tu escritorio, y cuántas veces encontró cada una.
- **Pelaje y estambre**: 8 pelajes y 8 colores para la bufanda, la pañoleta y compañía.
- **Ajustes**: tamaño, sonido, cuánta travesura hace, si arranca al iniciar sesión, e inglés o español.
- Haz clic en el letrero de arriba a la izquierda para cambiarle el nombre.

## Notas

- La descarga no tiene firma digital, así que la primera vez Windows SmartScreen puede advertirte. Elige **Más información** y luego **Ejecutar de todas formas**.
- Su memoria vive en `%APPDATA%\Tomcoonery\raccoon.ini`. Para quitarlo: dile **Adiós** desde su menú y borra el exe y esa carpeta. Si activaste "Con Windows", desactívalo antes en la madriguera.
- Usa alrededor de 0.1% de CPU y 25 MB de memoria mientras anda afuera (medido en Windows).

En Mac:

- La app no está notarizada, así que la primera vez macOS te va a decir que no la puede verificar. Haz clic derecho en **Tomcoonery.app** y elige **Abrir**, o en macOS 15 y posteriores permítela en **Ajustes del Sistema > Privacidad y seguridad**.
- No tiene ícono en el Dock. Búscalo en la barra de menús: clic en las orejas para la madriguera, clic derecho para su menú.
- Su memoria vive en `~/Library/Application Support/Tomcoonery/raccoon.ini`. "Al iniciar" agrega `~/Library/LaunchAgents/io.github.dani-uiu.tomcoonery.plist`. Para quitarlo: desactiva "Al iniciar" en la madriguera, dile **Adiós** y borra la app y esa carpeta.
- No te sigue a las apps en pantalla completa; se queda esperando en el escritorio.

## Compilar

C simple, sin librerías. El pixel art, la tipografía y todos los sonidos los genera el propio programa, así que no hay archivos de recursos. Todo se comparte menos un archivo por plataforma.

**Windows**: necesitas gcc de [MinGW-w64](https://winlibs.com) en tu PATH.

```
build.bat
```

Eso genera `Tomcoonery.exe`.

**Mac**: necesitas las herramientas de línea de comandos de Xcode (`xcode-select --install`).

```
./build-mac.sh
```

Eso genera `Tomcoonery.app`, un solo binario para Apple silicon e Intel.

## Licencia

[MIT](LICENSE)
