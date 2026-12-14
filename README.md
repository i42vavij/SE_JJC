reto 5, implementación nueva de botón y timers!
===

Hola, Joaquín. Somos José, Javier y Carlos, del colectivo **Coopdevs**. Nos han pedido que te expliquemos el montaje en el que hemos trabajado para la UCO. Como no tienes por qué conocer los sistemas empotrados, te lo contamos paso a paso: qué hace, cómo lo hemos hecho, con qué herramientas, dónde buscamos información, cómo lo hemos probado, qué tropiezos tuvimos y cuál es el resultado.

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

+ **Entorno:** compilador `arm-none-eabi-gcc`, OpenOCD para grabar el programa en la placa (`make flash`), minicom para ver los mensajes y GDB para parar el programa y mirar dentro.
+ **Información:** el manual del fabricante *UM10211 – LPC23xx User manual* (NXP). Lo más consultado: GPIO rápido (págs. 176–178), interrupciones externas (págs. 35–37), VIC (págs. 85–95), Timer0 (págs. 554–557) y modos de bajo consumo (pág. 65). También nuestros desarrollos anteriores con esta misma placa.
+ **Organización:** usamos git. José preparó el repositorio y la configuración, Javier programó el botón y Carlos el temporizador y las pruebas.
+ **Idea principal:** el reloj del timer es de 4 MHz, y con el prescaler `T0PR = 3999` lo dividimos entre 4000, así que el timer cuenta 1 por milisegundo. El periodo es un número de milisegundos (`T0MR0 = 1000` es 1 s). Cada pulsación lo multiplica por 2, y si pasa de 32000 vuelve a 1000.

# Pruebas

Grabamos el programa en la placa con `make flash` y vimos los mensajes con minicom (`minicom -D /dev/ttyUSB0 -b 9600`).

| Pulsaciones | Periodo esperado | Mensaje en minicom | Periodo medido con cronómetro |
|---|---|---|---|
| 0 | 1 s | `tiempo expirado!` y el contador sube | [pendiente de medir] |
| 1 | 2 s | `botón pulsado! nuevo periodo: 2 s` | [pendiente de medir] |
| 2 | 4 s | `botón pulsado! nuevo periodo: 4 s` | [pendiente de medir] |
| 3 | 8 s | `botón pulsado! nuevo periodo: 8 s` | [pendiente de medir] |
| 4 | 16 s | `botón pulsado! nuevo periodo: 16 s` | [pendiente de medir] |
| 5 | 32 s | `botón pulsado! nuevo periodo: 32 s` | [pendiente de medir] |
| 6 | 1 s (vuelve al principio) | `botón pulsado! nuevo periodo: 1 s` | [pendiente de medir] |

+ El ciclo de periodos funciona: en minicom el periodo pasa por 2, 4, 8, 16, 32 y vuelve a 1 s, y después vuelve a empezar (2, 4, 8, 16, 32…).
+ Pulsar el botón no sube el contador: **OK**. Con varias pulsaciones seguidas el número del contador no cambia; solo sube con cada `tiempo expirado!`.
+ El timer sube el contador: **OK**. El contador sube de uno en uno (1, 2, 3…) y los LEDs lo muestran en binario.
+ Al pulsar RESET el programa vuelve a empezar: **OK**. Sale `hola, versión 2!` y el contador empieza de nuevo.
+ Rebote del botón: no lo hemos visto. Ninguna pulsación se salta un periodo (nunca pasa, por ejemplo, de 2 a 8 s de golpe).
+ Pulsar el botón reinicia la cuenta del temporizador: [pendiente de comprobar]
+ GDB: el periodo pasa por 1000, 2000, 4000… 32000 y vuelve a 1000: [resultado de Javier]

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

+ En el código original, `PINSEL4` se limpiaba con un número escrito en decimal en vez de en binario, así que no se limpiaban los bits correctos.
+ Hacía falta poner `flags = 0` después de atender las interrupciones. Si no, el programa "recordaba" una pulsación antigua y seguía cambiando el periodo cada vez que saltaba el timer.

# Cómo compilarlo y probarlo

Si alguien de tu equipo quiere probarlo en la placa, estos son los pasos:

## Compilar y grabar

```
make
make flash
```

Hemos dejado el `Makefile` preparado para el programador **ULINK2** (el blanco), que es el que usamos nosotros. Si se usa el **J-Link** (el negro), en el apartado `flash:` del `Makefile` hay que comentar la línea de `cmsis-dap.cfg` y descomentar la de `jlink.cfg`.

A veces la placa no se graba a la primera. Si falla, basta con leer el mensaje y repetir el comando.

Para borrar los binarios y el código objeto:
```
make clean
```

## Ver los mensajes de la placa

Usamos minicom como terminal serie. Hay que estar en el grupo `dialout` y comprobar el puerto del conversor USB (`ls /dev/ttyUSB*`):
```
minicom -D /dev/ttyUSB0 -b 9600
```
Con minicom abierto, al pulsar RESET en la placa sale el saludo `hola, versión 2!` y después los mensajes del timer y del botón.

# Licencia

Copyright 2026 Joaquín Cuéllar <p22cupaj@uco.es>

Este código está licenciado bajo Apache2, podéis hacer lo que queráis con él, es vuestro.