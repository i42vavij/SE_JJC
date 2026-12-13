reto 5, implementación nueva de botón y timers!
===

# Objetivo del reto

+ (Partiendo de lo hecho en la práctica 4)
+ Entráis en el colectivo Coopdevs, y os ponen a trabajar en un nuevo montaje basado en un desarrollo anterior.
+ Os dicen que el programa es mu sencillo, detecta pulsaciones en el botón EINT0 de la placa MCB2300 de desarrollo y estas pulsaciones resetean y cambian el tiempo de disparo de interrupción de un timer. El timer cuando interrumpe debe de incrementar el contador binario.
OS CUENTAN
+ El interruptor EINT0 debe de cambiar de forma cíclica el tiempo de disparo del timer de 1 a 2, a 4 a 8 a 16 y a 32 segundos.
+ Por último, Coopdevs quiere que se lo expliquéis al cliente, Joaquín Cuéllar de la UCO, que no tiene ni idea de sistemas empotrados: como habéis realizado todo el proceso, entorno de trabajo, búsqueda de información, pruebas, tropiezos, y resultado.

# Qué hace el programa (explicado para el cliente)

La placa tiene 8 luces (LEDs) que muestran un número en binario, y un botón.

+ Un **temporizador** interno funciona como una alarma que suena cada cierto tiempo. Cada vez que suena, el número de las luces sube en 1.
+ El **botón** cambia cada cuánto suena la alarma: 1 → 2 → 4 → 8 → 16 → 32 segundos, y vuelve a empezar en 1. Al pulsarlo, la alarma empieza a contar desde cero. El botón **no** cambia el número de las luces.
+ Mientras no pasa nada, el procesador **duerme** para gastar menos energía. La alarma o el botón lo despiertan (esto se llama *interrupción*), hace su trabajo y vuelve a dormir.
+ Por un cable USB la placa va contando lo que pasa ("botón pulsado! nuevo periodo: 4 s", "tiempo expirado!...") y lo vemos en el ordenador con el programa minicom.

# Cómo lo hemos hecho

+ **Entorno:** compilador `arm-none-eabi-gcc`, OpenOCD para grabar el programa en la placa (`make flash`), minicom para ver los mensajes y GDB para parar el programa y mirar dentro.
+ **Información:** el manual del fabricante *UM10211 – LPC23xx User manual* (NXP). Lo más consultado: GPIO rápido (págs. 176–178), interrupciones externas (págs. 35–37), VIC (págs. 85–95), Timer0 (págs. 554–557) y modos de bajo consumo (pág. 65). También las prácticas anteriores de la asignatura.
+ **Organización:** usamos git. José preparó el repositorio y la configuración, Javier programó el botón y Carlos el temporizador y las pruebas.
+ **Idea principal:** el reloj del timer es de 4 MHz, y con el prescaler `T0PR = 3999` lo dividimos entre 4000, así que el timer cuenta 1 por milisegundo. El periodo es un número de milisegundos (`T0MR0 = 1000` es 1 s). Cada pulsación lo multiplica por 2, y si pasa de 32000 vuelve a 1000.

# Pruebas

| Pulsaciones | Periodo esperado | Periodo medido |
|---|---|---|
| 0 | 1 s | [...] |
| 1 | 2 s | [...] |
| 2 | 4 s | [...] |
| 3 | 8 s | [...] |
| 4 | 16 s | [...] |
| 5 | 32 s | [...] |
| 6 | 1 s (vuelve al principio) | [...] |

+ Pulsar el botón no sube el contador: [OK / no OK]
+ Pulsar el botón reinicia la cuenta del temporizador: [OK / no OK]
+ GDB: el periodo pasa por 1000, 2000, 4000… 32000 y vuelve a 1000: [resultado de Javier]

# Problemas que nos hemos encontrado

+ En el código original, `PINSEL4` se limpiaba con un número escrito en decimal en vez de en binario, así que no se limpiaban los bits correctos.
+ Hacía falta poner `flags = 0` después de atender las interrupciones. Si no, el programa "recordaba" una pulsación antigua y seguía cambiando el periodo cada vez que saltaba el timer.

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