reto 5, implementación nueva de botón y timers!
===

Hola, Joaquín. Somos Jose, Javier y Carlos, del colectivo **Coopdevs**. Nos han pedido que te expliquemos el montaje en el que hemos trabajado para la UCO. Como no tienes por qué conocer los sistemas empotrados, te lo contamos paso a paso: qué hace, cómo lo hemos hecho, con qué herramientas, dónde buscamos información, cómo lo hemos probado, qué tropiezos tuvimos y cuál es el resultado.

# El encargo

+ En Coopdevs nos pusieron a trabajar en un montaje nuevo, basado en un desarrollo anterior nuestro con temporizadores e interrupciones.
+ El programa funciona sobre una placa de desarrollo MCB2300 y detecta las pulsaciones de su botón EINT0. Cada pulsación **reinicia** un temporizador (timer) y **cambia** cada cuánto salta.
+ Cada vez que salta el temporizador, sube un contador binario que se ve en los LEDs de la placa.
+ El botón cambia ese tiempo de forma cíclica: 1 → 2 → 4 → 8 → 16 → 32 segundos, y vuelta a 1.

# Qué hace el programa (sin tecnicismos)

La placa tiene 8 luces (LEDs) que muestran un número en binario, y un botón.

+ Un **temporizador** interno funciona como una alarma que suena cada cierto tiempo. Cada vez que suena, el número de las luces sube en 1.
+ El **botón** cambia cada cuánto suena la alarma: 1 → 2 → 4 → 8 → 16 → 32 segundos, y vuelve a empezar en 1. Al pulsarlo, la alarma empieza a contar desde cero. El botón **no** cambia el número de las luces.
+ Mientras no pasa nada, el procesador **duerme** para gastar menos energía. La alarma o el botón lo despiertan (esto se llama *interrupción*), hace su trabajo y vuelve a dormir.
+ Por un cable USB la placa va contando lo que pasa ("botón pulsado! nuevo periodo: 4 s", "tiempo expirado!...") y lo vemos en el ordenador con el programa minicom.

# Cómo lo hemos hecho

+ **Entorno:** compilador `arm-none-eabi-gcc`, OpenOCD para grabar el programa en la placa (`make flash`) y minicom para ver los mensajes.
+ **Información:** el manual del fabricante *UM10211 – LPC23xx User manual* (NXP). Lo más consultado: GPIO rápido (págs. 176–178), interrupciones externas (págs. 35–37), VIC (págs. 85–95), Timer0 (págs. 554–557) y modos de bajo consumo (pág. 65). También nuestros desarrollos anteriores con esta misma placa.
+ **Organización:** usamos git, con un commit por cada cambio. José preparó el repositorio y la configuración (pines y temporizador) y se encargó de las pruebas en la placa, Javier programó el botón y Carlos el temporizador y esta explicación.
+ **Idea principal:** el reloj del timer es de 4 MHz, y con el prescaler `T0PR = 3999` lo dividimos entre 4000, así que el timer cuenta 1 por milisegundo. El periodo es un número de milisegundos (`T0MR0 = 1000` es 1 s). Cada pulsación lo multiplica por 2, y si pasa de 32000 vuelve a 1000.

# Pruebas

Grabamos el programa en la placa con `make flash` y vimos los mensajes con minicom (`minicom -D /dev/ttyUSB0 -b 9600`).

| Pulsaciones | Periodo esperado | Mensaje en minicom |
|---|---|---|
| 0 | 1 s | `tiempo expirado!` y el contador sube |
| 1 | 2 s | `botón pulsado! nuevo periodo: 2 s` |
| 2 | 4 s | `botón pulsado! nuevo periodo: 4 s` |
| 3 | 8 s | `botón pulsado! nuevo periodo: 8 s` |
| 4 | 16 s | `botón pulsado! nuevo periodo: 16 s` |
| 5 | 32 s | `botón pulsado! nuevo periodo: 32 s` |
| 6 | 1 s (vuelve al principio) | `botón pulsado! nuevo periodo: 1 s` |

+ El ciclo de periodos funciona: en minicom el periodo pasa por 2, 4, 8, 16, 32 y vuelve a 1 s, y después vuelve a empezar (2, 4, 8, 16, 32…).
+ Pulsar el botón no sube el contador: **OK**. Con varias pulsaciones seguidas el número del contador no cambia; solo sube con cada `tiempo expirado!`.
+ El timer sube el contador: **OK**. El contador sube de uno en uno (1, 2, 3…) y los LEDs lo muestran en binario.
+ Al pulsar RESET el programa vuelve a empezar: **OK**. Sale `hola, versión 2!` y el contador empieza de nuevo.
+ Rebote del botón: no lo hemos visto. Ninguna pulsación se salta un periodo (nunca pasa, por ejemplo, de 2 a 8 s de golpe).
+ Pulsar el botón reinicia la cuenta del temporizador: **OK**. Al pulsar, el temporizador vuelve a contar desde cero.

Ejemplo de salida real en minicom:

```
botón pulsado! nuevo periodo: 2 s
me voy a dormir!
tiempo expirado! printing number: 2
me voy a dormir!
tiempo expirado! printing number: 3
...
botón pulsado! nuevo periodo: 4 s
...
botón pulsado! nuevo periodo: 32 s
me voy a dormir!
botón pulsado! nuevo periodo: 1 s
me voy a dormir!
tiempo expirado! printing number: 8
```

# Problemas que nos hemos encontrado

+ **Las patas de la placa se configuraban mal (`PINSEL4`).** Cada pata del microcontrolador puede hacer varias funciones, y se elige con unos interruptores internos (bits) del registro `PINSEL4`, dos por pata. El código original intentaba poner a 0 los interruptores de los LEDs con el número `1111111111111111`, pero sin el prefijo `0b` el compilador no lo lee como binario, sino como un número decimal enorme. Así se apagaban interruptores que no tenían nada que ver con los LEDs. Funcionaba solo por casualidad, porque al encender la placa ese registro ya vale 0. Lo corregimos con la máscara binaria correcta, `0b1100001111111111111111`, que deja los LEDs y el botón en modo normal (GPIO), y después ponemos el botón en modo interrupción (EINT0).
+ **El botón seguía actuando aunque nadie lo pulsara (`flags = 0`).** Cuando el botón o el temporizador avisan (interrupción), el programa lo apunta en una variable, `flags`, a modo de buzón de avisos. Al reorganizar el código, se perdió la línea `flags = 0`, que vacía ese buzón después de atender los avisos. Sin ella, el programa «recordaba» una pulsación antigua y seguía doblando el periodo cada vez que se despertaba. Lo solucionamos volviendo a vaciar `flags` al final de cada vuelta del bucle principal.

# Resultado

El montaje funciona y cumple todo el encargo:

+ **El temporizador sube el contador** de los LEDs de uno en uno.
+ **El botón cambia el periodo** de forma cíclica: 1 → 2 → 4 → 8 → 16 → 32 segundos, y vuelve a 1.
+ **El botón no sube el contador:** solo cambia cada cuánto salta el temporizador.
+ Mientras no pasa nada, **el procesador duerme** para ahorrar energía, y la placa va contando por el cable serie lo que ocurre.

Lo hemos comprobado grabando el programa en la placa y siguiendo los mensajes en minicom (ver el apartado de Pruebas).

# Recordad

## Makefile

Editad el Makefile si añadís más ficheros de código de fuente o los renombrais.

### Para flashear mediante el Makefile:
```
make flash
```

Algunas veces la placa falla en programarse, resetearse, etc. Leed el mensaje de vuelta bien y repetid el comando que haya fallado si es necesario.

y recordad el tipo de programador que tenéis, cambiad los comandos según sea el ulink2 o el jlink, en el Makefile:

(si tenéis el programador Keil ulink 2)
```
$ openocd -f interface/cmsis-dap.cfg -f mcb2300.cfg [...]
```

(si tenéis el programador jlink, el de color negro)
```
$ openocd -f interface/jlink.cfg -f mcb2300.cfg [...]
```

### Para borrar todos los binarios y código objeto:
```
make clean
```

## Dependencias nuevas para esta práctica

Necesitaréis instalar un terminal serie, uno clásico que funciona muy bien es minicom:
```
# emerge --ask minicom
```
```
$ sudo apt install minicom
```

Para conectarnos con minicom, habrá que detectar el puerto usb empleado por el conversor, estar en el grupo dialout de usuarios, y el comando será:
```
minicom -D /dev/ttyUSB0 -b 9600
```
\* /dev/ttyUSB= cambiará según como se mapeé el dispositivo

# Licencia

Copyright 2026 Joaquín Cuéllar <p22cupaj@uco.es>

Este código está licenciado bajo Apache2, podéis hacer lo que queráis con él, es vuestro.